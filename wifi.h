// Wi-Fi: the network is picked and its password typed on the clock (T5b, T5c);
// it sets the clock over NTP and fetches the weather and updates. The clock
// works fully offline. Credentials are stored on the device only
// (Preferences), never printed or logged.
//
// It connects at boot, daily at 03:00, and while the Wi-Fi or update page is
// open - never during the wake-up show. After a sync the radio is turned off.
#pragma once

#include <stdint.h>
#include <stddef.h>

enum WifiState : uint8_t
{
    WIFI_IDLE,       // radio off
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
void wifiForget();

// Set by the Wi-Fi module when something the screens show has changed.
bool wifiTakeChange();

// Setting it up: the networks the clock can see (strongest first), a fresh scan that
// runs in the background (2-4 s; wifiScanning() until it's done), and connecting with
// what was typed (saved once it has worked).
int wifiScannedCount();
const char *wifiScannedName(int i);
void wifiScanStart();
bool wifiScanning();
void wifiUseNetwork(const char *ssid, const char *pass);
