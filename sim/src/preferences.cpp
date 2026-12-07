// Preferences in a JSON file: {"namespace": {"key": 7, "name": "text", "blob": {"bytes": "0a1b"}}}.
// Read once, written back (atomically) after every change.

#include "Preferences.h"
#include "sim.h"

#include <map>
#include <mutex>
#include <vector>

namespace
{

struct Value
{
    enum Kind
    {
        NUM,
        STR,
        BYTES,
    } kind = NUM;
    double num = 0;
    std::string str; // STR: the text; BYTES: the raw bytes
};

typedef std::map<std::string, Value> Space;
std::map<std::string, Space> store;
std::recursive_mutex storeMutex;
bool loaded = false;

// ---- A small JSON reader for the shape above ------------------------------------------

struct Reader
{
    const char *p;
    bool ok = true;

    void ws()
    {
        while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')
            p++;
    }
    bool eat(char c)
    {
        ws();
        if (*p != c)
            return false;
        p++;
        return true;
    }
    std::string string()
    {
        std::string s;
        if (!eat('"'))
        {
            ok = false;
            return s;
        }
        while (*p && *p != '"')
        {
            if (*p == '\\' && p[1])
            {
                p++;
                char e = *p++;
                if (e == 'n')
                    s += '\n';
                else if (e == 't')
                    s += '\t';
                else if (e == 'r')
                    s += '\r';
                else if (e == 'u' && p[0] && p[1] && p[2] && p[3])
                {
                    unsigned cp = (unsigned)strtoul(std::string(p, 4).c_str(), nullptr, 16);
                    p += 4;
                    if (cp < 0x80)
                        s += (char)cp;
                    else if (cp < 0x800)
                        s += (char)(0xC0 | cp >> 6), s += (char)(0x80 | (cp & 0x3F));
                    else
                        s += (char)(0xE0 | cp >> 12), s += (char)(0x80 | ((cp >> 6) & 0x3F)),
                            s += (char)(0x80 | (cp & 0x3F));
                }
                else
                    s += e;
            }
            else
                s += *p++;
        }
        if (*p != '"')
            ok = false;
        else
            p++;
        return s;
    }
    Value value()
    {
        Value v;
        ws();
        if (*p == '"')
        {
            v.kind = Value::STR;
            v.str = string();
        }
        else if (*p == '{')
        {
            p++;
            std::string k = string();
            if (!eat(':'))
                ok = false;
            std::string hex = string();
            if (!eat('}') || k != "bytes")
                ok = false;
            v.kind = Value::BYTES;
            for (size_t i = 0; i + 1 < hex.size(); i += 2)
                v.str += (char)strtoul(hex.substr(i, 2).c_str(), nullptr, 16);
        }
        else if (strncmp(p, "true", 4) == 0)
            v.num = 1, p += 4;
        else if (strncmp(p, "false", 5) == 0)
            v.num = 0, p += 5;
        else
        {
            char *end;
            v.num = strtod(p, &end);
            if (end == p)
                ok = false;
            p = end;
        }
        return v;
    }
    template <typename F> void object(F each)
    {
        if (!eat('{'))
        {
            ok = false;
            return;
        }
        if (eat('}'))
            return;
        do
        {
            std::string k = string();
            if (!ok || !eat(':'))
            {
                ok = false;
                return;
            }
            each(k);
        } while (ok && eat(','));
        if (!eat('}'))
            ok = false;
    }
};

void load()
{
    if (loaded)
        return;
    loaded = true;
    FILE *f = fopen(sim::prefsPath.c_str(), "rb");
    if (!f)
        return;
    std::string text;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        text.append(buf, n);
    fclose(f);
    Reader r{text.c_str()};
    std::map<std::string, Space> parsed;
    r.object([&](const std::string &ns) { r.object([&](const std::string &key) { parsed[ns][key] = r.value(); }); });
    if (r.ok)
        store = parsed;
    else
        fprintf(stderr, "[sim] %s is not valid; starting with empty preferences\n", sim::prefsPath.c_str());
}

void quote(std::string &out, const std::string &s)
{
    out += '"';
    for (unsigned char c : s)
    {
        if (c == '"' || c == '\\')
            out += '\\', out += (char)c;
        else if (c == '\n')
            out += "\\n";
        else if (c < 0x20)
        {
            char e[8];
            snprintf(e, sizeof(e), "\\u%04x", c);
            out += e;
        }
        else
            out += (char)c;
    }
    out += '"';
}

void save()
{
    std::string out = "{\n";
    bool firstNs = true;
    for (auto &ns : store)
    {
        out += firstNs ? "  " : ",\n  ";
        firstNs = false;
        quote(out, ns.first);
        out += ": {";
        bool first = true;
        for (auto &kv : ns.second)
        {
            out += first ? "\n    " : ",\n    ";
            first = false;
            quote(out, kv.first);
            out += ": ";
            const Value &v = kv.second;
            if (v.kind == Value::STR)
                quote(out, v.str);
            else if (v.kind == Value::BYTES)
            {
                out += "{\"bytes\": \"";
                char h[3];
                for (unsigned char c : v.str)
                    snprintf(h, sizeof(h), "%02x", c), out += h;
                out += "\"}";
            }
            else
            {
                char num[32];
                snprintf(num, sizeof(num), "%.17g", v.num);
                out += num;
            }
        }
        out += first ? "}" : "\n  }";
    }
    out += "\n}\n";
    std::string tmp = sim::prefsPath + ".tmp";
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f)
        return;
    fwrite(out.data(), 1, out.size(), f);
    fclose(f);
    rename(tmp.c_str(), sim::prefsPath.c_str());
}

} // namespace

bool Preferences::begin(const char *name, bool readOnly, const char *)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    load();
    ns_ = name;
    open_ = true;
    readOnly_ = readOnly;
    return true;
}

void Preferences::end()
{
    open_ = false;
}

bool Preferences::clear()
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    if (!open_ || readOnly_)
        return false;
    store.erase(ns_);
    save();
    return true;
}

bool Preferences::remove(const char *key)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    if (!open_ || readOnly_)
        return false;
    auto it = store.find(ns_);
    if (it == store.end() || !it->second.erase(key))
        return false;
    save();
    return true;
}

bool Preferences::isKey(const char *key)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    auto it = store.find(ns_);
    return open_ && it != store.end() && it->second.count(key);
}

size_t Preferences::putNum(const char *key, double v, size_t size)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    if (!open_ || readOnly_)
        return 0;
    Value &slot = store[ns_][key];
    slot.kind = Value::NUM;
    slot.num = v;
    slot.str.clear();
    save();
    return size;
}

double Preferences::getNum(const char *key, double d)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    if (!open_)
        return d;
    auto ns = store.find(ns_);
    if (ns == store.end())
        return d;
    auto it = ns->second.find(key);
    return it != ns->second.end() && it->second.kind == Value::NUM ? it->second.num : d;
}

size_t Preferences::putString(const char *key, const char *v)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    if (!open_ || readOnly_)
        return 0;
    Value &slot = store[ns_][key];
    slot.kind = Value::STR;
    slot.str = v ? v : "";
    save();
    return slot.str.size();
}

String Preferences::getString(const char *key, String d)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    auto ns = store.find(ns_);
    if (!open_ || ns == store.end())
        return d;
    auto it = ns->second.find(key);
    return it != ns->second.end() && it->second.kind == Value::STR ? String(it->second.str) : d;
}

size_t Preferences::getString(const char *key, char *out, size_t maxLen)
{
    String s = getString(key, String());
    if (!out || maxLen == 0 || !isKey(key))
        return 0;
    snprintf(out, maxLen, "%s", s.c_str());
    return s.length() + 1;
}

size_t Preferences::putBytes(const char *key, const void *v, size_t len)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    if (!open_ || readOnly_)
        return 0;
    Value &slot = store[ns_][key];
    slot.kind = Value::BYTES;
    slot.str.assign((const char *)v, len);
    save();
    return len;
}

size_t Preferences::getBytesLength(const char *key)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    auto ns = store.find(ns_);
    if (!open_ || ns == store.end())
        return 0;
    auto it = ns->second.find(key);
    return it != ns->second.end() && it->second.kind == Value::BYTES ? it->second.str.size() : 0;
}

size_t Preferences::getBytes(const char *key, void *out, size_t maxLen)
{
    std::lock_guard<std::recursive_mutex> lock(storeMutex);
    auto ns = store.find(ns_);
    if (!open_ || ns == store.end())
        return 0;
    auto it = ns->second.find(key);
    if (it == ns->second.end() || it->second.kind != Value::BYTES || it->second.str.size() > maxLen)
        return 0;
    memcpy(out, it->second.str.data(), it->second.str.size());
    return it->second.str.size();
}
