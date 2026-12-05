// framedump.cpp for the simulator: the buzzer's pitch chip, and 'Z' saves the
// frame buffer as a PNG (sim/out/frame-N.png) instead of sending it over serial.

#include "app.h"
#include "sim.h"

#include <string>
#include <sys/stat.h>
#include <vector>

void buzzerSetWiper(uint8_t value)
{
    display.buzzer.digipot.setWiperValue(value & 0x7F);
}

int buzzerReadWiper()
{
    return display.buzzer.digipot.getWiperValue();
}

// ---- A minimal PNG writer (8-bit grey, uncompressed deflate) -----------------------------

static uint32_t crc32(const uint8_t *p, size_t n, uint32_t crc = 0)
{
    static uint32_t table[256];
    if (!table[1])
        for (uint32_t i = 0; i < 256; i++)
        {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    crc = ~crc;
    while (n--)
        crc = table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

static void put32(std::vector<uint8_t> &v, uint32_t x)
{
    v.push_back(x >> 24), v.push_back(x >> 16), v.push_back(x >> 8), v.push_back(x);
}

static void chunk(std::vector<uint8_t> &png, const char *type, const std::vector<uint8_t> &data)
{
    put32(png, (uint32_t)data.size());
    size_t start = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), data.begin(), data.end());
    put32(png, crc32(png.data() + start, png.size() - start));
}

bool sim::writePng(const char *path, const uint8_t *frame)
{
    const int w = sim::W, h = sim::H;
    std::vector<uint8_t> raw;
    raw.reserve((w + 1) * h);
    for (int y = 0; y < h; y++)
    {
        raw.push_back(0); // filter: none
        for (int x = 0; x < w; x++)
            raw.push_back((uint8_t)(frame[y * w + x] * 255 / 7));
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    for (size_t off = 0; off < raw.size(); off += 65535)
    {
        size_t n = std::min<size_t>(65535, raw.size() - off);
        z.push_back(off + n == raw.size() ? 1 : 0);
        z.push_back(n & 0xFF), z.push_back(n >> 8), z.push_back(~n & 0xFF), z.push_back((~n >> 8) & 0xFF);
        z.insert(z.end(), raw.begin() + off, raw.begin() + off + n);
    }
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw)
        a = (a + c) % 65521, b = (b + a) % 65521;
    put32(z, b << 16 | a);

    std::vector<uint8_t> png = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<uint8_t> ihdr;
    put32(ihdr, w), put32(ihdr, h);
    ihdr.insert(ihdr.end(), {8, 0, 0, 0, 0}); // 8-bit greyscale
    chunk(png, "IHDR", ihdr);
    chunk(png, "IDAT", z);
    chunk(png, "IEND", {});
    FILE *f = fopen(path, "wb");
    if (!f)
        return false;
    fwrite(png.data(), 1, png.size(), f);
    fclose(f);
    return true;
}

void dumpFrame()
{
    static int n = 0;
    mkdir(sim::outDir.c_str(), 0755);
    std::string path = sim::outDir + "/frame-" + std::to_string(++n) + ".png";
    if (sim::writePng(path.c_str(), display.frameBuffer()))
        Serial.printf("FRAME saved to %s\n", path.c_str());
    else
        Serial.printf("FRAME could not be saved to %s\n", path.c_str());
}
