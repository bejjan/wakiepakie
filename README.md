# wakiepakie

An alarm clock for a 7-year-old, running on a [Soldered Inkplate 4TEMPERA](https://soldered.com/product/inkplate-4-tempera/) (ESP32, 4.7" e-paper, touchscreen, frontlight, buzzer, RTC).

Status: proof of concept.

## Toolchain

```bash
brew install arduino-cli
arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/SolderedElectronics/Dasduino-Board-Definitions-for-Arduino-IDE/master/package_Dasduino_Boards_index.json
arduino-cli core update-index
arduino-cli core install Inkplate_Boards:esp32
arduino-cli lib install InkplateLibrary
```

Board FQBN: `Inkplate_Boards:esp32:Inkplate4TEMPERA`

## Fonts and text

The fonts in `fonts/` cover Latin-1 (0x20–0xFF), so å ä ö work. Strings in the code are plain UTF-8; `printCentered()` converts them with `utf8ToLatin1()` (`text.cpp`). Translations live in `strings.h` (Swedish default, English).

To regenerate a font (needs `brew install freetype` and `brew install --cask font-freefont`):

```bash
FT=$(brew --prefix freetype)
cc -O2 -w ~/Documents/Arduino/libraries/InkplateLibrary/extras/fontconvert/fontconvert.c -I$FT/include/freetype2 -L$FT/lib -lfreetype -o /tmp/fontconvert
/tmp/fontconvert ~/Library/Fonts/FreeSans.otf 18 32 255 > fonts/FreeSans18pt8b.h
```

## Host tests

```bash
mkdir -p build
c++ -std=c++17 -I. test/rtttl_test.cpp rtttl.cpp tunes.cpp -o build/rtttl_test && build/rtttl_test
c++ -std=c++17 -I. test/text_test.cpp text.cpp -o build/text_test && build/text_test
```
