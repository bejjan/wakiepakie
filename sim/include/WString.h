// Host stand-in for Arduino's String, on std::string.
#pragma once

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>
#include <utility>

#include "Print.h"

class String
{
  public:
    String() {}
    String(const char *s) : s_(s ? s : "") {}
    String(const char *s, size_t n) : s_(s, n) {}
    String(const std::string &s) : s_(s) {}
    String(const String &o) = default;
    String(String &&o) = default;
    explicit String(char c) : s_(1, c) {}
    explicit String(int v, unsigned char base = 10) : s_(num(v, base)) {}
    explicit String(unsigned int v, unsigned char base = 10) : s_(num(v, base)) {}
    explicit String(long v, unsigned char base = 10) : s_(num(v, base)) {}
    explicit String(unsigned long v, unsigned char base = 10) : s_(num(v, base)) {}
    explicit String(float v, unsigned int digits = 2) : s_(fixed(v, digits)) {}
    explicit String(double v, unsigned int digits = 2) : s_(fixed(v, digits)) {}

    String &operator=(const String &o) = default;
    String &operator=(String &&o) = default;
    String &operator=(const char *s)
    {
        s_ = s ? s : "";
        return *this;
    }

    const char *c_str() const { return s_.c_str(); }
    unsigned int length() const { return (unsigned int)s_.size(); }
    bool isEmpty() const { return s_.empty(); }
    void reserve(unsigned int n) { s_.reserve(n); }
    char charAt(unsigned int i) const { return i < s_.size() ? s_[i] : 0; }
    char operator[](unsigned int i) const { return charAt(i); }
    char &operator[](unsigned int i) { return s_[i]; }

    String &operator+=(const String &o)
    {
        s_ += o.s_;
        return *this;
    }
    String &operator+=(const char *s)
    {
        s_ += s ? s : "";
        return *this;
    }
    String &operator+=(char c)
    {
        s_ += c;
        return *this;
    }
    String &operator+=(int v) { return *this += String(v); }
    String &operator+=(unsigned int v) { return *this += String(v); }
    String &operator+=(long v) { return *this += String(v); }
    String &operator+=(unsigned long v) { return *this += String(v); }
    bool concat(const String &o)
    {
        s_ += o.s_;
        return true;
    }

    bool equals(const String &o) const { return s_ == o.s_; }
    bool equalsIgnoreCase(const String &o) const { return strcasecmp(c_str(), o.c_str()) == 0; }
    bool operator==(const String &o) const { return s_ == o.s_; }
    bool operator==(const char *s) const { return s_ == (s ? s : ""); }
    bool operator!=(const String &o) const { return s_ != o.s_; }
    bool operator!=(const char *s) const { return !(*this == s); }
    bool operator<(const String &o) const { return s_ < o.s_; }
    bool startsWith(const String &p) const { return s_.compare(0, p.s_.size(), p.s_) == 0; }
    bool endsWith(const String &p) const
    {
        return s_.size() >= p.s_.size() && s_.compare(s_.size() - p.s_.size(), p.s_.size(), p.s_) == 0;
    }

    int indexOf(char c, unsigned int from = 0) const { return pos(s_.find(c, from)); }
    int indexOf(const String &t, unsigned int from = 0) const { return pos(s_.find(t.s_, from)); }
    int lastIndexOf(char c) const { return pos(s_.rfind(c)); }
    String substring(unsigned int from) const { return from < s_.size() ? String(s_.substr(from)) : String(); }
    String substring(unsigned int from, unsigned int to) const
    {
        if (from > to)
            std::swap(from, to);
        return from < s_.size() ? String(s_.substr(from, to - from)) : String();
    }
    void trim()
    {
        size_t a = s_.find_first_not_of(" \t\r\n");
        size_t b = s_.find_last_not_of(" \t\r\n");
        s_ = a == std::string::npos ? "" : s_.substr(a, b - a + 1);
    }
    void toLowerCase()
    {
        for (auto &c : s_)
            c = (char)tolower((unsigned char)c);
    }
    void toUpperCase()
    {
        for (auto &c : s_)
            c = (char)toupper((unsigned char)c);
    }
    void replace(const String &from, const String &to)
    {
        if (from.s_.empty())
            return;
        size_t p = 0;
        while ((p = s_.find(from.s_, p)) != std::string::npos)
        {
            s_.replace(p, from.s_.size(), to.s_);
            p += to.s_.size();
        }
    }
    void remove(unsigned int index) { s_.erase(std::min<size_t>(index, s_.size())); }
    void remove(unsigned int index, unsigned int count) { s_.erase(std::min<size_t>(index, s_.size()), count); }
    long toInt() const { return atol(c_str()); }
    float toFloat() const { return (float)atof(c_str()); }
    double toDouble() const { return atof(c_str()); }

    friend String operator+(const String &a, const String &b) { return String(a.s_ + b.s_); }
    friend String operator+(const String &a, const char *b) { return String(a.s_ + (b ? b : "")); }
    friend String operator+(const char *a, const String &b) { return String((a ? a : "") + b.s_); }
    friend String operator+(const String &a, char c) { return String(a.s_ + c); }

  private:
    std::string s_;
    static int pos(size_t p) { return p == std::string::npos ? -1 : (int)p; }
    template <typename T> static std::string num(T v, unsigned char base)
    {
        if (base == 10)
            return std::to_string(v);
        char buf[72];
        int i = 71;
        buf[i] = 0;
        unsigned long long u = (unsigned long long)v;
        do
        {
            int d = (int)(u % base);
            buf[--i] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
            u /= base;
        } while (u);
        return buf + i;
    }
    static std::string fixed(double v, unsigned int digits)
    {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.*f", (int)digits, v);
        return buf;
    }
};

inline size_t Print::print(const String &s)
{
    return write(s.c_str());
}
