#!/bin/bash
# Builds the simulator (if anything changed) and opens it: the sketch's UI in a
# 600x600 window, the mouse as a finger, this terminal as the serial monitor.
#
#   sim/run.sh                  window, sound on
#   sim/run.sh --mute           no buzzer
#   sim/run.sh --scale 1.5      bigger window
#   sim/run.sh --headless       no window: drive it with serial and ~ commands
#   sim/run.sh --fresh          forget the saved settings first (a new device)
#
# Type serial commands here as on the device (S, G 21, T 07:00, W x y, ...).
# Settings are kept in sim/prefs.json; 'Z' and '~shot' save PNGs in sim/out/.
set -euo pipefail

SIM="$(cd "$(dirname "$0")" && pwd)"

args=()
for a in "$@"; do
    if [ "$a" = "--fresh" ]; then
        rm -f "$SIM/prefs.json"
    else
        args+=("$a")
    fi
done

make -s -C "$SIM" -j"$(sysctl -n hw.ncpu)"
exec "$SIM/build/wakiepakie-sim" --prefs "$SIM/prefs.json" --out "$SIM/out" ${args[@]+"${args[@]}"}
