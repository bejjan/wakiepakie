# wakiepakie

**An alarm clock that wakes my 7-year-old with… me. Loudly.**

<p align="center"><img src="docs/screenshots/hero.png" alt="Three screens from the wake-up show: a cartoon face shouting GOD MORRRGON, holding up a hand for a high five, and giving a thumbs-up" width="900"></p>

wakiepakie is a home-made alarm clock for one very specific 7-year-old. Instead of a beep, she gets a pixel-art cartoon of me that whispers, shouts, pulls faces and demands high fives until she's out of bed.

It runs on a little square e-paper screen that can only do black and white at about five frames a second, so it leans into that: choppy, loud, over-the-top party-game energy, with the whole screen flashing on the beat. Everything else (the clock, the settings) stays calm and big enough for small fingers.

The clock speaks Swedish by default. English is one setting away.

## The morning show

When the alarm goes off, the frontlight fades up like a sunrise and the show starts. It keeps going, and gets wilder, until she's up.

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/show-1-psst.png" width="260" alt="Psst screen"> | <img src="docs/screenshots/show-2-shout.png" width="260" alt="Shout screen"> | <img src="docs/screenshots/show-3-vaakna.png" width="260" alt="Inverted grimace screen"> |
| **Psst…** a gentle start | **GOD MORRRGON!!!** | **VAAAKNA!!!** The whole screen flashes on the beat |
| <img src="docs/screenshots/show-4-high-five.png" width="260" alt="High five screen"> | <img src="docs/screenshots/show-5-snooze.png" width="260" alt="Snooze screen"> | <img src="docs/screenshots/show-6-youre-up.png" width="260" alt="Thumbs-up reward screen"> |
| **GE MIG FEM!** Three high fives to stop it | **Snooze:** five more minutes, but it breaks the streak | **DU ÄR UPPE!** Thumbs up, plus mornings in a row |

How wild it gets is up to her: *Lugn* (calm, no flashing), *Busig* (silly) or *VILD!* (everything).

## The rest of the day

| | | | |
|:---:|:---:|:---:|:---:|
| <img src="docs/screenshots/clock-digital.png" width="190" alt="Digital clock"> | <img src="docs/screenshots/clock-analog.png" width="190" alt="Analog clock"> | <img src="docs/screenshots/night.png" width="190" alt="Night screen"> | <img src="docs/screenshots/too-early.png" width="190" alt="Too early screen"> |
| Digital clock, with me dozing in the corner | Or analog: when the short hand points at the sun, she can get up | Night mode: dark and quiet | Tap too early and I send her back to bed |

## Settings she can change herself

Everything she might want to fiddle with is a chunky toy-box tile, and most choices are made by picking one of my faces.

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/settings.png" width="260" alt="Settings menu"> | <img src="docs/screenshots/settings-volume.png" width="260" alt="Volume as five faces"> | <img src="docs/screenshots/set-alarm.png" width="260" alt="Set alarm screen"> |
| The toy-box menu | *How loud should I shout?* From whisper to SHOUT | Setting the alarm. The switch knob is my face, awake or asleep |

The technical stuff lives behind the black TEKNIK tile: language, when night mode starts, Wi-Fi (set up from your phone with a QR code; the clock then sets its own time) and updates over the air, which it can install by itself at night.

| | |
|:---:|:---:|
| <img src="docs/screenshots/tech-menu.png" width="260" alt="TEKNIK menu"> | <img src="docs/screenshots/wifi-setup.png" width="260" alt="Wi-Fi setup with QR code"> |
| TEKNIK: the technical settings | Wi-Fi setup: scan, pick your network, done |

The screenshots come from the design; the firmware draws the same layouts with a few simplifications (for example, the tiles aren't tilted).

## The hardware

- A [Soldered Inkplate 4TEMPERA](https://soldered.com/product/inkplate-4-tempera/): ESP32, 4.7" square 600×600 e-paper, touchscreen, frontlight, buzzer and a real-time clock.
- The buzzer plays one tone at a time (roughly D5 to F#7), so every tune is a beeped melody. You can add your own tune in RTTTL format over serial.
- The e-paper does fast 1-bit partial updates (about 180 ms) and slow full refreshes that flash. The flash is part of the show.

Status: work in progress.

## Under the hood

### Toolchain

```bash
brew install arduino-cli
arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/SolderedElectronics/Dasduino-Board-Definitions-for-Arduino-IDE/master/package_Dasduino_Boards_index.json
arduino-cli core update-index
arduino-cli core install Inkplate_Boards:esp32
arduino-cli lib install InkplateLibrary
```

Board FQBN: `Inkplate_Boards:esp32:Inkplate4TEMPERA`

### Screens

The UI follows the Figma design ("wakiepakie UI"): the clock (digital or analog) with a sleeping head, a toy-box alarm screen, night screens, her everyday settings, the grown-ups' TEKNIK settings, and the wake-up show starring an illustrated parent.

- `screens_everyday.cpp`: clock, set alarm, night and "too early", plus the screen dispatcher and night timing.
- `screens_settings.cpp`: her settings (alarm time, alarm on/off, volume, tune, how wild, clock, sunrise light) and the black TEKNIK tile, which opens the technical settings.
- `screens_tech.cpp`: TEKNIK: Wi-Fi, language, night mode start, clock source, updates, and tests (demos, touch and edge calibration).
- `show.cpp`: the wake-up show (peek, shout, inverted strobe, three high fives, snooze, "you're up" with a streak). It runs until she's up; any snooze resets the streak.
- `wifi.cpp`: Wi-Fi setup and the clock sync (below).
- `ui.cpp`: the design's drawing language (outlined titles, panels, stripes, bursts, icons) and the tap targets.
- `faces.cpp`: the face bitmaps from `art/`, or drawn placeholders when `art/` is missing.

Night mode starts at a time set under TEKNIK (default 19:30) and ends at the alarm (07:00 if it's off). A 2 s press on the night screen shows the normal clock for 3 minutes, so a grown-up can set the alarm at bedtime.

### Wi-Fi and the clock

The clock works fully offline (set the time over serial with `T`). With Wi-Fi it sets its own time:

- **Setup:** TEKNIK → Wi-Fi → "Anslut med telefonen" opens an open access point `wakiepakie-setup` for 5 minutes, with a captive portal at 192.168.4.1. The on-screen QR code joins it. Pick a network and type the password. Credentials are stored on the device only (Preferences) and never printed.
- **Sync:** NTP with Europe/Stockholm time (summer time included), written to the RTC. It connects at boot, daily at 03:00 and while the Wi-Fi or update page is open, never during the wake-up show, and turns the radio off afterwards.

### Updates over Wi-Fi (OTA)

The clock updates itself from this repo's GitHub releases. The partition scheme has two app slots (`min_spiffs` in `sketch.yaml`, 2 × 1.9 MB; the firmware is ~1.3 MB), so a new version is written next to the running one.

- **The release:** `scripts/release.sh` builds the firmware, writes `manifest.json` (`version`, `url`, `size`, `sha256`) and publishes both files as release `v<FW_VERSION>` with `gh`. Bump `FW_VERSION` in `app.h` first, and commit and push.
- **On the clock:** it fetches `releases/latest/download/manifest.json` over HTTPS (with GitHub's root certificates built in, `github_roots.h`). If the version is newer, it downloads the firmware into the other slot, checks size and sha256, and restarts into it. You can do this from TEKNIK → Uppdatering, or let it run at 03:00 with "automatiskt på natten" on. It never updates during the show or within an hour of the alarm.
- **Rollback:** a new version confirms itself after a minute of running. If it crashes or restarts before then, the bootloader goes back to the previous version.
- **Testing:** `scripts/release.sh --prerelease` publishes a release that the default "latest" check skips. Point a clock at it over serial with `U https://github.com/bejjan/wakiepakie/releases/download/v<version>/manifest.json`, then send `O install` or use the update page. `U` alone switches back.

The checksum proves the download is intact, not who made it. Signing releases would be the next step if that matters.

### Debugging screens

Serial `Z` sends the 1-bit frame buffer (45,000 bytes after a `FRAME 45000` line). Decoded LSB-first per byte and rotated 90°, it gives the 600×600 screen as an image, to compare with the design exports.

### Simulator (macOS)

`sim/run.sh` runs the UI on the Mac, without flashing: the sketch's own sources, compiled with clang against small stand-ins for the Arduino core and the Inkplate library (`sim/include`, `sim/src`). Drawing goes through the installed InkplateLibrary's own Adafruit_GFX, so text and shapes look as they do on the device. It needs the Xcode command line tools and the toolchain above, nothing else.

```bash
sim/run.sh                       # build if needed, open the 600×600 window
sim/run.sh --src ~/wakiepakie    # run the firmware in another checkout, as it is on disk
sim/run.sh --fresh               # forget saved settings first: starts like a new clock
sim/run.sh --mute                # also: --scale 1.5, --headless, --no-watch
```

- **Always the latest code:** while it runs, it watches the firmware's sources (`*.ino`, `*.cpp`, `*.h`, `fonts/`, `art/`, and `sim/` itself). On a save it rebuilds and relaunches on the same screen, keeping the settings and the clock. If the build fails, the last good build keeps running: the errors are in the terminal and a red strip says so in the window. The Simulator menu has **Rebuild Now** (⌘R) and the **Rebuild Automatically on Save** switch. The window title shows the branch, "(modified)" for uncommitted edits, and when it was built.
- **Another checkout:** `--src` builds the sketch in that folder (any branch, uncommitted edits included) with this `sim/` folder's stand-ins, into its own folder under `sim/build/`. Nothing is merged or pulled.
- **Touch:** the mouse is a finger. Holding the button holds the finger, so the repeating arrows and long presses work.
- **Serial:** the terminal is the serial monitor; type the usual commands (`S`, `T 07:00`, `G 21`, `W x y`). `Z` saves the frame buffer as a PNG in `sim/out/`.
- **Scripting:** lines starting with `~` go to the simulator: `~down x y`, `~up`, `~tap x y`, `~shot` (the panel and the window as PNGs), `~rebuild`, `~quit`. With `--headless`, a script can step through screens and collect screenshots.
- **Hardware:** the window shows what the last screen update sent, and the frontlight warms the paper. The buzzer plays through the Mac's speakers. The RTC is the Mac's clock (in the Mac's time zone) plus whatever `T` or the clock page set. The battery reads 80 % (`WAKIE_SIM_BATTERY=charging`, `none` or a percentage changes it). Settings are kept in `sim/prefs.json`. A restart (factory reset, update) starts the simulator over; a factory reset only clears `sim/prefs.json`.
- **Not simulated:** Wi-Fi, NTP and updates (`wifi.cpp`, `ota.cpp`): there is never a saved network, the setup page opens but nothing can join, and an update check fails with "no Wi-Fi". The e-paper's refresh time isn't simulated either.

### Fonts and text

The fonts in `fonts/` cover Latin-1 (0x20–0xFF), so å ä ö work. Strings in the code are plain UTF-8; `printCentered()` converts them with `utf8ToLatin1()` (`text.cpp`). Translations live in `strings.h` (Swedish default, English).

To regenerate a font (needs `brew install freetype` and `brew install --cask font-freefont`):

```bash
FT=$(brew --prefix freetype)
cc -O2 -w ~/Documents/Arduino/libraries/InkplateLibrary/extras/fontconvert/fontconvert.c -I$FT/include/freetype2 -L$FT/lib -lfreetype -o /tmp/fontconvert
/tmp/fontconvert ~/Library/Fonts/FreeSans.otf 18 32 255 > fonts/FreeSans18pt8b.h
```

### Host tests

```bash
mkdir -p build
c++ -std=c++17 -I. test/rtttl_test.cpp rtttl.cpp tunes.cpp -o build/rtttl_test && build/rtttl_test
c++ -std=c++17 -I. test/text_test.cpp text.cpp -o build/text_test && build/text_test
c++ -std=c++17 -I. test/sun_test.cpp sun.cpp -o build/sun_test && build/sun_test
```
