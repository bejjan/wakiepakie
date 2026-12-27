// Following the firmware's sources: a watcher that rebuilds (make) when they
// change, and a relaunch into the new build that keeps the settings
// (prefs.json), the clock and the current screen. A failed build leaves the
// running one alone; the window shows a banner and the terminal the errors.

#include "app.h"
#include "sim.h"

#include <chrono>
#include <cstdio>
#include <dirent.h>
#include <mach-o/dyld.h>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace sim
{
std::string srcDir, simDir;
int startScreen = -1;
std::atomic<bool> autoRebuild{false};
std::atomic<int> buildStatus{BUILD_OK};
static std::atomic<bool> rebuildRequested{false};
} // namespace sim

long simRtcOffset(); // inkplate.cpp

// ---- Relaunching -----------------------------------------------------------------------

static std::string exePath()
{
    char path[4096];
    uint32_t size = sizeof(path);
    return _NSGetExecutablePath(path, &size) == 0 ? path : "";
}

// Starts the binary over with the same options, minus the ones that only
// describe this run, plus the screen to open (-1: the normal boot screen).
[[noreturn]] void sim::relaunch(int screenId)
{
    extern char **restartArgv;
    std::vector<std::string> args;
    for (char **a = restartArgv; a && *a; a++)
    {
        std::string s = *a;
        if (s == "--screen" && a[1])
        {
            a++;
            continue;
        }
        if (s == "--build-failed" || s == "--watch" || s == "--no-watch")
            continue;
        args.push_back(s);
    }
    args.push_back(autoRebuild ? "--watch" : "--no-watch");
    args.push_back(realPanel ? "--real" : "--instant");
    if (!useMotion)
        args.push_back("--still");
    motionStop();
    if (screenId >= 0)
        args.push_back("--screen"), args.push_back(std::to_string(screenId));
    std::vector<char *> argv;
    for (auto &s : args)
        argv.push_back(const_cast<char *>(s.c_str()));
    argv.push_back(nullptr);

    fflush(stdout);
    setenv("WAKIE_SIM_RTC_OFFSET", std::to_string(simRtcOffset()).c_str(), 1);
    std::string path = exePath();
    execv(path.c_str(), argv.data());
    fprintf(stderr, "[sim] relaunch failed; exiting\n");
    _exit(1);
}

// Called on the sketch's thread right after setup(): back to the screen the
// last build was on.
void sim::afterSetup()
{
    if (startScreen >= 0 && startScreen < SCR_SHOW && startScreen != screen)
        goTo((ScreenId)startScreen, true);
}

static int currentScreen()
{
    return showActive() ? -1 : (int)screen;
}

// ---- What's running ---------------------------------------------------------------------

static std::string run(const std::string &cmd)
{
    std::string out;
    FILE *p = popen(cmd.c_str(), "r");
    if (!p)
        return out;
    char buf[256];
    while (fgets(buf, sizeof(buf), p))
        out += buf;
    pclose(p);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r'))
        out.pop_back();
    return out;
}

static std::string quoted(const std::string &s)
{
    std::string q = "'";
    for (char c : s)
        q += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return q + "'";
}

std::string sim::runningInfo()
{
    std::string info;
    if (!srcDir.empty())
    {
        std::string git = "git -C " + quoted(srcDir);
        std::string branch = run(git + " rev-parse --abbrev-ref HEAD 2>/dev/null");
        if (branch == "HEAD")
            branch = run(git + " rev-parse --short HEAD 2>/dev/null");
        if (!branch.empty())
        {
            info += branch;
            if (!run(git + " status --porcelain -- '*.ino' '*.cpp' '*.h' 2>/dev/null").empty())
                info += " (modified)";
        }
        else
        {
            size_t slash = srcDir.find_last_of('/');
            info += slash == std::string::npos ? srcDir : srcDir.substr(slash + 1);
        }
    }
    struct stat st;
    if (stat(exePath().c_str(), &st) == 0)
    {
        char when[32];
        struct tm t;
        localtime_r(&st.st_mtime, &t);
        strftime(when, sizeof(when), "built %H:%M:%S", &t);
        info += info.empty() ? when : std::string(" · ") + when;
    }
    return info;
}

// ---- Watching and building ------------------------------------------------------------------

static bool hasSuffix(const std::string &s, const char *suffix)
{
    size_t n = strlen(suffix);
    return s.size() >= n && s.compare(s.size() - n, n, suffix) == 0;
}

struct Scan
{
    uint64_t sig = 1469598103934665603ull; // FNV-1a over names, sizes and times
    long newest = 0;                         // newest mtime, seconds
    void add(const std::string &path, const struct stat &st)
    {
        auto mix = [&](uint64_t v) {
            for (int i = 0; i < 8; i++)
                sig = (sig ^ ((v >> (i * 8)) & 0xFF)) * 1099511628211ull;
        };
        for (char c : path)
            sig = (sig ^ (uint8_t)c) * 1099511628211ull;
        mix((uint64_t)st.st_size);
        mix((uint64_t)st.st_mtimespec.tv_sec * 1000000000ull + st.st_mtimespec.tv_nsec);
        if (st.st_mtimespec.tv_sec > newest)
            newest = st.st_mtimespec.tv_sec;
    }
};

// Sources only: *.ino/*.cpp/*.h at the top of dir; everything under it when recursive.
static void scanDir(Scan &scan, const std::string &dir, bool recursive)
{
    DIR *d = opendir(dir.c_str());
    if (!d)
        return;
    std::vector<std::string> names;
    while (struct dirent *e = readdir(d))
        if (e->d_name[0] != '.')
            names.push_back(e->d_name);
    closedir(d);
    std::sort(names.begin(), names.end());
    for (auto &name : names)
    {
        std::string path = dir + "/" + name;
        struct stat st;
        if (stat(path.c_str(), &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode))
        {
            if (recursive)
                scanDir(scan, path, true);
        }
        else if (recursive || hasSuffix(name, ".ino") || hasSuffix(name, ".cpp") || hasSuffix(name, ".h"))
            scan.add(path, st);
    }
}

static Scan scanSources()
{
    Scan scan;
    scanDir(scan, sim::srcDir, false);
    scanDir(scan, sim::srcDir + "/src", true);
    scanDir(scan, sim::srcDir + "/fonts", true);
    scanDir(scan, sim::srcDir + "/art", true);
    scanDir(scan, sim::simDir + "/src", true);
    scanDir(scan, sim::simDir + "/include", true);
    struct stat st;
    if (stat((sim::simDir + "/Makefile").c_str(), &st) == 0)
        scan.add(sim::simDir + "/Makefile", st);
    return scan;
}

static long binaryTime()
{
    struct stat st;
    return stat(exePath().c_str(), &st) == 0 ? (long)st.st_mtimespec.tv_sec * 1000000000L + st.st_mtimespec.tv_nsec
                                              : 0;
}

// Runs make for this source folder into the folder the binary is in; the
// compiler's messages go to the terminal.
static void build(bool manual)
{
    std::string exe = exePath();
    std::string buildDir = exe.substr(0, exe.find_last_of('/'));
    long before = binaryTime();
    sim::buildStatus = sim::BUILD_RUNNING;
    fprintf(stderr, "[sim] building %s ...\n", sim::srcDir.c_str());
    std::string cmd = "make -s -C " + quoted(sim::simDir) + " -j" + std::to_string(std::thread::hardware_concurrency()) +
                      " SKETCH=" + quoted(sim::srcDir) + " BUILD=" + quoted(buildDir) + " 2>&1";
    FILE *p = popen(cmd.c_str(), "r");
    int status = -1;
    if (p)
    {
        char line[1024];
        while (fgets(line, sizeof(line), p))
            fputs(line, stderr);
        status = pclose(p);
    }
    if (status != 0)
    {
        fprintf(stderr, "[sim] build failed: still running the last good build\n");
        sim::buildStatus = sim::BUILD_FAILED;
        return;
    }
    if (binaryTime() == before)
    {
        fprintf(stderr, "[sim] already up to date\n");
        sim::buildStatus = manual ? sim::BUILD_UP_TO_DATE : sim::BUILD_OK;
        return;
    }
    fprintf(stderr, "[sim] built: relaunching\n");
    sim::relaunch(currentScreen());
}

void sim::requestRebuild()
{
    rebuildRequested = true;
}

void sim::watchStart()
{
    if (srcDir.empty() || simDir.empty())
        return;
    std::thread([] {
        using namespace std::chrono;
        Scan last = scanSources();
        // Edited while the last build ran: build again right away (unless
        // this run is the fallback after a failed build: that waits for a save).
        bool pending = buildStatus != BUILD_FAILED && last.newest * 1000000000L > binaryTime();
        auto changedAt = steady_clock::now() - seconds(1);
        auto upToDateAt = steady_clock::now();
        for (;;)
        {
            std::this_thread::sleep_for(milliseconds(400));
            Scan now = scanSources();
            if (now.sig != last.sig)
            {
                last = now;
                pending = true;
                changedAt = steady_clock::now(); // wait for the editor to finish saving
            }
            if (buildStatus == BUILD_UP_TO_DATE && steady_clock::now() - upToDateAt > seconds(3))
                buildStatus = BUILD_OK;
            bool manual = rebuildRequested.exchange(false);
            if (manual || (pending && autoRebuild && steady_clock::now() - changedAt > milliseconds(600)))
            {
                pending = false;
                build(manual);
                upToDateAt = steady_clock::now();
            }
        }
    }).detach();
}
