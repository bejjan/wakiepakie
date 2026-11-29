// Wi-Fi: phone setup through a captive portal, clock sync over NTP, and (in
// the future) OTA updates. The clock works fully offline; Wi-Fi only sets
// the time.
//
// Setup: the clock opens an open access point "wakiepakie-setup" with a
// captive portal (192.168.4.1) listing the networks it can see. The phone
// joins it (the on-screen QR code does that), picks a network and types the
// password. Credentials are stored on the device only (Preferences), never
// printed or logged.
//
// It connects at boot, daily at 03:00, and while the Wi-Fi or update page is
// open - never during the wake-up show. After a sync the radio is turned off.
#pragma once

#include <stdint.h>
#include <stddef.h>

enum WifiState : uint8_t
{
    WIFI_IDLE,       // radio off
    WIFI_SETUP,      // access point + portal running
    WIFI_CONNECTING, // joining the saved network
    WIFI_CONNECTED,  // joined (stays up while a Wi-Fi page is open, or until synced)
};

void wifiBegin();
void wifiTick();

WifiState wifiState();
bool wifiHasCredentials();
bool wifiLastAttemptFailed();
// Copies the saved network name (empty if none).
void wifiSsid(char *out, size_t size);
// Signal strength 0-4 from the last connection.
int wifiBars();
// "192.168.1.42" while connected, else empty.
void wifiIp(char *out, size_t size);
// Unix time of the last successful clock sync, 0 if never.
uint32_t wifiLastSync();

// Connect now (if there are credentials); stays connected while keepUp.
void wifiConnect(bool keepUp);
// The Wi-Fi pages call this as they close: the radio may go off again.
void wifiRelease();
void wifiStartSetup();
// First-time setup: the phone page also asks which city (design Update 15).
// Set before wifiStartSetup(); TEKNIK's "Byt nätverk" leaves it off.
void wifiAskCity(bool ask);
void wifiStopSetup();
void wifiForget();

// Set by the Wi-Fi module when something the screens show has changed.
bool wifiTakeChange();

// How far the phone has got on the setup network (T5 shows it live).
enum WifiSetupStage : uint8_t
{
    SETUP_WAITING,      // no phone yet
    SETUP_PHONE_JOINED, // a phone joined the setup network
    SETUP_PAGE_OPEN,    // the phone's browser opened the form
};
WifiSetupStage wifiSetupStage();

// Typing the network on the clock instead (the fallback): the networks it can
// see, a fresh scan (a few seconds), and connecting with what was typed.
int wifiScannedCount();
const char *wifiScannedName(int i);
void wifiScanNow();
void wifiUseNetwork(const char *ssid, const char *pass);

static const char *const WIFI_SETUP_SSID = "wakiepakie-setup";
static const char *const WIFI_SETUP_IP = "192.168.4.1";
