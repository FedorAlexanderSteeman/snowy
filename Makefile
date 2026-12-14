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
SRCS    := src/main.c src/snowy.c src/patrol.c src/sprite.c src/level.c src/anim.c \
           src/gfx.c src/input.c src/gfx_data.c
OBJS    := $(SRCS:src/%.c=$(BUILD)/%.o)

# Python for the PNG converter. Uses the project's .venv if there is one, else the Windows
# "py" launcher. Override with:  make PYTHON=python3
PYTHON  ?= $(firstword $(wildcard .venv/Scripts/python.exe .venv/bin/python) py)

# Self-erasing pictures (see src/config.h). 0 = off: every step erases its trail, which is always safe.
# 2 = every picture of every sprite group has a 2-pixel background column along the edge it walks away
# from (left edge on right-facing pictures), so a plain sideways step is simply drawn. Set it to 2 only
# when all your sprite PNGs have that column: the converter lists any that do not.
TRAIL_PX := 0

CFLAGS  := --coco -O2 -Isrc -DTRAIL_PX=$(TRAIL_PX)
LDFLAGS := --coco --limit=7800        # fail the build if the program grows into the stack

# ---- Artwork --------------------------------------------------------------------------
# [GROUP:]NAME=file. All images share one 16-colour palette, so they are converted together.
# GROUP:... frames are padded to one size and get a mirrored "_left" copy (see tools/png2gfx.py).
GFX_SPECS := \
    snowy:stand=assets/snowy2.png \
    snowy:walk1=assets/snowy3.png \
    snowy:walk2=assets/snowy4.png \
    snowy:jump1=assets/snowy5.png \
    snowy:jump2=assets/snowy6.png \
    imp:stand=assets/imp2.png \
    imp:walk1=assets/imp3.png \
    imp:walk2=assets/imp4.png \
    tile=assets/platform1.png
GFX_PNGS  := assets/palette.png $(foreach s,$(GFX_SPECS),$(word 2,$(subst =, ,$(s))))
# The 16 screen colours come from assets/palette.png (reading order); every picture is mapped to its
# nearest colours. Slot 0 is the BACKGROUND: palette.png leaves it transparent, and the colour it
# shows on screen is BG below. Every pixel with palette index 0 (the cleared screen, erased areas, and
# the transparent pixels of every picture) shows this colour. BG is RRGGBB in hex; the screen can only
# show 00, 55, AA or FF per channel, so it is rounded to the nearest (000055 shows as 000055).
BG        := 000055
GFX_OPTS  := --bg $(BG) --palette assets/palette.png --trail $(TRAIL_PX)

all: $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).dsk

# Objects also depend on the Makefile itself, so changing the file list or flags forces a rebuild.
$(BUILD)/%.o: src/%.c $(wildcard src/*.h) Makefile | $(BUILD)
	$(CMOC) $(CFLAGS) -c -o $@ $<

$(BUILD)/$(TARGET).bin: $(OBJS)
	$(CMOC) $(LDFLAGS) -o $@ $(OBJS)

# Regenerate the graphics data whenever a PNG (or the converter) is newer than the output.
# The .h is written by the same run, so it just follows the .c.
src/gfx_data.c: $(GFX_PNGS) tools/png2gfx.py Makefile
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
