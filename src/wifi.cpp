#include "wifi.h"

#include "app.h"
#include "sun.h"

#include <Preferences.h>
#include <WiFi.h>
#include <time.h>
#if __has_include(<esp_sntp.h>)
#include <esp_sntp.h>
#endif

// Europe/Stockholm, with summer time.
static const char *const TIME_ZONE = "CET-1CEST,M3.5.0,M10.5.0/3";
static const unsigned long CONNECT_TIMEOUT_MS = 20000;
static const unsigned long SYNC_TIMEOUT_MS = 15000;

static Preferences store; // namespace "wakiewifi": ssid, pass, rssi, sync
static WifiState state = WIFI_IDLE;
static unsigned long stateAt = 0;
static bool keepUp = false, failed = false, changed = false, synced = false;
static int lastRssi = -100;
static uint32_t lastSync = 0;
static String trySsid, tryPass; // typed in, and saved once it has worked

// Whether the time server has answered since Wi-Fi joined. The ESP32's own time won't do: it's
// right after the first answer, and then drifts while the clock naps.
#if __has_include(<esp_sntp.h>)
static volatile bool timeAnswered = false;
static void onTime(struct timeval *)
{
    timeAnswered = true;
}
static void askTime()
{
    timeAnswered = false;
    sntp_set_time_sync_notification_cb(onTime);
    configTzTime(TIME_ZONE, "pool.ntp.org", "time.nist.gov");
}
#else
static const bool timeAnswered = true;
static void askTime()
{
    configTzTime(TIME_ZONE, "pool.ntp.org", "time.nist.gov");
}
#endif

static const int MAX_SCANNED = 16;
static String scanned[MAX_SCANNED];
static int scannedCount = 0;
static bool scanning = false; // an async scan is running (the radio is on for it)
static unsigned long scanStartedAt = 0;
static const unsigned long SCAN_TIMEOUT_MS = 10000;
static bool scanRetried = false; // this scan is the second try
static void collectScan(int n);

static void setState(WifiState s)
{
    static const char *const NAMES[] = {"off", "connecting", "connected"};
    state = s;
    stateAt = millis();
    changed = true;
    Serial.printf("Wi-Fi: %s\n", NAMES[s]);
}

static void forgetTry()
{
    trySsid = tryPass = "";
}

static void radioOff()
{
    scanning = false; // turning the radio off ends a scan too
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

// ---- Queries -------------------------------------------------------------------

WifiState wifiState()
{
    return state;
}

// Cached: weatherTick asks on every loop pass, and a flash lookup takes ~20 ms
// (most of each wake from light sleep). -1 = not read yet.
static int8_t hasCredentials = -1;

bool wifiHasCredentials()
{
    if (hasCredentials < 0)
        hasCredentials = store.getString("ssid", "").length() > 0;
    return hasCredentials;
}

bool wifiLastAttemptFailed()
{
    return failed;
}

void wifiSsid(char *out, size_t size)
{
    snprintf(out, size, "%s", store.getString("ssid", "").c_str());
}

int wifiBars()
{
    return lastRssi >= -55 ? 4 : lastRssi >= -65 ? 3 : lastRssi >= -75 ? 2 : lastRssi >= -85 ? 1 : 0;
}

void wifiIp(char *out, size_t size)
{
    if (state == WIFI_CONNECTED && WiFi.status() == WL_CONNECTED)
        snprintf(out, size, "%s", WiFi.localIP().toString().c_str());
    else
        out[0] = 0;
}

uint32_t wifiLastSync()
{
    return lastSync;
}

int wifiScannedCount()
{
    return scannedCount;
}

const char *wifiScannedName(int i)
{
    return i >= 0 && i < scannedCount ? scanned[i].c_str() : "";
}

// Starts a scan in the background; wifiTick collects it (3-4 s later). The pages draw
// straight away and show "looking" while wifiScanning().
static bool startScan()
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    if (WiFi.scanNetworks(true) == WIFI_SCAN_FAILED)
    {
        radioOff();
        Serial.println("Wi-Fi: scan failed to start");
        return false;
    }
    scanning = true;
    scanStartedAt = millis();
    return true;
}

void wifiScanStart()
{
    if (scanning)
        return;
    if (state != WIFI_IDLE) // looking for another network than the one it's on, or is trying in vain
    {
        forgetTry();
        keepUp = false;
        radioOff();
        setState(WIFI_IDLE);
    }
    scanRetried = false;
    startScan();
}

bool wifiScanning()
{
    return scanning;
}

// Scans take 3.4-3.8 s here, but the first one after a restart can run past the core's
// own limit (20 x 300 ms per channel = 6 s): scanComplete() then says "failed" until the
// scan finishes late and reports after all. So a "failed" before our own limit is waited
// out, and a scan that ends with nothing is tried once more before the list says so.
static void scanTick()
{
    if (!scanning)
        return;
    int n = WiFi.scanComplete();
    unsigned long took = millis() - scanStartedAt;
    if (n < 0 && took < SCAN_TIMEOUT_MS)
        return; // running, or past the core's limit and not reported yet
    if (n >= 0)
        collectScan(n);
    Serial.printf("Wi-Fi: scan %s in %lu ms, %d networks\n", n < 0 ? "gave up" : "done", took, n < 0 ? 0 : n);
    WiFi.scanDelete();
    if (state == WIFI_IDLE)
        radioOff(); // also ends the scan
    scanning = false;
    if (n <= 0 && !scanRetried && state == WIFI_IDLE)
    {
        scanRetried = true;
        Serial.println("Wi-Fi: nothing found, scanning again");
        startScan(); // the list keeps saying "looking"
    }
}

void wifiUseNetwork(const char *ssid, const char *pass)
{
    radioOff();
    state = WIFI_IDLE;
    trySsid = ssid, tryPass = pass;
    Serial.println("Wi-Fi: network typed in on the clock"); // never the name or password
    wifiConnect(true);
}

bool wifiTakeChange()
{
    bool c = changed;
    changed = false;
    return c;
}

// ---- Connecting and the clock --------------------------------------------------------

void wifiConnect(bool keep)
{
    keepUp = keepUp || keep;
    if (showActive() || !(wifiHasCredentials() || trySsid.length()) || state == WIFI_CONNECTING ||
        state == WIFI_CONNECTED)
        return;
    if (scanning)
        radioOff(); // joining needs the radio to itself
    failed = false;
    synced = false;
    WiFi.persistent(false); // the credentials live in our own Preferences only
    WiFi.mode(WIFI_STA);
    if (trySsid.length())
        WiFi.begin(trySsid.c_str(), tryPass.c_str());
    else
        WiFi.begin(store.getString("ssid", "").c_str(), store.getString("pass", "").c_str());
    setState(WIFI_CONNECTING);
}

void wifiRelease()
{
    keepUp = false;
}

static void writeRtc(time_t now)
{
    struct tm t;
    localtime_r(&now, &t);
    display.rtc.setTime(t.tm_hour, t.tm_min, t.tm_sec);
    display.rtc.setDate(t.tm_wday, t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
    Serial.printf("Clock synced: %04d-%02d-%02d %02d:%02d:%02d\n", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                  t.tm_hour, t.tm_min, t.tm_sec);
}

// ---- Scanning ------------------------------------------------------------------------

static void collectScan(int n)
{
    scannedCount = 0;
    // Strongest first, without duplicates or hidden networks.
    for (int pass = 0; pass < n && scannedCount < MAX_SCANNED; pass++)
    {
        int best = -1;
        for (int i = 0; i < n; i++)
        {
            String name = WiFi.SSID(i);
            bool seen = name.length() == 0;
            for (int k = 0; k < scannedCount && !seen; k++)
                seen = scanned[k] == name;
            if (!seen && (best < 0 || WiFi.RSSI(i) > WiFi.RSSI(best)))
                best = i;
        }
        if (best < 0)
            break;
        scanned[scannedCount++] = WiFi.SSID(best);
    }
}

void wifiForget()
{
    forgetTry();
    radioOff();
    store.remove("ssid");
    hasCredentials = -1;
    store.remove("pass");
    store.remove("rssi");
    lastRssi = -100;
    failed = false;
    keepUp = false;
    Serial.println("Wi-Fi: network forgotten");
    setState(WIFI_IDLE);
}

// ---- Tick ---------------------------------------------------------------------------------

void wifiBegin()
{
    setenv("TZ", TIME_ZONE, 1); // local time for the "last synced" line, even offline
    tzset();
    store.begin("wakiewifi", false);
    lastSync = store.getULong("sync", 0);
    lastRssi = store.getInt("rssi", -100);
    WiFi.persistent(false);
    WiFi.mode(WIFI_OFF);
    wifiConnect(false); // sync the clock at boot, if there's a network saved
}

void wifiTick()
{
    scanTick();
    // Never during the wake-up show.
    if (showActive() && (state == WIFI_CONNECTING || state == WIFI_CONNECTED))
    {
        forgetTry();
        radioOff();
        setState(WIFI_IDLE);
        return;
    }

    switch (state)
    {
    case WIFI_CONNECTING:
        if (WiFi.status() == WL_CONNECTED)
        {
            if (trySsid.length())
            {
                store.putString("ssid", trySsid);
                store.putString("pass", tryPass);
                hasCredentials = -1;
                forgetTry();
            }
            lastRssi = WiFi.RSSI();
            store.putInt("rssi", lastRssi);
            askTime();
            synced = false;
            setState(WIFI_CONNECTED);
        }
        else if (millis() - stateAt > CONNECT_TIMEOUT_MS)
        {
            failed = true;
            forgetTry(); // the network that worked before stays
            radioOff();
            Serial.println("Wi-Fi: couldn't connect");
            setState(WIFI_IDLE);
        }
        break;

    case WIFI_CONNECTED:
        if (WiFi.status() != WL_CONNECTED)
        {
            radioOff();
            setState(WIFI_IDLE);
            break;
        }
        if (!synced)
        {
            time_t now = time(nullptr);
            if (timeAnswered && now > 1700000000)
            {
                if (clockAuto) // with the clock set by hand, Wi-Fi leaves it alone
                {
                    writeRtc(now);
                    lastSync = now;
                    store.putULong("sync", lastSync);
                }
                synced = true;
                changed = true;
            }
            else if (millis() - stateAt > SYNC_TIMEOUT_MS)
            {
                Serial.println("Wi-Fi: no answer from the time server");
                synced = true;
            }
        }
        if (synced && !keepUp)
        {
            radioOff(); // done for now: the clock runs on its own
            setState(WIFI_IDLE);
        }
        break;

    default:
        break;
    }
}
