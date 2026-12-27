# wakiepakie

**An alarm clock that wakes my 7-year-old with… me. Loudly.**

<p align="center"><img src="docs/screenshots/hero.png" alt="Three screens from the wake-up show: a cartoon face shouting GOD MORRRGON, holding up a hand for a high five, and cheering with both fists" width="900"></p>

wakiepakie is a home-made alarm clock for one very specific 7-year-old. Instead of a beep, she gets a pixel-art cartoon of me that whispers, shouts, pulls faces and demands high fives until she's out of bed.

It runs on a little square e-paper screen, and all of it is pixel art on one grid of 200 by 200 fat pixels. It speaks Swedish by default. English is one setting away.

## The clock

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/clock-digital.png" width="260" alt="The clock on a sunny day: big digits, a laughing face and the Stockholm skyline"> | <img src="docs/screenshots/clock-rain.png" width="260" alt="The clock on a rainy day, with a doubtful face"> | <img src="docs/screenshots/night.png" width="260" alt="The clock at night: a sleeping face, a moon and lit windows"> |
| The sky, and the mood, follow the real weather | A rainy afternoon in Stockholm | Night mode: dark, quiet and asleep |

## And the rest of the day

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/weather.png" width="260" alt="Weather screen: minus two degrees, snowing, with a hat, mittens, overall and boots to wear"> | <img src="docs/screenshots/apps.png" width="260" alt="Three wooden shelves with six things on them, among them a crystal ball, a window where it snows, a mug of pencils and a toy box full of games, each with a name tag"> | <img src="docs/screenshots/games-box.png" width="260" alt="Two shelves with five games: a quiz show button with a star, a cup, two memory cards, three playing cards and a pile of blocks"> |
| **Weather:** in plain words, and what to wear | **The shelf:** everything the clock can do | **Games:** a quiz, maths, Memory, solitaire and sliding blocks |

She can also draw, write her own alarm melodies and ask me questions by shaking the clock. **[Take the tour](docs/tour.md)** to see all the screens.

## The hardware

A [Soldered Inkplate 4TEMPERA](https://soldered.com/product/inkplate-4-tempera/): an ESP32 with a 4.7" square e-paper touchscreen of 600×600 pixels, a frontlight, a buzzer and a real-time clock.

## Build it

```bash
brew install arduino-cli
arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/SolderedElectronics/Dasduino-Board-Definitions-for-Arduino-IDE/master/package_Dasduino_Boards_index.json
arduino-cli core update-index
arduino-cli core install Inkplate_Boards:esp32
arduino-cli lib install InkplateLibrary

arduino-cli compile
arduino-cli upload -p /dev/cu.usbserial-XXXX   # your clock's port
```

No clock? `sim/run.sh` runs it in a window on a Mac.

**[Under the hood](docs/under-the-hood.md)** explains what each file does, Wi-Fi, updates, power, the simulator and the tests.
