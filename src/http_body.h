// Reads an HTTP answer's body into text, and gives up. HTTPClient's own getString() waits for
// ever when a connection goes silent halfway without closing: the clock would stand still, and
// no alarm would ring. Call http.useHTTP10(true) before begin(), or the body may come in chunks.
#pragma once

#include <HTTPClient.h>

inline bool httpBody(HTTPClient &http, String &out, size_t maxSize = 16384)
{
    static const unsigned long SILENT_MS = 8000, ALL_MS = 20000;
    WiFiClient *stream = http.getStreamPtr();
    int size = http.getSize(); // -1: until the server closes
    unsigned long began = millis(), lastData = began;
    out = "";
    while (stream && (size < 0 || out.length() < (size_t)size))
    {
        char buf[257];
        int n = min(stream->available(), (int)sizeof(buf) - 1);
        if (n <= 0)
        {
            if (!http.connected())
                return size < 0 && out.length() > 0;
            if (millis() - lastData > SILENT_MS || millis() - began > ALL_MS)
                return false;
            delay(5);
            continue;
        }
        n = stream->readBytes(buf, n);
        buf[n] = 0;
        out += buf;
        if (out.length() > maxSize || millis() - began > ALL_MS)
            return false;
        lastData = millis();
    }
    return out.length() > 0;
}
