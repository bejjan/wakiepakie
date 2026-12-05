// Wi-Fi and over-the-air updates in the simulator: the same API as wifi.cpp
// and ota.cpp (which aren't compiled here), with no radio. There are never any
// credentials, the setup portal page opens but nothing can join it, and an
// update check fails with "no Wi-Fi", as on a clock that was never set up.

#include "app.h"

#include <ctime>

// ---- Wi-Fi ------------------------------------------------------------------------

static WifiState state = WIFI_IDLE;
static bool changed = false;
static unsigned long stateAt = 0;
static const unsigned long SETUP_TIMEOUT_MS = 5UL * 60 * 1000; // as wifi.cpp

static void setState(WifiState s)
{
    static const char *const NAMES[] = {"off", "setup", "connecting", "connected"};
    state = s;
    stateAt = millis();
    changed = true;
    Serial.printf("Wi-Fi: %s\n", NAMES[s]);
}

void wifiBegin()
{
    Serial.println("Wi-Fi: simulated, no network saved");
}

void wifiTick()
{
    if (state == WIFI_SETUP && millis() - stateAt > SETUP_TIMEOUT_MS)
        setState(WIFI_IDLE);
}

WifiState wifiState()
{
    return state;
}

bool wifiHasCredentials()
{
    return false;
}

bool wifiLastAttemptFailed()
{
    return false;
}

void wifiSsid(char *out, size_t size)
{
    if (size)
        out[0] = 0;
}

int wifiBars()
{
    return 0;
}

void wifiIp(char *out, size_t size)
{
    if (size)
        out[0] = 0;
}

uint32_t wifiLastSync()
{
    return 0;
}

void wifiConnect(bool) {} // nothing saved to connect to

void wifiRelease() {}

void wifiStartSetup()
{
    if (state == WIFI_SETUP)
        return;
    Serial.printf("Wi-Fi: setup access point \"%s\" (simulated: nothing can join)\n", WIFI_SETUP_SSID);
    setState(WIFI_SETUP);
}

void wifiStopSetup()
{
    if (state == WIFI_SETUP)
        setState(WIFI_IDLE);
}

void wifiForget()
{
    Serial.println("Wi-Fi: network forgotten");
    setState(WIFI_IDLE);
}

bool wifiTakeChange()
{
    bool c = changed;
    changed = false;
    return c;
}

// ---- OTA ------------------------------------------------------------------------------

void (*otaOnProgress)(int percent) = nullptr;

static OtaState otaStateNow = OTA_IDLE;
static char otaErr[64] = "";
static String manifestUrl = OTA_MANIFEST_URL;

void otaBegin()
{
    Serial.printf("OTA: running %s (simulator)\n", FW_VERSION);
}

void otaTick() {}

void otaRequest(bool)
{
    snprintf(otaErr, sizeof(otaErr), "no Wi-Fi");
    otaStateNow = OTA_FAILED;
    Serial.printf("OTA: state %d, %s\n", otaStateNow, otaErr);
}

void otaInstall()
{
    otaRequest(true);
}

OtaState otaState()
{
    return otaStateNow;
}

const char *otaNewVersion()
{
    return "";
}

int otaProgress()
{
    return 0;
}

const char *otaError()
{
    return otaErr;
}

void otaSetManifestUrl(const char *url)
{
    manifestUrl = url && url[0] ? url : OTA_MANIFEST_URL;
    Serial.printf("OTA: manifest %s\n", manifestUrl.c_str());
}

const char *otaManifestUrl()
{
    return manifestUrl.c_str();
}

bool otaPendingConfirm()
{
    return false;
}

// Same as ota.cpp.
int otaCompareVersions(const char *a, const char *b)
{
    int x[3] = {0, 0, 0}, y[3] = {0, 0, 0};
    sscanf(a, "%d.%d.%d", &x[0], &x[1], &x[2]);
    sscanf(b, "%d.%d.%d", &y[0], &y[1], &y[2]);
    for (int i = 0; i < 3; i++)
        if (x[i] != y[i])
            return x[i] < y[i] ? -1 : 1;
    return 0;
}
