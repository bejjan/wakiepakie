// Host stand-in for the ESP32 Preferences (NVS), kept in a JSON file
// (sim/prefs.json by default; delete it to start like a new device).
#pragma once

#include "Arduino.h"

class Preferences
{
  public:
    bool begin(const char *name, bool readOnly = false, const char *partition = nullptr);
    void end();
    bool clear();
    bool remove(const char *key);
    bool isKey(const char *key);
    size_t freeEntries() { return 500; }

    size_t putChar(const char *key, int8_t v) { return putNum(key, v, 1); }
    size_t putUChar(const char *key, uint8_t v) { return putNum(key, v, 1); }
    size_t putShort(const char *key, int16_t v) { return putNum(key, v, 2); }
    size_t putUShort(const char *key, uint16_t v) { return putNum(key, v, 2); }
    size_t putInt(const char *key, int32_t v) { return putNum(key, v, 4); }
    size_t putUInt(const char *key, uint32_t v) { return putNum(key, v, 4); }
    size_t putLong(const char *key, int32_t v) { return putNum(key, v, 4); }
    size_t putULong(const char *key, uint32_t v) { return putNum(key, v, 4); }
    size_t putLong64(const char *key, int64_t v) { return putNum(key, (double)v, 8); }
    size_t putULong64(const char *key, uint64_t v) { return putNum(key, (double)v, 8); }
    size_t putFloat(const char *key, float v) { return putNum(key, v, 4); }
    size_t putDouble(const char *key, double v) { return putNum(key, v, 8); }
    size_t putBool(const char *key, bool v) { return putNum(key, v ? 1 : 0, 1); }
    size_t putString(const char *key, const char *v);
    size_t putString(const char *key, const String &v) { return putString(key, v.c_str()); }
    size_t putBytes(const char *key, const void *v, size_t len);

    int8_t getChar(const char *key, int8_t d = 0) { return (int8_t)getNum(key, d); }
    uint8_t getUChar(const char *key, uint8_t d = 0) { return (uint8_t)getNum(key, d); }
    int16_t getShort(const char *key, int16_t d = 0) { return (int16_t)getNum(key, d); }
    uint16_t getUShort(const char *key, uint16_t d = 0) { return (uint16_t)getNum(key, d); }
    int32_t getInt(const char *key, int32_t d = 0) { return (int32_t)getNum(key, d); }
    uint32_t getUInt(const char *key, uint32_t d = 0) { return (uint32_t)getNum(key, d); }
    int32_t getLong(const char *key, int32_t d = 0) { return (int32_t)getNum(key, d); }
    uint32_t getULong(const char *key, uint32_t d = 0) { return (uint32_t)getNum(key, d); }
    int64_t getLong64(const char *key, int64_t d = 0) { return (int64_t)getNum(key, (double)d); }
    uint64_t getULong64(const char *key, uint64_t d = 0) { return (uint64_t)getNum(key, (double)d); }
    float getFloat(const char *key, float d = NAN) { return (float)getNum(key, d); }
    double getDouble(const char *key, double d = NAN) { return getNum(key, d); }
    bool getBool(const char *key, bool d = false) { return getNum(key, d ? 1 : 0) != 0; }
    size_t getString(const char *key, char *out, size_t maxLen);
    String getString(const char *key, String d = String());
    size_t getBytesLength(const char *key);
    size_t getBytes(const char *key, void *out, size_t maxLen);

  private:
    size_t putNum(const char *key, double v, size_t size);
    double getNum(const char *key, double d);
    std::string ns_;
    bool open_ = false, readOnly_ = false;
};
