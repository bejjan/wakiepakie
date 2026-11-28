// State shared between the firmware thread (the sketch, the shims) and the
// host side (window, audio, stdin). Plain C++ so the Objective-C++ window can
// include it.
#pragma once

#include <atomic>
#include <cstdint>
#include <string>

namespace sim
{

const int W = 600, H = 600;

// ---- Panel: what the e-paper shows (copied from the frame buffer on update) --

// Copies a frame (one byte per pixel, 0 black .. 7 white) to the panel.
void panelShow(const uint8_t *frame, bool full);
// Copies the panel out if it changed since *version; returns true if it did.
bool panelTake(uint8_t *out, uint32_t *version);

extern std::atomic<bool> frontlightOn;
extern std::atomic<int> frontlightLevel; // 0-63

// ---- Touch: mouse button = finger --------------------------------------------

void touchDown(int x, int y);
void touchMove(int x, int y);
void touchUp();

// ---- Buzzer ----------------------------------------------------------------------

extern std::atomic<bool> buzzerOn;
extern std::atomic<float> buzzerHz;
void audioStart(); // CoreAudio output (sim/src/window.mm)

// ---- Serial: stdin ---------------------------------------------------------------

// Reads stdin into Serial. Lines starting with '~' are for the simulator
// itself, so scripts can drive the same paths as the window:
//   ~down X Y   finger down (or moved) at X,Y     ~up     finger lifted
//   ~tap X Y    down, 80 ms, up                     ~shot   save the panel as a PNG
//   ~rebuild    build now (and relaunch if it changed)   ~quit
void serialStartReader();

// Set by the window: saves the window's own drawing as a PNG (for ~shot).
extern bool (*windowShot)(const char *path);

// 8-bit grey PNG of a 600x600 frame (0 black .. 7 white); framedump_sim.cpp.
bool writePng(const char *path, const uint8_t *frame);

// ---- Paths and options -------------------------------------------------------------

extern std::string prefsPath;  // Preferences, as JSON
extern std::string outDir;     // frame dumps ('Z')
extern bool mute;

// Runs setup() and then loop() forever, on the calling thread.
void runFirmware();

// ---- Following the sources (rebuild.cpp) ------------------------------------------

extern std::string srcDir; // the sketch being run (--src)
extern std::string simDir; // this sim/ folder (--sim), for make
extern int startScreen;    // --screen: where a relaunch picks up
extern std::atomic<bool> autoRebuild;

enum BuildStatus
{
    BUILD_OK,
    BUILD_RUNNING,
    BUILD_FAILED,      // the last build failed; this is the last good one
    BUILD_UP_TO_DATE,  // a requested rebuild found nothing to do (shown briefly)
};
extern std::atomic<int> buildStatus;

void watchStart();     // polls the sources; builds when asked or (autoRebuild) on a change
void requestRebuild(); // Rebuild Now
void afterSetup();     // on the sketch's thread: open startScreen
std::string runningInfo(); // "pr/setup-flow (modified) · built 20:14:03"
[[noreturn]] void relaunch(int screenId); // exec the binary again; -1: the boot screen

} // namespace sim
