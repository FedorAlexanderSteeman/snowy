# Snowy (CoCo 3) - build with CMOC from an MSYS2 (or any Unix-like) shell
#
#   make        build/snowy.bin
#   make gfx    regenerate src/gfx_data.c/.h from the PNGs (needs Python + Pillow)
#   make dsk    build/snowy.dsk  (Disk Basic image holding SNOWY.BIN; mount it in your emulator)
#   make clean

CMOC    ?= cmoc
PYTHON  ?= python3        # only used when a PNG in assets/ changes; try PYTHON=py for Windows Python
TARGET  := snowy
BUILD   := build
SRCS    := src/main.c src/gfx.c src/input.c src/gfx_data.c
OBJS    := $(SRCS:src/%.c=$(BUILD)/%.o)

CFLAGS  := --coco -O2 -Isrc
LDFLAGS := --coco --limit=7800        # fail the build if the program grows into the stack

all: $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CMOC) $(CFLAGS) -c -o $@ $<

$(BUILD)/$(TARGET).bin: $(OBJS)
	$(CMOC) $(LDFLAGS) -o $@ $(OBJS)

# Regenerate src/gfx_data.c/.h after you change a PNG in assets/ (needs Python + Pillow).
# Not part of the normal build: the generated files are already in src/.
# Everything shares one palette, so all images go through the converter together.
gfx:
	$(PYTHON) tools/png2gfx.py --out src/gfx_data --bg 000055 \
	    snowy=assets/snowy2.png tile=assets/platform_tile1.png

# A blank Disk Basic image is 35 tracks x 18 sectors x 256 bytes = 161280 bytes of $FF.
$(BUILD)/$(TARGET).dsk: $(BUILD)/$(TARGET).bin
	head -c 161280 /dev/zero | tr '\000' '\377' > $@
	writecocofile $@ $<

dsk: $(BUILD)/$(TARGET).dsk

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

.PHONY: all dsk gfx clean