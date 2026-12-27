#include "ota.h"
#include "scan.h"

#include "app.h"
#include "github_roots.h"

#include "http_body.h"
#include <Preferences.h>
#include <Update.h>
#include <memory>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>

void (*otaOnProgress)(int percent) = nullptr;

static Preferences store; // namespace "wakieota": url
static OtaState state = OTA_IDLE;
static bool installWhenFound = false, pendingConfirm = false, releaseWifi = false;
static char newVersion[16] = "", error[64] = "", binUrl[256] = "", binSha[65] = "";
static uint32_t binSize = 0;
static int progress = 0;
static String manifestUrl;
static unsigned long waitingSince = 0;

static const unsigned long CONFIRM_AFTER_MS = 60000; // a new version confirms itself after a minute
static const unsigned long WIFI_WAIT_MS = 30000;

// The core normally confirms a new version the moment it boots, which would
// make rollback useless. Returning true here leaves it to otaTick().
extern "C" bool verifyRollbackLater()
{
    return true;
}

static void setState(OtaState s)
{
    state = s;
    // Done (not installing): a background check lets the radio go off again.
    bool finished = s == OTA_UP_TO_DATE || s == OTA_FAILED || (s == OTA_AVAILABLE && !installWhenFound);
    if (finished && releaseWifi)
    {
        releaseWifi = false;
        wifiRelease();
    }
    Serial.printf("OTA: state %d%s%s\n", s, error[0] && s == OTA_FAILED ? ", " : "",
                  s == OTA_FAILED ? error : "");
}

static void fail(const char *why)
{
    snprintf(error, sizeof(error), "%s", why);
    setState(OTA_FAILED);
}

// ---- Versions and the manifest ----------------------------------------------------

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

// Minimal reader for the manifest we write ourselves: "key": "value" or "key": 123.
static bool jsonField(const String &json, const char *key, char *out, size_t size)
{
    String pattern = String("\"") + key + "\"";
    int k = json.indexOf(pattern);
    if (k < 0)
        return false;
    int colon = json.indexOf(':', k + pattern.length());
    if (colon < 0)
        return false;
    int i = colon + 1;
    while (i < (int)json.length() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\n' || json[i] == '\r'))
        i++;
    int start, end;
    if (i < (int)json.length() && json[i] == '"')
    {
        start = i + 1;
        end = json.indexOf('"', start);
    }
    else
    {
        start = i;
        end = start;
        while (end < (int)json.length() && isdigit((unsigned char)json[end]))
            end++;
    }
    if (end <= start || (size_t)(end - start) >= size)
        return false;
    snprintf(out, size, "%s", json.substring(start, end).c_str());
    return true;
}

static void prepare(WiFiClientSecure &client, HTTPClient &http)
{
    client.setCACert(GITHUB_ROOTS);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); // GitHub redirects downloads to its file servers
    http.setUserAgent("wakiepakie/" FW_VERSION);
    http.setTimeout(15000);
    http.useHTTP10(true); // see http_body.h
}

static void check()
{
    setState(OTA_CHECKING);
    WiFiClientSecure client;
    HTTPClient http;
    prepare(client, http);
    if (!http.begin(client, manifestUrl))
    {
        fail("bad manifest address");
        return;
    }
    int code = http.GET();
    if (code != 200)
    {
        char why[48];
        snprintf(why, sizeof(why), code < 0 ? "no connection (%d)" : "HTTP %d", code);
        http.end();
        fail(why);
        return;
    }
    String json;
    bool all = httpBody(http, json);
    http.end();

    char size[16];
    if (!all || !jsonField(json, "version", newVersion, sizeof(newVersion)) || !jsonField(json, "url", binUrl, sizeof(binUrl)) ||
        !jsonField(json, "sha256", binSha, sizeof(binSha)) || !jsonField(json, "size", size, sizeof(size)) ||
        strlen(binSha) != 64)
    {
        newVersion[0] = 0;
        fail("bad manifest");
        return;
    }
    binSize = strtoul(size, nullptr, 10);
    Serial.printf("OTA: newest is %s (%lu bytes), running %s\n", newVersion, (unsigned long)binSize, FW_VERSION);
    if (otaCompareVersions(newVersion, FW_VERSION) <= 0)
    {
        setState(OTA_UP_TO_DATE);
        return;
    }
    setState(OTA_AVAILABLE);
    if (installWhenFound)
        otaInstall();
}

// ---- Installing -------------------------------------------------------------------------

static void reportProgress(int percent)
{
    if (percent == progress)
        return;
    progress = percent;
    if (otaOnProgress)
        otaOnProgress(percent);
}

void otaInstall()
{
    if (state != OTA_AVAILABLE || showActive())
        return;
    if (binSize == 0 || binSize > (uint32_t)ESP.getFreeSketchSpace())
    {
        fail("doesn't fit");
        return;
    }
    progress = -1;
    setState(OTA_INSTALLING);
    reportProgress(0);

    WiFiClientSecure client;
    HTTPClient http;
    prepare(client, http);
    if (!http.begin(client, binUrl))
    {
        fail("bad firmware address");
        return;
    }
    int code = http.GET();
    if (code != 200)
    {
        char why[48];
        snprintf(why, sizeof(why), code < 0 ? "download failed (%d)" : "download: HTTP %d", code);
        http.end();
        fail(why);
        return;
    }
    int length = http.getSize();
    if (length > 0 && (uint32_t)length != binSize)
    {
        http.end();
        fail("size doesn't match the manifest");
        return;
    }
    if (!Update.begin(binSize))
    {
        http.end();
        fail(Update.errorString());
        return;
    }

    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    mbedtls_sha256_starts(&sha, 0);
    WiFiClient *stream = http.getStreamPtr();
    static const size_t PIECE = 4096;
    std::unique_ptr<uint8_t[]> buf(new (std::nothrow) uint8_t[PIECE]);
    if (!buf)
    {
        Update.abort();
        http.end();
        fail("out of memory");
        return;
    }
    uint32_t done = 0;
    unsigned long lastData = millis();
    while (done < binSize)
    {
        size_t avail = stream->available();
        if (!avail)
        {
            if (!http.connected() || millis() - lastData > 20000)
                break;
            delay(5);
            continue;
        }
        size_t n = stream->readBytes(buf.get(), min(avail, min(PIECE, (size_t)(binSize - done))));
        if (n == 0)
            continue;
        lastData = millis();
        mbedtls_sha256_update(&sha, buf.get(), n);
        if (Update.write(buf.get(), n) != n)
            break;
        done += n;
        reportProgress(done * 100 / binSize);
    }
    http.end();

    uint8_t digest[32];
    mbedtls_sha256_finish(&sha, digest);
    mbedtls_sha256_free(&sha);
    char hex[65];
    for (int i = 0; i < 32; i++)
        sprintf(hex + 2 * i, "%02x", digest[i]);

    if (done != binSize)
    {
        Update.abort();
        fail(Update.hasError() ? Update.errorString() : "download cut off");
        return;
    }
    if (strcasecmp(hex, binSha) != 0)
    {
        Update.abort();
        fail("checksum doesn't match");
        return;
    }
    if (!Update.end()) // also checks the image itself, and switches the boot slot
    {
        fail(Update.errorString());
        return;
    }
    Serial.printf("OTA: %s installed, restarting\n", newVersion);
    setState(OTA_RESTARTING);
}

// ---- State, boot and tick ------------------------------------------------------------------

void otaBegin()
{
    store.begin("wakieota", false);
    manifestUrl = store.getString("url", "");
    if (manifestUrl.length() == 0)
        manifestUrl = OTA_MANIFEST_URL;

    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t img;
    pendingConfirm = esp_ota_get_state_partition(running, &img) == ESP_OK && img == ESP_OTA_IMG_PENDING_VERIFY;
    Serial.printf("OTA: running %s from %s%s\n", FW_VERSION, running ? running->label : "?",
                  pendingConfirm ? ", new: will confirm after a minute" : "");
}

void otaTick()
{
    // A new version proves itself by running for a minute (the clock drew,
    // touch and the main loop work); then it's kept.
    if (pendingConfirm && millis() > CONFIRM_AFTER_MS)
    {
        pendingConfirm = false;
        esp_ota_mark_app_valid_cancel_rollback();
        Serial.printf("OTA: %s confirmed\n", FW_VERSION);
    }

    if (state == OTA_WAITING_WIFI)
    {
        if (showActive())
        {
            fail("busy with the alarm");
            return;
        }
        if (wifiState() == WIFI_CONNECTED)
            check();
        else if (!wifiHasCredentials())
            fail("no Wi-Fi");
        else if (wifiState() == WIFI_IDLE && wifiLastAttemptFailed())
            fail("couldn't connect to Wi-Fi");
        else if (millis() - waitingSince > WIFI_WAIT_MS)
            fail("Wi-Fi took too long");
    }
    else if (state == OTA_RESTARTING)
    {
        delay(1500); // let the screen show it
        ESP.restart();
    }
}

void otaRequest(bool install)
{
    if (state == OTA_INSTALLING || state == OTA_RESTARTING)
        return;
    installWhenFound = install;
    releaseWifi = screen != SCR_UPDATE; // the update page keeps Wi-Fi up itself while open
    error[0] = 0;
    waitingSince = millis();
    setState(OTA_WAITING_WIFI);
    wifiConnect(true);
}

OtaState otaState()
{
    return state;
}

const char *otaNewVersion()
{
    return newVersion;
}

int otaProgress()
{
    return progress < 0 ? 0 : progress;
}

const char *otaError()
{
    return error;
}

void otaSetManifestUrl(const char *url)
{
    if (url && url[0])
    {
        store.putString("url", url);
        manifestUrl = url;
    }
    else
    {
        store.remove("url");
        manifestUrl = OTA_MANIFEST_URL;
    }
    Serial.printf("OTA: manifest %s\n", manifestUrl.c_str());
}

const char *otaManifestUrl()
{
    return manifestUrl.c_str();
}

bool otaPendingConfirm()
{
    return pendingConfirm;
}
