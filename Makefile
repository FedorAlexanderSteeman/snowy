# Snowy (CoCo 3) - build with CMOC from an MSYS2 (or any Unix-like) shell
#
#   make        regenerate graphics if a PNG changed, then build BOTH
#                 build/snowy.bin  the program
#                 build/snowy.dsk  Disk Basic image holding SNOWY.BIN (mount it in your emulator)
#   make dsk    same as make (kept as a shortcut)
#   make gfx    force regeneration of src/gfx_data.c/.h from the PNGs
#   make clean

CMOC    ?= cmoc
TARGET  := snowy
BUILD   := build
SRCS    := src/main.c src/gfx.c src/input.c src/gfx_data.c
OBJS    := $(SRCS:src/%.c=$(BUILD)/%.o)

# Python for the PNG converter. Uses the project's .venv if there is one, else the Windows
# "py" launcher. Override with:  make PYTHON=python3
PYTHON  ?= $(firstword $(wildcard .venv/Scripts/python.exe .venv/bin/python) py)

CFLAGS  := --coco -O2 -Isrc
LDFLAGS := --coco --limit=7800        # fail the build if the program grows into the stack

# ---- Artwork --------------------------------------------------------------------------
# [GROUP:]NAME=file. All images share one 16-colour palette, so they are converted together.
# GROUP:... frames are padded to one size and get a mirrored "_left" copy (see tools/png2gfx.py).
GFX_SPECS := \
    snowy:stand=assets/snowy2.png \
    snowy:walk1=assets/snowy3.png \
    snowy:walk2=assets/snowy4.png \
    tile=assets/platform_tile1.png
GFX_PNGS  := $(foreach s,$(GFX_SPECS),$(word 2,$(subst =, ,$(s))))
# --bg: background colour (RRGGBB). --map: treat the walk frames' grey as the standing frame's grey.
GFX_OPTS  := --bg 000055 --map 808080=686868

all: $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).dsk

$(BUILD)/%.o: src/%.c $(wildcard src/*.h) | $(BUILD)
	$(CMOC) $(CFLAGS) -c -o $@ $<

$(BUILD)/$(TARGET).bin: $(OBJS)
	$(CMOC) $(LDFLAGS) -o $@ $(OBJS)

# Regenerate the graphics data whenever a PNG (or the converter) is newer than the output.
# The .h is written by the same run, so it just follows the .c.
src/gfx_data.c: $(GFX_PNGS) tools/png2gfx.py
	@$(PYTHON) -c "import PIL" 2>/dev/null || { \
	    echo "Pillow is missing for '$(PYTHON)'. Install it:  $(PYTHON) -m pip install pillow"; exit 1; }
	$(PYTHON) tools/png2gfx.py --out src/gfx_data $(GFX_OPTS) $(GFX_SPECS)

src/gfx_data.h: src/gfx_data.c ;

gfx:
	@$(MAKE) --no-print-directory -B src/gfx_data.c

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