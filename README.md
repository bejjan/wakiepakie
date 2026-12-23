# wakiepakie

**An alarm clock that wakes my 7-year-old with… me. Loudly.**

<p align="center"><img src="docs/screenshots/hero.png" alt="Three screens from the wake-up show: a cartoon face shouting GOD MORRRGON, holding up a hand for a high five, and cheering with both fists" width="900"></p>

wakiepakie is a home-made alarm clock for one very specific 7-year-old. Instead of a beep, she gets a pixel-art cartoon of me that whispers, shouts, pulls faces and demands high fives until she's out of bed.

It runs on a little square e-paper screen that can only do black and white at about five frames a second, so it leans into that: choppy, loud, over-the-top party-game energy, with the whole screen flashing on the beat. Everything else (the clock, the settings) stays calm and big enough for small fingers.

The clock speaks Swedish by default. English is one setting away.

## The morning show

When the alarm goes off, the frontlight fades up like a sunrise and the show starts. It keeps going, and gets wilder, until she's up.

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/show-1-psst.png" width="260" alt="Psst screen"> | <img src="docs/screenshots/show-2-shout.png" width="260" alt="Shout screen"> | <img src="docs/screenshots/show-3-vaakna.png" width="260" alt="Inverted shocked face screen"> |
| **Psst…** a gentle start | **GOD MORRRGON!!!** | **VAAAKNA!!!** The whole screen flashes on the beat |
| <img src="docs/screenshots/show-4-high-five.png" width="260" alt="High five screen"> | <img src="docs/screenshots/show-5-snooze.png" width="260" alt="Snooze screen"> | <img src="docs/screenshots/show-6-youre-up.png" width="260" alt="Cheering reward screen"> |
| **GE MIG 3 HIGH FIVES!** Three high fives on the bobbing hand stop it | **Snooze:** five more minutes, from the button in the corner | **DU ÄR UPPE!** Fists up, then back to a sunrise clock |

How wild it gets is up to her: *Lugn* (calm, no flashing), *Busig* (silly) or *VILD!* (everything). Too sleepy for buttons? Shaking the clock snoozes it too.

## The rest of the day

| | | | |
|:---:|:---:|:---:|:---:|
| <img src="docs/screenshots/clock-digital.png" width="190" alt="Kompis clock face with a sunny sky"> | <img src="docs/screenshots/clock-analog.png" width="190" alt="Analog clock with arms as the hands"> | <img src="docs/screenshots/night.png" width="190" alt="Night screen"> | <img src="docs/screenshots/too-early.png" width="190" alt="Too early screen"> |
| Kompis, the everyday face: my mood (and the sky) follows the weather | Or analog, with my arms as the hands | Night mode: dark and quiet | Tap too early and I send her back to bed, with the time left |

## Settings she can change herself

Everything she might want to fiddle with is a chunky toy-box tile, and most choices are made by picking one of my faces.

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/settings.png" width="260" alt="Settings menu"> | <img src="docs/screenshots/settings-volume.png" width="260" alt="Volume as three faces: off, low, normal"> | <img src="docs/screenshots/set-alarm.png" width="260" alt="Set alarm screen"> |
| The toy-box menu | *How loud should I shout?* Off, a whisper, or SHOUT | Setting the alarm. The switch knob is my face, awake or asleep |

The technical stuff lives behind the System tile: Wi-Fi (pick your network and type the password right on the clock; it then sets its own time), where you live, language, night mode, the lamp (a slow sunrise when the alarm goes off, a soft night light that follows the room while it charges, and a wave at the side of the clock to switch it on), updates over the air (which it can install by itself at night) and a factory reset.

| | |
|:---:|:---:|
| <img src="docs/screenshots/tech-menu.png" width="260" alt="System menu"> | <img src="docs/screenshots/wifi-setup.png" width="260" alt="Wi-Fi network list"> |
| System: the technical settings | Wi-Fi: pick your network, type the password on the clock |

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

The UI follows the Figma design ("wakiepakie UI"): the clock (digital or analog) with a sleeping head, a toy-box alarm screen, night screens, her everyday settings, the grown-ups' System settings, and the wake-up show starring an illustrated parent.

- `screens_everyday.cpp`: clock, set alarm, night and "too early", plus the screen dispatcher and night timing.
- `screens_settings.cpp`: her settings (alarm time, alarm on/off, volume, tune, how wild, clock, shake to snooze) and the black System tile, which opens the technical settings.
- `screens_tech.cpp`: System: Wi-Fi, location, language, night mode, the clock, Ljus (sunrise light, auto light, wave for light) and Avancerat (updates, factory reset, developer mode), plus the developer tools behind the home screen's bug icon (tests, demos, calibration, the theremin).
- `show.cpp`: the wake-up show (peek, shout, inverted strobe, three high fives on the bobbing hand, snooze, "you're up"). It runs until she's up, and afterwards the clock shows the morning (dawn) for a while even if it's still night by the clock. Its bubbles and bursts are sized to their text (bold 24 pt, else bold 18 pt, on two lines if need be).
- `wifi.cpp`: Wi-Fi setup and the clock sync (below).
- `kompis2.cpp`: the Kompis clock face (design Update 49), day and night: a pixel-art landscape in the panel's eight grays (sky, sun or moon, clouds, mountains, forest, the weather) with the character, the time and date, and three plates. Rows 0–230 (date, time, battery) are turned into black-and-white dot patterns, so each minute only that band is sent, as a quick 1-bit update; the grays below are never driven. A change of scene, and every tenth minute, is a full gray refresh (about 1.5 s). The art is in `art/kompis_v2/` (Figma exports); `python3 tools/kompis2gen.py --potta … --pixelify …` packs it and the Potta One and Pixelify Sans glyphs (OFL, from github.com/google/fonts, not kept here) into `art/kompis2_gen.h`.
- `special_days.cpp`: the days Kompis makes something of, and what's said on them: birthdays, and notable days in Sweden (Easter, midsommar, mors dag, Lucia, jul and so on; add to the table there). On such a day the character moves aside for a speech bubble, a tap brings up the next line, and birthdays and New Year get a party hat. The day before the bigger ones is mentioned too. `greetings.cpp` keeps the birthdays, on the clock only: type `+ Name 2019-05-03` (the year is optional) over serial, `- Name` to remove one, `+` to list them. They survive updates, and a factory reset erases them. `# 12-24` shows another day's greeting.
- `theremin.cpp`: the theremin in the developer tools: a hand by the side sensor plays the buzzer (closer is higher, an eight-note pentatonic scale), and tilting the clock sets the volume.
- `ui.cpp`: the design's drawing language (outlined titles, panels, stripes, bursts, icons) and the tap targets.
- `faces.cpp`: the face bitmaps from `art/`, or drawn placeholders when `art/` is missing.

Night mode runs from "Natten börjar" to "Natten slutar", set under System → Nattläge (default 19:30–07:00), or until the alarm if that rings first. A 2 s press on the night screen shows the normal clock for 3 minutes, so a grown-up can set the alarm at bedtime.

### Wi-Fi and the clock

The clock works fully offline (set the time over serial with `T`). With Wi-Fi it sets its own time:

- **Setup:** on the clock itself, in first-time setup ("JA!" on the Wi-Fi question) or under System → Wi-Fi → "Välj nätverk": a list of the networks it can see (strongest first), then the password on an on-screen keyboard with å, ä and ö. No phone or app is needed. (There used to be a phone setup through a QR code and the clock's own access point; it was removed because scanning the codes was unreliable.) A network is saved once it has worked, on the device only (Preferences), and never printed.
- **Sync:** NTP with Europe/Stockholm time (summer time included), written to the RTC. It connects at boot, daily at 03:00 and while the Wi-Fi or update page is open, never during the wake-up show, and turns the radio off afterwards.
- **Weather:** while Kompis is the clock face, the clock also connects every 30 minutes (every two hours at night) and fetches the current temperature and weather code from [Open-Meteo](https://open-meteo.com) (no key, plain HTTP; only the chosen city's coordinates are sent). `weather.cpp` maps the code to a mood: sun, clouds, rain or snow, each with its own expression and a dithered sky with the design's weather sprites on it (clouds, sun, rain, flakes). The layouts are made in Figma and exported to `art/weather_sprites/` (`layouts.json` + `sprites/`); `python3 tools/skygen.py` turns them into `art/weather_skies_gen.h`, and `skies.cpp` draws them. A mood with several layouts shows one per day. Without Wi-Fi, or with data older than three hours, Kompis looks as usual. Serial `B` fetches now, and `B 1`..`B 4` (or the developer tools' *Väder* row) force a mood.

### Updates over Wi-Fi (OTA)

The clock updates itself from this repo's GitHub releases. The partition scheme has two app slots (`min_spiffs` in `sketch.yaml`, 2 × 1.9 MB; the firmware is ~1.5 MB), so a new version is written next to the running one.

- **The release:** `scripts/release.sh` builds the firmware, writes `manifest.json` (`version`, `url`, `size`, `sha256`) and publishes both files as release `v<FW_VERSION>` with `gh`. Bump `FW_VERSION` in `app.h` first, and commit and push.
- **On the clock:** it fetches `releases/latest/download/manifest.json` over HTTPS (with GitHub's root certificates built in, `github_roots.h`). If the version is newer, it downloads the firmware into the other slot, checks size and sha256, and restarts into it. You can do this from System → Avancerat → Uppdatering, or let it run at 03:00 with "automatiskt på natten" on. It never updates during the show or within an hour of the alarm.
- **Rollback:** a new version confirms itself after a minute of running. If it crashes or restarts before then, the bootloader goes back to the previous version.
- **Testing:** `scripts/release.sh --prerelease` publishes a release that the default "latest" check skips. Point a clock at it over serial with `U https://github.com/bejjan/wakiepakie/releases/download/v<version>/manifest.json`, then send `O install` or use the update page. `U` alone switches back.

The checksum proves the download is intact, not who made it. Signing releases would be the next step if that matters.

### Battery and sensors

The clock runs about 8–9 days on its 1200 mAh battery (measured: 6 mA on average, from 68 mA before it learned to sleep).

- `power.cpp`: light sleep on battery. On the clock and night screens, with nothing going on, the processor naps until just after the next minute turns; a touch or the WAKE button (GPIO36), a hand by the side sensor (GPIO34), or serial input wakes it at once. On USB it never sleeps. About 3.5 mA of the rest is the touch controller, which has to stay on to notice a tap.
- `battery.cpp`: the battery icon, and a drain log for measuring: serial `Q batt clear`, run it unplugged, then `Q batt`. `Q sleep` shows how much it slept; `Q sleep test start` runs a self-timed comparison (touch on and off) on battery.
- `shake.cpp`: shake to snooze. While the alarm is calling her, a task samples the LSM6DS3 accelerometer fifty times a second; four jolts past 0.8 g within 1.5 s count as a shake. Serial `Q shake` pretends one.
- `proximity.cpp`: the APDS9960 on the side of the clock (proximity and ambient light). Its interrupt reaches the ESP32 through the I/O expander, on GPIO34.
- `wave.cpp`: wave for light: a hand by the side sensor turns the front light on at once; it stays on while the hand is there, then 2 s and a quick fade. At night the sleeping face wakes up meanwhile.
- `autolight.cpp`: auto light, on USB only: the front light follows the room (a glow in the dark, the most in a dim room, off in daylight). Serial `Q autolight` shows the reading.
- `tools/proxview.py`: a live view of the side sensor in a browser (`python3 tools/proxview.py`, needs pyserial), with the sensitivity presets and a button that starts the theremin.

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

Fonts too big for the GFX format (the clock digits, the theremin's note letters) are "big fonts": `tools/bigfontconvert.c` (build instructions at its top) writes them to `fonts/Big*.h`, drawn with `bigfont.h`.

The titles and the settings menus' labels use **Born2bSporty** by JapanYoshi (BitFontMaker2, Creative Commons NonCommercial), converted at whole-number multiples of its pixel grid by `tools/pixelfontconvert.py` into `fonts/pixel/`.

### Characters and the Vifta arms

The character art (Johan and Moa, 18 expressions each) and the Vifta arms are generated from the PNGs and manifests in `art/sprites/` by `python3 tools/spritegen.py`. Each image is stored run-length coded (transparent, white or black pixels, about a quarter of the size of plain bitmaps), so faces cover what's under them; the icons and the battery are packed the same way by `python3 tools/packimages.py`. Every place in the UI draws a role (an expression at a size) for whoever was picked under *Vem väcker?*. [docs/sprites.md](docs/sprites.md) has the details, including how to add a character, an expression or an arm set.

### Host tests

```bash
mkdir -p build
c++ -std=c++17 -I. test/rtttl_test.cpp rtttl.cpp tunes.cpp -o build/rtttl_test && build/rtttl_test
c++ -std=c++17 -I. test/text_test.cpp text.cpp -o build/text_test && build/text_test
c++ -std=c++17 -I. test/sun_test.cpp sun.cpp -o build/sun_test && build/sun_test
c++ -std=c++17 -I. test/special_days_test.cpp special_days.cpp text.cpp -o build/special_days_test && build/special_days_test
```
