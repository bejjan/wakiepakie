# Host build of the wakiepakie sketch: the sketch's own sources, compiled with
# clang against the shims in sim/include and sim/src. Run `make` here, or
# sim/run.sh to build and start it.
#
#   SKETCH   the sketch folder (default: the one this sim/ is in)
#   BUILD    where objects and the binary go (default: sim/build)
#   INKPLATE the installed InkplateLibrary (for its Adafruit_GFX sources)

SIM      := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
SKETCH   ?= $(abspath $(SIM)/..)
BUILD    ?= $(SIM)/build
ARDUINO_USER ?= $(shell arduino-cli config get directories.user 2>/dev/null || echo $(HOME)/Documents/Arduino)
INKPLATE ?= $(ARDUINO_USER)/libraries/InkplateLibrary
# The sketch's code: in src/, or next to the .ino in an older checkout.
CODE     := $(if $(wildcard $(SKETCH)/src/*.cpp),$(SKETCH)/src,$(SKETCH))
GFX_DIR  := $(INKPLATE)/src/graphics/Adafruit_GFX

# Replaced by sim/src: they talk to the radio, the OTA partitions and the
# library's private members.
REPLACED := wifi.cpp ota.cpp framedump.cpp

SKETCH_SRCS := $(filter-out $(addprefix $(CODE)/,$(REPLACED)),$(wildcard $(CODE)/*.cpp))
INO         := $(wildcard $(SKETCH)/*.ino)
SIM_SRCS    := $(wildcard $(SIM)/src/*.cpp)
SIM_MM      := $(wildcard $(SIM)/src/*.mm)

OBJS := $(patsubst $(CODE)/%.cpp,$(BUILD)/code/%.o,$(SKETCH_SRCS)) \
        $(patsubst $(SKETCH)/%.ino,$(BUILD)/code/%.ino.o,$(INO)) \
        $(patsubst $(SIM)/src/%.cpp,$(BUILD)/sim/%.o,$(SIM_SRCS)) \
        $(patsubst $(SIM)/src/%.mm,$(BUILD)/sim/%.o,$(SIM_MM)) \
        $(BUILD)/lib/Adafruit_GFX.o

BIN := $(BUILD)/wakiepakie-sim

CXX      := clang++
DEFINES  := -DWAKIE_SIM -DARDUINO=10819 -DARDUINO_INKPLATE4TEMPERA
# -iquote: the sketch's headers by "name.h" only, so its strings.h can't stand
# in for the system's <strings.h>.
INCLUDES := -I$(SIM)/include -I$(SIM)/src -I$(GFX_DIR) -iquote $(CODE)
CXXFLAGS := -std=gnu++17 -O1 -g -MMD -MP $(DEFINES) $(INCLUDES) \
            -Wno-unused-command-line-argument -Wno-format
LDFLAGS  := -framework Cocoa -framework AudioToolbox -framework IOKit -lz

.PHONY: all clean
all: $(BIN)

$(BIN): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/code/%.o: $(CODE)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Arduino adds `#include <Arduino.h>` to the .ino; so does this.
$(BUILD)/code/%.ino.o: $(SKETCH)/%.ino
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -x c++ -include Arduino.h -c $< -o $@

$(BUILD)/sim/%.o: $(SIM)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -Wall -c $< -o $@

$(BUILD)/sim/%.o: $(SIM)/src/%.mm
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -fobjc-arc -Wall -c $< -o $@

$(BUILD)/lib/Adafruit_GFX.o: $(GFX_DIR)/Adafruit_GFX.cpp
	@test -f $< || { echo "InkplateLibrary not found at $(INKPLATE) (set INKPLATE=...)"; exit 1; }
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -w -c $< -o $@

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d)
