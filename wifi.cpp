#include "wifi.h"

#include "app.h"
#include "sun.h"

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>

// Europe/Stockholm, with summer time.
static const char *const TIME_ZONE = "CET-1CEST,M3.5.0,M10.5.0/3";
static const unsigned long SETUP_TIMEOUT_MS = 5UL * 60 * 1000;
static const unsigned long CONNECT_TIMEOUT_MS = 20000;
static const unsigned long SYNC_TIMEOUT_MS = 15000;

static Preferences store; // namespace "wakiewifi": ssid, pass, rssi, sync
static WifiState state = WIFI_IDLE;
static unsigned long stateAt = 0, savedAt = 0;
static bool keepUp = false, failed = false, changed = false, synced = false, pendingConnect = false;
static int lastRssi = -100;
static uint32_t lastSync = 0;

static WebServer *server = nullptr;
static DNSServer *dns = nullptr;
static const int MAX_SCANNED = 16;
static String scanned[MAX_SCANNED];
static int scannedCount = 0;
static bool askCity = false;
// How far a phone has got with the setup network (shown live on T5).
static bool phoneJoined = false, pageOpened = false;
static int lastStations = 0;
static unsigned long lastStationPoll = 0;

void wifiAskCity(bool ask)
{
    askCity = ask;
}

static void stopPortal();
static void scan();

static void setState(WifiState s)
{
    static const char *const NAMES[] = {"off", "setup", "connecting", "connected"};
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

bool wifiHasCredentials()
{
    return store.getString("ssid", "").length() > 0;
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

WifiSetupStage wifiSetupStage()
{
    return pageOpened ? SETUP_PAGE_OPEN : phoneJoined ? SETUP_PHONE_JOINED : SETUP_WAITING;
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
    if (state == WIFI_SETUP)
    {
        scan(); // the setup network is up: scan alongside it
        return;
    }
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
    if (state == WIFI_SETUP)
        stopPortal();
    radioOff();
    state = WIFI_IDLE;
    store.putString("ssid", ssid);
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
    if (showActive() || !wifiHasCredentials() || state == WIFI_SETUP || state == WIFI_CONNECTING ||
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

// ---- The setup portal -----------------------------------------------------------------

static String htmlEscape(const String &s)
{
    String out;
    for (size_t i = 0; i < s.length(); i++)
    {
        char c = s[i];
        if (c == '&')
            out += "&amp;";
        else if (c == '<')
            out += "&lt;";
        else if (c == '>')
            out += "&gt;";
        else if (c == '"')
            out += "&quot;";
        else
            out += c;
    }
    return out;
}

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

static const char *PAGE_STYLE =
    "<meta name=viewport content='width=device-width,initial-scale=1'><meta charset=utf-8>"
    "<style>body{font-family:sans-serif;max-width:28em;margin:1.5em auto;padding:0 1em}"
    "label{display:block;padding:.6em;border:2px solid #000;border-radius:10px;margin:.4em 0}"
    "input[type=text],input[type=password]{width:100%;font-size:1.1em;padding:.5em;box-sizing:border-box}"
    "button{font-size:1.2em;padding:.6em 1.2em;background:#000;color:#fff;border:0;border-radius:10px}</style>";

// Serves the form. Only a real browser counts as "the page is open": iOS and
// Android also fetch it in the background to detect the login network.
static void handleRoot()
{
    String agent = server->header("User-Agent");
    if (!pageOpened && agent.indexOf("CaptiveNetworkSupport") < 0 && agent.indexOf("wispr") < 0)
    {
        pageOpened = true;
        changed = true;
        Serial.println("Wi-Fi setup: the phone opened the page");
    }
    if (server->hasArg("rescan"))
        scan();
    String page = "<!doctype html><html><head>";
    page += PAGE_STYLE;
    page += "<title>wakiepakie</title></head><body><h2>";
    page += htmlEscape(tr(S_WIFI_STEP2));
    page += "</h2><form method=post action=/save>";
    for (int i = 0; i < scannedCount; i++)
    {
        String name = htmlEscape(scanned[i]);
        page += "<label><input type=radio name=ssid value=\"" + name + "\"" + (i == 0 ? " checked" : "") + "> " +
                name + "</label>";
    }
    page += "<label>";
    page += htmlEscape(tr(S_PORTAL_OTHER));
    page += "<input type=text name=other maxlength=32 autocapitalize=none></label><p>";
    page += htmlEscape(tr(S_PORTAL_PASSWORD));
    page += "<input type=password name=pass maxlength=63></p>";
    if (askCity)
    {
        // First-time setup: the city too, so the clock can skip that step.
        page += "<h2>";
        page += htmlEscape(tr(S_PORTAL_WHERE));
        page += "</h2><p style='color:#666'>";
        page += htmlEscape(tr(S_PORTAL_WHERE_HINT));
        page += "</p><div style='display:grid;grid-template-columns:1fr 1fr;column-gap:.6em'>";
        for (int k = 0; k < CITY_COUNT; k++)
            page += String("<label><input type=radio name=city value=") + k + (k == cityIndex ? " checked" : "") +
                    "> " + htmlEscape(CITIES[k].name) + "</label>";
        page += "</div>";
    }
    page += "<p><button>";
    page += htmlEscape(tr(S_PORTAL_SAVE));
    page += "</button></p></form><p><a href='/?rescan=1'>";
    page += htmlEscape(tr(S_PORTAL_RESCAN));
    page += "</a></p></body></html>";
    server->send(200, "text/html; charset=utf-8", page);
}

static void handleSave()
{
    String ssid = server->arg("other");
    ssid.trim();
    if (ssid.length() == 0)
        ssid = server->arg("ssid");
    String pass = server->arg("pass");
    if (ssid.length() == 0 || ssid.length() > 32 || pass.length() > 63)
    {
        server->sendHeader("Location", "/");
        server->send(302, "text/plain", "");
        return;
    }
    store.putString("ssid", ssid);
    store.putString("pass", pass);
    Serial.println("Wi-Fi: network saved"); // never the name or password
    if (askCity && server->hasArg("city"))
    {
        int k = server->arg("city").toInt();
        if (k >= 0 && k < CITY_COUNT)
        {
            setCity(k);
            saveSettings();
            Serial.printf("City from the phone: %s\n", CITIES[k].name);
        }
    }
    String page = "<!doctype html><html><head>";
    page += PAGE_STYLE;
    page += "</head><body><h2>";
    page += htmlEscape(tr(S_PORTAL_SAVED));
    page += "</h2></body></html>";
    server->send(200, "text/html; charset=utf-8", page);
    pendingConnect = true; // give the phone a moment to get the page, then switch over
    savedAt = millis();
}

static void handleOther()
{
    // Phones probe a few URLs to detect a captive portal: send them all to the form.
    server->sendHeader("Location", String("http://") + WIFI_SETUP_IP + "/");
    server->send(302, "text/plain", "");
}

// The login-network probes iOS, macOS, Android and Windows use. Answering them
// with the form itself (200) rather than a redirect makes the phone show its
// login sheet sooner, and that sheet then shows the form straight away.
static const char *const PROBES[] = {"/hotspot-detect.html", "/library/test/success.html", "/generate_204",
                                     "/gen_204", "/connecttest.txt", "/ncsi.txt", "/canonical.html"};

void wifiStartSetup()
{
    if (state == WIFI_SETUP)
        return;
    radioOff();
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(WIFI_SETUP_SSID); // open network: it only lives for the few minutes of setup
    scan();
    dns = new DNSServer();
    dns->start(53, "*", WiFi.softAPIP());
    server = new WebServer(80);
    static const char *HEADERS[] = {"User-Agent"};
    server->collectHeaders(HEADERS, 1);
    server->on("/", HTTP_GET, handleRoot);
    for (const char *probe : PROBES)
        server->on(probe, HTTP_GET, handleRoot);
    server->on("/save", HTTP_POST, handleSave);
    server->onNotFound(handleOther);
    server->begin();
    failed = false;
    pendingConnect = false;
    phoneJoined = pageOpened = false;
    lastStations = 0;
    Serial.printf("Wi-Fi: setup access point up, %d networks seen\n", scannedCount);
    setState(WIFI_SETUP);
}

static void stopPortal()
{
    if (server)
    {
        server->stop();
        delete server;
        server = nullptr;
    }
    if (dns)
    {
        dns->stop();
        delete dns;
        dns = nullptr;
    }
    WiFi.softAPdisconnect(true);
}

void wifiStopSetup()
{
    if (state != WIFI_SETUP)
        return;
    stopPortal();
    radioOff();
    setState(WIFI_IDLE);
}

void wifiForget()
{
    stopPortal();
    radioOff();
    store.remove("ssid");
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
    case WIFI_SETUP:
        dns->processNextRequest();
        server->handleClient();
        if (millis() - lastStationPoll > 500)
        {
            lastStationPoll = millis();
            int n = WiFi.softAPgetStationNum();
            if (n != lastStations)
            {
                lastStations = n;
                if (n > 0 && !phoneJoined)
                {
                    phoneJoined = true;
                    Serial.println("Wi-Fi setup: a phone joined");
                }
                changed = true;
            }
        }
        if (pendingConnect && millis() - savedAt > 1500)
        {
            pendingConnect = false;
            stopPortal();
            radioOff();
            setState(WIFI_IDLE);
            wifiConnect(true);
        }
        else if (millis() - stateAt > SETUP_TIMEOUT_MS)
            wifiStopSetup();
        break;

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
