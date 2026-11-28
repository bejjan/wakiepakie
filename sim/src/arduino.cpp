// Arduino core on the host: time, Serial over stdin/stdout, FreeRTOS tasks as
// threads, ESP.restart() as a re-exec.

#include "Arduino.h"
#include "sim.h"

#include <chrono>
#include <deque>
#include <mach-o/dyld.h>
#include <random>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

namespace sim
{
std::string prefsPath = "prefs.json";
std::string outDir = ".";
bool mute = false;
char **restartArgv = nullptr; // set by main()
bool (*windowShot)(const char *path) = nullptr;
} // namespace sim

// ---- Time -------------------------------------------------------------------------

static const auto START = std::chrono::steady_clock::now();

unsigned long millis()
{
    using namespace std::chrono;
    return (unsigned long)duration_cast<milliseconds>(steady_clock::now() - START).count();
}

unsigned long micros()
{
    using namespace std::chrono;
    return (unsigned long)duration_cast<microseconds>(steady_clock::now() - START).count();
}

void delay(unsigned long ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void delayMicroseconds(unsigned int us)
{
    std::this_thread::sleep_for(std::chrono::microseconds(us));
}

void yield()
{
    std::this_thread::yield();
}

static std::mt19937 rng(std::random_device{}());

long random(long max)
{
    return max <= 0 ? 0 : (long)(rng() % (unsigned long)max);
}

long random(long min, long max)
{
    return max <= min ? min : min + random(max - min);
}

void randomSeed(unsigned long seed)
{
    rng.seed((uint32_t)seed);
}

long map(long x, long inMin, long inMax, long outMin, long outMax)
{
    return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t, uint8_t) {}
int digitalRead(uint8_t)
{
    return 0;
}
int analogRead(uint8_t)
{
    return 0;
}

// ---- FreeRTOS ------------------------------------------------------------------------

void vTaskDelay(TickType_t ticks)
{
    delay(ticks ? ticks : 1); // a zero delay still yields; don't spin a core
}

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *, uint32_t, void *arg, unsigned,
                                   TaskHandle_t *handle, int)
{
    std::thread(fn, arg).detach();
    if (handle)
        *handle = nullptr;
    return pdPASS;
}

BaseType_t xTaskCreate(TaskFunction_t fn, const char *name, uint32_t stack, void *arg, unsigned priority,
                       TaskHandle_t *handle)
{
    return xTaskCreatePinnedToCore(fn, name, stack, arg, priority, handle, 0);
}

TickType_t xTaskGetTickCount()
{
    return (TickType_t)millis();
}

// ---- Serial ----------------------------------------------------------------------------

HardwareSerial Serial;

static std::mutex inputMutex;
static std::deque<uint8_t> input;

static void simCommand(const std::string &line)
{
    int x = 0, y = 0;
    if (sscanf(line.c_str(), "~down %d %d", &x, &y) == 2)
        sim::touchDown(x, y);
    else if (line == "~up")
        sim::touchUp();
    else if (sscanf(line.c_str(), "~tap %d %d", &x, &y) == 2)
    {
        sim::touchDown(x, y);
        delay(80);
        sim::touchUp();
    }
    else if (line == "~shot")
    {
        static int n = 0;
        static uint8_t frame[sim::W * sim::H];
        uint32_t version = 0;
        sim::panelTake(frame, &version);
        mkdir(sim::outDir.c_str(), 0755);
        std::string path = sim::outDir + "/panel-" + std::to_string(++n) + ".png";
        if (sim::writePng(path.c_str(), frame))
            fprintf(stdout, "[sim] panel saved to %s\n", path.c_str());
        std::string win = sim::outDir + "/window-" + std::to_string(n) + ".png";
        if (sim::windowShot && sim::windowShot(win.c_str()))
            fprintf(stdout, "[sim] window saved to %s\n", win.c_str());
    }
    else if (line == "~quit")
    {
        fflush(stdout);
        _exit(0); // the sketch's threads are still running: skip the static destructors
    }
    else
        fprintf(stderr, "[sim] commands: ~down X Y | ~up | ~tap X Y | ~shot | ~quit\n");
}

void sim::serialStartReader()
{
    std::thread([] {
        std::string line;
        uint8_t buf[256];
        for (;;)
        {
            ssize_t n = ::read(0, buf, sizeof(buf));
            if (n <= 0)
                return; // stdin closed: the window still works
            for (ssize_t i = 0; i < n; i++)
            {
                line += (char)buf[i];
                if (buf[i] != '\n')
                    continue;
                if (line[0] == '~')
                {
                    while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
                        line.pop_back();
                    simCommand(line);
                }
                else
                {
                    std::lock_guard<std::mutex> lock(inputMutex);
                    input.insert(input.end(), line.begin(), line.end());
                }
                line.clear();
            }
        }
    }).detach();
}

int HardwareSerial::available()
{
    std::lock_guard<std::mutex> lock(inputMutex);
    return (int)input.size();
}

int HardwareSerial::read()
{
    std::lock_guard<std::mutex> lock(inputMutex);
    if (input.empty())
        return -1;
    int c = input.front();
    input.pop_front();
    return c;
}

int HardwareSerial::peek()
{
    std::lock_guard<std::mutex> lock(inputMutex);
    return input.empty() ? -1 : input.front();
}

void HardwareSerial::flush()
{
    fflush(stdout);
}

// The sketch writes "\r\n" (println); a terminal only wants the "\n".
size_t HardwareSerial::write(uint8_t c)
{
    if (c != '\r')
        fputc(c, stdout);
    if (c == '\n')
        fflush(stdout);
    return 1;
}

size_t HardwareSerial::write(const uint8_t *buf, size_t size)
{
    for (size_t i = 0; i < size; i++)
        write(buf[i]);
    return size;
}

// ---- ESP -----------------------------------------------------------------------------------

EspClass ESP;

long simRtcOffset(); // inkplate.cpp

void EspClass::restart()
{
    fflush(stdout);
    setenv("WAKIE_SIM_RTC_OFFSET", std::to_string(simRtcOffset()).c_str(), 1);
    char path[4096];
    uint32_t size = sizeof(path);
    if (sim::restartArgv && _NSGetExecutablePath(path, &size) == 0)
    {
        fprintf(stderr, "[sim] restarting\n");
        execv(path, sim::restartArgv);
    }
    fprintf(stderr, "[sim] restart failed; exiting\n");
    exit(0);
}

// ---- The sketch's main loop ------------------------------------------------------------------

void sim::runFirmware()
{
    setup();
    for (;;)
    {
        loop();
        // The ESP32 spins loop() flat out; a short sleep keeps a Mac core free
        // without changing what the sketch sees.
        delayMicroseconds(500);
    }
}
