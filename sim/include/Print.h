// Host stand-in for Arduino's Print.
#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

class String;
class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper *>(s))

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

class Print
{
  public:
    virtual ~Print() {}
    virtual size_t write(uint8_t c) = 0;
    virtual size_t write(const uint8_t *buf, size_t size)
    {
        size_t n = 0;
        while (size--)
            n += write(*buf++);
        return n;
    }
    size_t write(const char *s) { return s ? write((const uint8_t *)s, strlen(s)) : 0; }
    size_t write(const char *buf, size_t size) { return write((const uint8_t *)buf, size); }
    virtual void flush() {}

    size_t printf(const char *format, ...) __attribute__((format(printf, 2, 3)))
    {
        char small[256];
        va_list ap;
        va_start(ap, format);
        int len = vsnprintf(small, sizeof(small), format, ap);
        va_end(ap);
        if (len < 0)
            return 0;
        if ((size_t)len < sizeof(small))
            return write((const uint8_t *)small, len);
        char *big = new char[len + 1];
        va_start(ap, format);
        vsnprintf(big, len + 1, format, ap);
        va_end(ap);
        size_t n = write((const uint8_t *)big, len);
        delete[] big;
        return n;
    }

    size_t print(const __FlashStringHelper *s) { return write((const char *)s); }
    size_t print(const String &s);
    size_t print(const char *s) { return write(s); }
    size_t print(char c) { return write((uint8_t)c); }
    size_t print(unsigned char n, int base = DEC) { return print((unsigned long)n, base); }
    size_t print(int n, int base = DEC) { return print((long)n, base); }
    size_t print(unsigned int n, int base = DEC) { return print((unsigned long)n, base); }
    size_t print(long n, int base = DEC)
    {
        if (base == DEC)
            return printf("%ld", n);
        return print((unsigned long)n, base);
    }
    size_t print(unsigned long n, int base = DEC)
    {
        if (base == HEX)
            return printf("%lX", n);
        if (base == OCT)
            return printf("%lo", n);
        if (base == BIN)
        {
            char buf[65];
            int i = 64;
            buf[i] = 0;
            do
                buf[--i] = '0' + (n & 1);
            while (n >>= 1);
            return write(buf + i);
        }
        return printf("%lu", n);
    }
    size_t print(long long n, int base = DEC) { return print((long)n, base); }
    size_t print(unsigned long long n, int base = DEC) { return print((unsigned long)n, base); }
    size_t print(double n, int digits = 2) { return printf("%.*f", digits, n); }

    size_t println() { return write("\r\n"); }
    template <typename T> size_t println(const T &v)
    {
        size_t n = print(v);
        return n + println();
    }
    template <typename T> size_t println(const T &v, int base)
    {
        size_t n = print(v, base);
        return n + println();
    }
};
