#include "airlog.h"

#include "app.h"
#include "indoor.h"
#include "power.h"

#include <Preferences.h>

static const int EVERY_MINUTES = 15;
// Readings per row, 22 s in all: the first with a cold sensor. The gas value climbs all the way,
// but with a row's pause between the series the tenth comes out within 1 %, the third within 6 %.
static const int SERIES = 10;

struct Row
{
    uint8_t year, month, day, hour, minute; // the clock's own time; year from 2000
    uint8_t flags;
    int16_t temperature; // 0.01 C
    uint16_t humidity;   // 0.01 %
    uint16_t pressure;   // 0.1 hPa
    int16_t milliamps;   // the battery's: + charging, - in use
    uint16_t check;
    uint32_t gasFirst, gas; // ohm: the first and the last of the series
};
static_assert(sizeof(Row) == 24, "the rows are stored as they are");
enum
{
    ROW_ON_BATTERY = 1,
    ROW_RESTARTED = 2, // the first since the clock started
    ROW_UNSTABLE = 4,  // the heater wasn't hot enough for the last reading
};

// ---- The storage: bytes are written once, into erased (0xFF) flash --------------------------

#ifdef WAKIE_SIM
static uint8_t flash[8192];
static uint32_t flashSize()
{
    static bool ready = false;
    if (!ready)
        memset(flash, 0xFF, sizeof(flash)), ready = true;
    return sizeof(flash);
}
static bool flashRead(uint32_t at, void *to, uint32_t n)
{
    memcpy(to, flash + at, n);
    return true;
}
static bool flashWrite(uint32_t at, const void *from, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++)
        flash[at + i] &= ((const uint8_t *)from)[i];
    return true;
}
static bool flashErase()
{
    memset(flash, 0xFF, sizeof(flash));
    return true;
}
#else
#include <esp_partition.h>
static const esp_partition_t *partition()
{
    static const esp_partition_t *p =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
    return p;
}
static uint32_t flashSize()
{
    return partition() ? partition()->size : 0;
}
static bool flashRead(uint32_t at, void *to, uint32_t n)
{
    return esp_partition_read(partition(), at, to, n) == ESP_OK;
}
static bool flashWrite(uint32_t at, const void *from, uint32_t n)
{
    return esp_partition_write(partition(), at, from, n) == ESP_OK;
}
static bool flashErase()
{
    return esp_partition_erase_range(partition(), 0, partition()->size) == ESP_OK;
}
#endif

// The first 24 bytes say what this is, then come the rows.
static const char HEADER[sizeof(Row)] = "wakiepakie air log 1";
static const uint8_t BLANK = 0xFF;

static bool on = false, ours = false, restarted = true;
static int rows = 0, room = 0;
static long lastSlot = -1; // the quarter of an hour of the latest row

static uint16_t checkOf(const Row &r)
{
    const uint8_t *b = (const uint8_t *)&r;
    uint16_t sum = 0x5A5A;
    for (size_t i = 0; i < sizeof(r); i++)
        if (i < offsetof(Row, check) || i >= offsetof(Row, check) + sizeof(r.check))
            sum = (uint16_t)((sum << 3 | sum >> 13) ^ b[i]);
    return sum;
}

static bool rowAt(int i, Row *r)
{
    return flashRead(sizeof(Row) * (i + 1), r, sizeof(Row));
}

static bool isBlank(const Row &r)
{
    const uint8_t *b = (const uint8_t *)&r;
    for (size_t i = 0; i < sizeof(r); i++)
        if (b[i] != BLANK)
            return false;
    return true;
}

static long slotOf(int year, int month, int day, int hour, int minute)
{
    return ((((year * 12L + month) * 31 + day) * 24 + hour) * 60 + minute) / EVERY_MINUTES;
}

static bool makeNew()
{
    rows = 0;
    lastSlot = -1;
    ours = room && flashErase() && flashWrite(0, HEADER, sizeof(HEADER));
    return ours;
}

static void begin() // once: is it on, and where does the next row go?
{
    static bool begun = false;
    if (begun)
        return;
    begun = true;
    Preferences p;
    p.begin("wakieair", false);
    on = p.getBool("on", false);
    p.end();
    uint32_t size = flashSize();
    char head[sizeof(HEADER)];
    if (size < 4096 || !flashRead(0, head, sizeof(head)))
        return;
    room = size / sizeof(Row) - 1;
    ours = !memcmp(head, HEADER, sizeof(head));
    if (on && !ours) // cut off while it was being emptied
        makeNew();
    Row r;
    for (int i = 0; ours && i < room; i++) // (all of it: a row that couldn't be saved leaves a gap)
        if (rowAt(i, &r) && !isBlank(r))
        {
            rows = i + 1;
            if (r.check == checkOf(r))
                lastSlot = slotOf(r.year, r.month, r.day, r.hour, r.minute);
        }
}

static void turn(bool to)
{
    on = to;
    Preferences p;
    p.begin("wakieair", false);
    p.putBool("on", on);
    p.end();
}

// ---- A row ------------------------------------------------------------------------------------

static bool active = false; // the sensor is being read, for a row or for a test
static int done = 0;        // how many of the series
static int testLeft = 0;
static GasReading first;

bool airLogReading()
{
    return active;
}

static long slotNow()
{
    display.rtc.getRtcData();
    return slotOf(display.rtc.getYear() % 100, display.rtc.getMonth(), display.rtc.getDay(), display.rtc.getHour(),
                  display.rtc.getMinute());
}

// (Nor the one before the latest: the time server may set the clock back a few seconds.)
static bool slotIsNew()
{
    long slot = slotNow();
    return slot != lastSlot && slot != lastSlot - 1;
}

static void saveRow(const GasReading &last)
{
    lastSlot = slotNow();
    Row r = {};
    r.year = display.rtc.getYear() % 100;
    r.month = display.rtc.getMonth();
    r.day = display.rtc.getDay();
    r.hour = display.rtc.getHour();
    r.minute = display.rtc.getMinute();
    r.flags = (powerOnBattery() ? ROW_ON_BATTERY : 0) | (restarted ? ROW_RESTARTED : 0) |
              (last.stable ? 0 : ROW_UNSTABLE);
    r.temperature = lroundf(first.air.temperature * 100); // before the heater warmed it
    r.humidity = lroundf(first.air.humidity * 100);
    r.pressure = lroundf(first.air.pressure * 10);
    r.milliamps = batteryLastMa();
    r.gasFirst = lroundf(first.ohm);
    r.gas = lroundf(last.ohm);
    r.check = checkOf(r);
    if (!flashWrite(sizeof(Row) * (rows + 1), &r, sizeof(r)))
        Serial.println("Air log: the row couldn't be saved");
    rows++;
    restarted = false;
}

static void stopReading()
{
    gasEnd();
    active = false;
    done = 0;
}

void airLogTick()
{
    static unsigned long lookAt = 0;
    begin();
    if (!active)
    {
        if ((long)(millis() - lookAt) < 0)
            return;
        lookAt = millis() + 5000;
        if (!testLeft && (!on || !ours || rows >= room || !slotIsNew()))
            return;
        active = gasBegin();
        done = 0;
        if (!active)
        {
            Serial.println("Air log: no answer from the sensor");
            lookAt = millis() + 60000;
        }
        return;
    }
    GasReading g;
    GasState state = gasPoll(&g);
    if (state == GAS_WAIT)
        return;
    if (state == GAS_FAILED) // the weather screen read the sensor meanwhile: start over
    {
        stopReading();
        return;
    }
    if (!done++)
        first = g;
    if (testLeft)
    {
        Serial.printf("%3d: gas %.0f%s, %.2f C, %.1f %%\n", done, g.ohm, g.stable ? "" : " (heater not hot enough)",
                      g.air.temperature, g.air.humidity);
        if (!--testLeft)
            stopReading();
        return;
    }
    if (done < SERIES)
        return;
    stopReading();
    saveRow(g);
}

// ---- Serial -----------------------------------------------------------------------------------

static void printStatus()
{
    if (!room)
        Serial.println("Air log: this clock has nowhere to keep it");
    else
        Serial.printf("Air log: %s, %d rows of at most %d, one every %d minutes\n",
                      !on ? "off" : !ours ? "can't write" : rows < room ? "recording" : "full", rows, room, EVERY_MINUTES);
}

static void printRows()
{
    int bad = 0;
    Serial.println("time,gas_ohm,gas_first_ohm,temperature_c,humidity_pct,pressure_hpa,battery_ma,on_battery,restarted,unstable");
    for (int i = 0; i < rows; i++)
    {
        Row r;
        bool read = rowAt(i, &r);
        if (read && isBlank(r))
            continue; // it was never written
        if (!read || r.check != checkOf(r))
        {
            bad++;
            continue;
        }
        Serial.printf("20%02d-%02d-%02d %02d:%02d,%lu,%lu,%.2f,%.2f,%.1f,%d,%d,%d,%d\n", r.year, r.month, r.day, r.hour,
                      r.minute, (unsigned long)r.gas, (unsigned long)r.gasFirst, r.temperature / 100.0,
                      r.humidity / 100.0, r.pressure / 10.0, r.milliamps, !!(r.flags & ROW_ON_BATTERY),
                      !!(r.flags & ROW_RESTARTED), !!(r.flags & ROW_UNSTABLE));
    }
    if (bad)
        Serial.printf("(%d rows were damaged and are left out)\n", bad);
}

void airLogCommand(const char *words)
{
    begin();
    if (!strncasecmp(words, "test", 4))
    {
        stopReading();
        testLeft = constrain(atoi(words + 4), 0, 1000);
        Serial.printf("Air test: %d readings\n", testLeft);
        return;
    }
    if (strstr(words, "clear"))
        makeNew();
    else if (strstr(words, "start"))
        turn(ours || makeNew());
    else if (strstr(words, "stop"))
    {
        stopReading();
        testLeft = 0;
        turn(false);
    }
    else
        printRows();
    printStatus();
}
