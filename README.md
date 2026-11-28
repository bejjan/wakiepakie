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
