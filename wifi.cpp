#include "wifi.h"

#include "app.h"
#include "sun.h"

#include <Preferences.h>
#include <WiFi.h>
#include <time.h>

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

static const int MAX_SCANNED = 16;
static String scanned[MAX_SCANNED];
static int scannedCount = 0;
static void scan();

static void setState(WifiState s)
{
    static const char *const NAMES[] = {"off", "connecting", "connected"};
    state = s;
    stateAt = millis();
    changed = true;
    Serial.printf("Wi-Fi: %s\n", NAMES[s]);
}

static void radioOff()
{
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

void wifiScanNow()
{
    if (state == WIFI_CONNECTING || state == WIFI_CONNECTED)
        return;
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    scan();
    radioOff();
    changed = true;
}

void wifiUseNetwork(const char *ssid, const char *pass)
{
    radioOff();
    state = WIFI_IDLE;
    store.putString("ssid", ssid);
    hasCredentials = -1;
    store.putString("pass", pass);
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
    if (showActive() || !wifiHasCredentials() || state == WIFI_CONNECTING ||
        state == WIFI_CONNECTED)
        return;
    failed = false;
    synced = false;
    WiFi.persistent(false); // the credentials live in our own Preferences only
    WiFi.mode(WIFI_STA);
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

static void scan()
{
    int n = WiFi.scanNetworks();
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
    WiFi.scanDelete();
}

void wifiForget()
{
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
    // Never during the wake-up show.
    if (showActive() && (state == WIFI_CONNECTING || state == WIFI_CONNECTED))
    {
        radioOff();
        setState(WIFI_IDLE);
        return;
    }

    switch (state)
    {
    case WIFI_CONNECTING:
        if (WiFi.status() == WL_CONNECTED)
        {
            lastRssi = WiFi.RSSI();
            store.putInt("rssi", lastRssi);
            configTzTime(TIME_ZONE, "pool.ntp.org", "time.nist.gov");
            synced = false;
            setState(WIFI_CONNECTED);
        }
        else if (millis() - stateAt > CONNECT_TIMEOUT_MS)
        {
            failed = true;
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
            if (now > 1700000000) // NTP has answered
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
