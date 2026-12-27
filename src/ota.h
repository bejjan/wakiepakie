// Over-the-air updates from GitHub releases.
//
// Each release carries the firmware (wakiepakie.bin) and a manifest:
//   {"version": "0.4.0", "url": "https://.../wakiepakie.bin", "size": 1141413, "sha256": "3f9c..."}
// The clock fetches the newest release's manifest from a fixed address
// (OTA_MANIFEST_URL, or a test URL set over serial with 'U'), and if the
// version is newer than FW_VERSION it downloads the firmware into the other
// program slot, checks size and sha256, and restarts into it. The new
// version confirms itself after a minute of running; if it crashes or
// restarts before that, the bootloader goes back to the previous one.
//
// Never during the wake-up show or within an hour of the alarm.
#pragma once

#include <stdint.h>

static const char *const OTA_MANIFEST_URL =
    "https://github.com/bejjan/wakiepakie/releases/latest/download/manifest.json";

enum OtaState : uint8_t
{
    OTA_IDLE,
    OTA_WAITING_WIFI, // asked to check; waiting for Wi-Fi
    OTA_CHECKING,
    OTA_UP_TO_DATE,
    OTA_AVAILABLE,
    OTA_INSTALLING,
    OTA_FAILED,
    OTA_RESTARTING,
};

void otaBegin(); // at boot, after Preferences
void otaTick();  // from loop()

// Check for an update; with install, install it straight away if there is one.
void otaRequest(bool install);
// Install the update found by the last check.
void otaInstall();

OtaState otaState();
const char *otaNewVersion(); // from the last manifest, "" if none
int otaProgress();           // 0-100 while installing
const char *otaError();      // why the last attempt failed

// The manifest address: the default, or a test channel set over serial.
void otaSetManifestUrl(const char *url); // "" resets to OTA_MANIFEST_URL
const char *otaManifestUrl();

// True when the running firmware was just installed and hasn't confirmed itself yet.
bool otaPendingConfirm();

// Compares "a.b.c" version strings: <0, 0, >0.
int otaCompareVersions(const char *a, const char *b);

// Called while installing, so the screen can show progress.
extern void (*otaOnProgress)(int percent);
