#!/bin/bash
# Builds the simulator (if anything changed) and opens it: the sketch's UI in a
# 600x600 window, the mouse as a finger, this terminal as the serial monitor.
# While it runs, it rebuilds and relaunches itself when the firmware's sources
# change (Simulator menu: Rebuild Now, and the auto-rebuild switch).
#
#   sim/run.sh                       the firmware next to this sim/ folder
#   sim/run.sh --src ~/wakiepakie    the firmware in another checkout, as it is
#                                    on disk (any branch, uncommitted edits too)
#   sim/run.sh --no-watch            don't rebuild on save
#   sim/run.sh --mute                no buzzer
#   sim/run.sh --instant             the finished picture at once, without the clock's slow screen
#   sim/run.sh --scale 1.5           bigger window
#   sim/run.sh --still               don't use the Mac's motion sensor
#   sim/run.sh --headless            no window: drive it with serial and ~ commands
#                                    (instant, unless --real is given too)
#                                    (add --watch to rebuild there too)
#   sim/run.sh --fresh               forget the saved settings first (a new device)
#
# Type serial commands here as on the device (S, G 21, T 07:00, W x y, ...).
# Settings are kept in sim/prefs.json; 'Z' and '~shot' save PNGs in sim/out/.
set -euo pipefail

SIM="$(cd "$(dirname "$0")" && pwd)"
SRC="$(cd "$SIM/.." && pwd)"
watch=auto
headless=0
args=()
while [ $# -gt 0 ]; do
    case "$1" in
    --fresh) rm -f "$SIM/prefs.json" ;;
    --src)
        [ $# -ge 2 ] || { echo "--src needs a folder" >&2; exit 2; }
        SRC="$(cd "$2" && pwd)"
        shift
        ;;
    --watch) watch=1 ;;
    --no-watch) watch=0 ;;
    --headless) headless=1; args+=("$1") ;;
    *) args+=("$1") ;;
    esac
    shift
done
ls "$SRC"/*.ino >/dev/null 2>&1 || { echo "No sketch (.ino) in $SRC" >&2; exit 2; }

# One build folder per firmware folder, so objects from different checkouts
# never mix.
if [ "$SRC" = "$(cd "$SIM/.." && pwd)" ]; then
    BUILD="$SIM/build"
else
    BUILD="$SIM/build/src-$(basename "$SRC")-$(printf %s "$SRC" | shasum | cut -c1-8)"
fi

if ! make -s -C "$SIM" -j"$(sysctl -n hw.ncpu)" SKETCH="$SRC" BUILD="$BUILD"; then
    [ -x "$BUILD/wakiepakie-sim" ] || exit 1
    echo "Build failed: starting the last good build; it rebuilds on the next save." >&2
    args+=(--build-failed)
fi
if [ "$watch" = 1 ] || { [ "$watch" = auto ] && [ "$headless" = 0 ]; }; then args+=(--watch); fi
exec "$BUILD/wakiepakie-sim" --src "$SRC" --sim "$SIM" --prefs "$SIM/prefs.json" --out "$SIM/out" \
    ${args[@]+"${args[@]}"}
