// The simulator's window (AppKit) and buzzer (CoreAudio), and main().
//
// The sketch runs on its own thread, as it would on the ESP32; this file owns
// the main thread, which macOS needs for the window. The window shows the
// panel (as it looks at each moment of an update: panel.cpp), a mouse button held
// down is a finger on the screen, and the frontlight tints the paper.
//
//   wakiepakie-sim [--headless] [--mute] [--scale N] [--prefs FILE] [--out DIR]
//                  [--real | --instant] [--still] [--src DIR --sim DIR] [--watch | --no-watch] [--screen N] [--build-failed]
//
// With --src and --sim (sim/run.sh passes them) it follows the sources: the
// Simulator menu's Rebuild Now (Cmd-R), and with auto-rebuild on, a rebuild
// whenever they change; a new build relaunches on the same screen.

#import <AudioToolbox/AudioToolbox.h>
#import <Cocoa/Cocoa.h>

#include "sim.h"

#include <cmath>
#include <thread>

namespace sim
{
extern char **restartArgv;
}

// ---- Buzzer -------------------------------------------------------------------------

static const double SAMPLE_RATE = 44100;

static OSStatus render(void *, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 frames,
                       AudioBufferList *io)
{
    static double phase = 0;
    static float level = 0; // short ramps instead of clicks at every edge
    float *out = (float *)io->mBuffers[0].mData;
    bool on = sim::buzzerOn && !sim::mute;
    double step = sim::buzzerHz / SAMPLE_RATE;
    for (UInt32 i = 0; i < frames; i++)
    {
        float target = on ? 0.12f : 0.0f;
        level += (target - level) * 0.05f;
        phase += step;
        if (phase >= 1)
            phase -= floor(phase);
        out[i] = phase < 0.5 ? level : -level; // the RC oscillator is roughly square
    }
    return noErr;
}

void sim::audioStart()
{
    AudioComponentDescription desc = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput,
                                      kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent comp = AudioComponentFindNext(nullptr, &desc);
    AudioUnit unit;
    if (!comp || AudioComponentInstanceNew(comp, &unit) != noErr)
    {
        fprintf(stderr, "[sim] no audio output\n");
        return;
    }
    AudioStreamBasicDescription fmt = {};
    fmt.mSampleRate = SAMPLE_RATE;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
    fmt.mChannelsPerFrame = 1;
    fmt.mBitsPerChannel = 32;
    fmt.mBytesPerFrame = 4;
    fmt.mFramesPerPacket = 1;
    fmt.mBytesPerPacket = 4;
    AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt, sizeof(fmt));
    AURenderCallbackStruct cb = {render, nullptr};
    AudioUnitSetProperty(unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof(cb));
    if (AudioUnitInitialize(unit) != noErr || AudioOutputUnitStart(unit) != noErr)
        fprintf(stderr, "[sim] audio output failed to start\n");
}

// ---- Window -----------------------------------------------------------------------------

@interface PanelView : NSView
@end

@implementation PanelView
{
    uint8_t _panel[sim::W * sim::H];
    uint32_t _rgba[sim::W * sim::H];
    uint32_t _version;
    bool _light;
    int _lightLevel;
    int _buildStatus;
    bool _dirty;
}

- (instancetype)initWithFrame:(NSRect)frame
{
    if ((self = [super initWithFrame:frame]))
    {
        memset(_panel, 255, sizeof(_panel));
        _dirty = true;
        [NSTimer scheduledTimerWithTimeInterval:1.0 / 60
                                        repeats:YES
                                          block:^(NSTimer *) {
                                            [self poll];
                                          }];
    }
    return self;
}

- (BOOL)isFlipped
{
    return YES;
}

- (BOOL)acceptsFirstMouse:(NSEvent *)event
{
    return YES; // the first click on an inactive window is already a touch
}

- (void)poll
{
    bool light = sim::frontlightOn;
    int level = sim::frontlightLevel;
    int status = sim::buildStatus;
    if (status != _buildStatus)
    {
        _buildStatus = status;
        [self setNeedsDisplay:YES];
    }
    if (sim::inkTake(_panel, &_version) || light != _light || (light && level != _lightLevel))
    {
        _light = light;
        _lightLevel = level;
        _dirty = true;
        [self setNeedsDisplay:YES];
    }
}

// E-paper colours: warm grey paper and near-black ink; the frontlight
// brightens the paper towards a warm white.
- (void)rebuild
{
    float t = _light ? 0.35f + 0.65f * (_lightLevel / 63.0f) : 0;
    float paper[3] = {214 + t * (255 - 214), 212 + t * (247 - 212), 204 + t * (228 - 204)};
    float ink[3] = {28, 28, 30};
    static uint32_t lut[256];
    for (int i = 0; i < 256; i++)
    {
        float f = i / 255.0f;
        uint32_t r = (uint32_t)(ink[0] + (paper[0] - ink[0]) * f);
        uint32_t g = (uint32_t)(ink[1] + (paper[1] - ink[1]) * f);
        uint32_t b = (uint32_t)(ink[2] + (paper[2] - ink[2]) * f);
        lut[i] = 0xFF000000u | b << 16 | g << 8 | r; // RGBA bytes, little-endian
    }
    for (int i = 0; i < sim::W * sim::H; i++)
        _rgba[i] = lut[_panel[i]];
    _dirty = false;
}

- (void)drawRect:(NSRect)dirtyRect
{
    if (_dirty)
        [self rebuild];
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGDataProviderRef data = CGDataProviderCreateWithData(nullptr, _rgba, sizeof(_rgba), nullptr);
    CGImageRef image = CGImageCreate(sim::W, sim::H, 8, 32, sim::W * 4, space,
                                     kCGBitmapByteOrderDefault | kCGImageAlphaNoneSkipLast, data, nullptr, false,
                                     kCGRenderingIntentDefault); // bytes R, G, B, unused
    CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
    CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
    CGContextSaveGState(ctx);
    CGContextTranslateCTM(ctx, 0, self.bounds.size.height);
    CGContextScaleCTM(ctx, 1, -1); // the view is flipped; images draw bottom-up
    CGContextDrawImage(ctx, self.bounds, image);
    CGContextRestoreGState(ctx);
    CGImageRelease(image);
    CGDataProviderRelease(data);
    CGColorSpaceRelease(space);
    [self drawBanner];
}

// A strip along the bottom while building, after a failed build, or briefly
// when Rebuild Now found nothing new.
- (void)drawBanner
{
    NSString *text;
    NSColor *color;
    switch (_buildStatus)
    {
    case sim::BUILD_RUNNING:
        text = @"Building…";
        color = [NSColor colorWithCalibratedRed:0.15 green:0.35 blue:0.75 alpha:0.92];
        break;
    case sim::BUILD_FAILED:
        text = @"Build failed: the errors are in the terminal. Running the last good build.";
        color = [NSColor colorWithCalibratedRed:0.78 green:0.12 blue:0.12 alpha:0.92];
        break;
    case sim::BUILD_UP_TO_DATE:
        text = @"Already up to date";
        color = [NSColor colorWithCalibratedRed:0.15 green:0.5 blue:0.25 alpha:0.92];
        break;
    default:
        return;
    }
    CGFloat h = 26;
    NSRect strip = NSMakeRect(0, self.bounds.size.height - h, self.bounds.size.width, h);
    [color setFill];
    NSRectFillUsingOperation(strip, NSCompositingOperationSourceOver);
    NSMutableParagraphStyle *para = [NSMutableParagraphStyle new];
    para.alignment = NSTextAlignmentCenter;
    para.lineBreakMode = NSLineBreakByTruncatingTail;
    NSDictionary *attrs = @{
        NSFontAttributeName : [NSFont systemFontOfSize:12 weight:NSFontWeightMedium],
        NSForegroundColorAttributeName : NSColor.whiteColor,
        NSParagraphStyleAttributeName : para,
    };
    [text drawInRect:NSInsetRect(strip, 8, 5) withAttributes:attrs];
}

- (void)touchAt:(NSEvent *)event down:(bool)down
{
    NSPoint p = [self convertPoint:event.locationInWindow fromView:nil];
    int x = (int)floor(p.x * sim::W / self.bounds.size.width);
    int y = (int)floor(p.y * sim::H / self.bounds.size.height);
    if (down)
        sim::touchDown(x, y);
    else
        sim::touchMove(x, y);
}

- (void)mouseDown:(NSEvent *)event
{
    [self touchAt:event down:true];
}

- (void)mouseDragged:(NSEvent *)event
{
    [self touchAt:event down:false];
}

- (void)mouseUp:(NSEvent *)event
{
    sim::touchUp();
}

@end

@interface AppDelegate : NSObject <NSApplicationDelegate>
@end

@implementation AppDelegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app
{
    return YES;
}

- (void)rebuildNow:(id)sender
{
    sim::requestRebuild();
}

- (void)toggleAutoRebuild:(id)sender
{
    sim::autoRebuild = !sim::autoRebuild;
    fprintf(stderr, "[sim] rebuild on save: %s\n", sim::autoRebuild ? "on" : "off");
}

- (void)toggleReal:(id)sender
{
    sim::realPanel = !sim::realPanel;
    fprintf(stderr, "[sim] the screen behaves like the clock's: %s\n", sim::realPanel ? "on" : "off");
}

- (void)toggleMotion:(id)sender
{
    sim::useMotion = !sim::useMotion;
    fprintf(stderr, "[sim] the Mac's motion sensor: %s\n", sim::useMotion ? "on" : "off");
}

- (void)shakeNow:(id)sender
{
    sim::shakeIt();
}

- (BOOL)validateMenuItem:(NSMenuItem *)item
{
    if (item.action == @selector(toggleAutoRebuild:))
        item.state = sim::autoRebuild ? NSControlStateValueOn : NSControlStateValueOff;
    if (item.action == @selector(toggleMotion:))
        item.state = sim::useMotion ? NSControlStateValueOn : NSControlStateValueOff;
    if (item.action == @selector(toggleReal:))
        item.state = sim::realPanel ? NSControlStateValueOn : NSControlStateValueOff;
    if (item.action == @selector(rebuildNow:) || item.action == @selector(toggleAutoRebuild:))
        return !sim::srcDir.empty() && !sim::simDir.empty();
    return YES;
}

// The sketch and audio threads never stop, so skip the static destructors.
- (void)applicationWillTerminate:(NSNotification *)note
{
    sim::motionStop();
    fflush(stdout);
    _exit(0);
}
@end

static PanelView *panelView = nil;

static bool saveWindowShot(const char *path)
{
    __block bool ok = false;
    std::string target = path;
    dispatch_sync(dispatch_get_main_queue(), ^{
      [panelView poll];
      NSBitmapImageRep *rep = [panelView bitmapImageRepForCachingDisplayInRect:panelView.bounds];
      [panelView cacheDisplayInRect:panelView.bounds toBitmapImageRep:rep];
      NSData *png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
      ok = [png writeToFile:[NSString stringWithUTF8String:target.c_str()] atomically:YES];
    });
    return ok;
}

static void runWindow(double scale)
{
    @autoreleasepool
    {
        NSApplication *app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        static AppDelegate *delegate = [AppDelegate new];
        app.delegate = delegate;

        NSMenu *bar = [NSMenu new];
        NSMenuItem *appItem = [NSMenuItem new];
        [bar addItem:appItem];
        NSMenu *appMenu = [NSMenu new];
        [appMenu addItemWithTitle:@"Quit wakiepakie" action:@selector(terminate:) keyEquivalent:@"q"];
        appItem.submenu = appMenu;

        NSMenuItem *simItem = [NSMenuItem new];
        [bar addItem:simItem];
        NSMenu *simMenu = [[NSMenu alloc] initWithTitle:@"Simulator"];
        [simMenu addItemWithTitle:@"Rebuild Now" action:@selector(rebuildNow:) keyEquivalent:@"r"];
        [simMenu addItemWithTitle:@"Rebuild Automatically on Save"
                           action:@selector(toggleAutoRebuild:)
                    keyEquivalent:@""];
        [simMenu addItem:[NSMenuItem separatorItem]];
        [simMenu addItemWithTitle:@"Slow Screen, Like the Clock's" action:@selector(toggleReal:) keyEquivalent:@"l"];
        [simMenu addItemWithTitle:@"Shake" action:@selector(shakeNow:) keyEquivalent:@"k"];
        [simMenu addItemWithTitle:@"Move With This Mac" action:@selector(toggleMotion:) keyEquivalent:@""];
        simItem.submenu = simMenu;
        app.mainMenu = bar;

        NSRect frame = NSMakeRect(0, 0, sim::W * scale, sim::H * scale);
        NSWindow *window = [[NSWindow alloc] initWithContentRect:frame
                                                       styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                                                 NSWindowStyleMaskMiniaturizable
                                                         backing:NSBackingStoreBuffered
                                                           defer:NO];
        std::string info = sim::runningInfo();
        window.title = [NSString stringWithUTF8String:("wakiepakie — " + (info.empty() ? "Inkplate 4TEMPERA" : info)).c_str()];
        panelView = [[PanelView alloc] initWithFrame:frame];
        window.contentView = panelView;
        sim::windowShot = saveWindowShot;
        window.contentAspectRatio = NSMakeSize(1, 1);
        [window center];
        [window setFrameAutosaveName:@"wakiepakie-sim"]; // then wherever it was last left
        [window makeKeyAndOrderFront:nil];
        [app activateIgnoringOtherApps:YES];
        [app run];
    }
}

// ---- main ----------------------------------------------------------------------------------

int main(int argc, char **argv)
{
    sim::restartArgv = argv;
    bool headless = false;
    double scale = 1;
    int real = -1; // unless it's said: in the window
    bool still = false;
    for (int i = 1; i < argc; i++)
    {
        std::string a = argv[i];
        if (a == "--headless")
            headless = true;
        else if (a == "--mute")
            sim::mute = true;
        else if (a == "--real")
            real = 1;
        else if (a == "--instant")
            real = 0;
        else if (a == "--still")
            still = true;
        else if (a == "--scale" && i + 1 < argc)
            scale = atof(argv[++i]);
        else if (a == "--prefs" && i + 1 < argc)
            sim::prefsPath = argv[++i];
        else if (a == "--out" && i + 1 < argc)
            sim::outDir = argv[++i];
        else if (a == "--src" && i + 1 < argc)
            sim::srcDir = argv[++i];
        else if (a == "--sim" && i + 1 < argc)
            sim::simDir = argv[++i];
        else if (a == "--watch")
            sim::autoRebuild = true;
        else if (a == "--no-watch")
            sim::autoRebuild = false;
        else if (a == "--screen" && i + 1 < argc)
            sim::startScreen = atoi(argv[++i]);
        else if (a == "--build-failed")
            sim::buildStatus = sim::BUILD_FAILED;
        else
        {
            fprintf(stderr,
                    "usage: %s [--headless] [--mute] [--scale N] [--prefs FILE] [--out DIR]\n"
                    "       [--real | --instant] [--still] [--src DIR --sim DIR] [--watch | --no-watch] [--screen N] [--build-failed]\n",
                    argv[0]);
            return 2;
        }
    }
    if (scale < 0.5 || scale > 4)
        scale = 1;
    sim::realPanel = real < 0 ? !headless : real;
    setvbuf(stdout, nullptr, _IOLBF, 0);

    sim::serialStartReader();
    if (!sim::mute)
        sim::audioStart();
    sim::useMotion = !headless && !still;
    if (!headless)
        sim::motionStart();
    std::thread(sim::runFirmware).detach();
    sim::watchStart();
    std::string info = sim::runningInfo();
    if (!info.empty())
        fprintf(stderr, "[sim] running %s%s\n", info.c_str(),
                sim::autoRebuild ? "; rebuilds when the sources change" : "");

    if (headless)
        for (;;)
            pause();
    runWindow(scale);
    return 0;
}
