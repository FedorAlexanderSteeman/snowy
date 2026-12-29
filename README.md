# Snowy (CoCo 3, CMOC)

A level of 16x12 platform tiles with Snowy, the player's bear, and an imp that patrols by itself. Left / Right
walk, Up jumps (straight up, or diagonally while a direction key is held). Dark blue background, black border,
one 16-colour palette defined by you in `assets/palette.png`. Click the emulator first so it has keyboard focus.

## 1. Tools (MSYS2)

CMOC has no current official Windows build, so it is built and run from an MSYS2 shell. You need `make`, `gcc`,
`bison`, `flex` and `perl` (`pacman -S make gcc bison flex perl`), then build **LWTOOLS** first and **CMOC** second
from their source tarballs (lwtools.ca, sarrazip.com/dev/cmoc.html):
```
tar xzf lwtools-*.tar.gz && cd lwtools-* && make && make install && cd ..
tar xzf cmoc-*.tar.gz    && cd cmoc-*    && ./configure && make && make install
```
Check: `cmoc --version`, `lwasm --version`, `writecocofile --help`.

## 2. Build and run

Open the project folder in VS Code; **Ctrl+Shift+B** runs `make` through MSYS2's bash (see `.vscode/tasks.json`).
```
make        # regenerates the graphics if a PNG changed, builds build/snowy.bin and build/snowy.dsk
make gfx    # force regeneration of src/gfx_data.c/.h
make clean
```
Mount `build\snowy.dsk` in the emulator and type `LOADM"SNOWY":EXEC`. The graphics are regenerated whenever a
PNG in `assets/`, the converter or the Makefile is newer than `src/gfx_data.c`; this needs Python with Pillow
(`pip install pillow`, in the project's `.venv` if it has one). Reset the machine to leave the game.

## 3. Files

| File | Purpose |
|---|---|
| `assets/palette.png` | **the palette**: 16 colours in reading order (8x2); slot 0 = transparent/background |
| `assets/snowy2..6.png` | Snowy: 2 stand, 3 walk 1, 4 walk 2, 5 and 6 jump (all facing right) |
| `assets/imp2..4.png` | the imp: stand, walk 1, walk 2 (facing right) |
| `assets/platform1.png` | the platform tile, 16 wide x 12 tall |
| `tools/png2gfx.py` | PNGs -> `src/gfx_data.c/.h` (4 bits per pixel, your palette, mirrored copies) |
| `src/config.h` | the tuning numbers: Snowy's and the imp's step and animation speeds |
| `src/main.c` | start-up, then each frame: vsync, read keys, `update` + `draw` every entity |
| `src/entity.h` | what an entity is: two function pointers, `update` and `draw` |
| `src/anim.c/.h` | animations as data (picture number, duration, lift per step) and the `Animator` that tracks one |
| `src/snowy.c/.h` | Snowy: his animations (idle, walk, jump) and his rules |
| `src/patrol.c/.h` | the imp: its walk cycle and its patrol |
| `src/sprite.c/.h` | position + what is on screen; `sprite_draw` repaints what a move uncovers, then copies the picture |
| `src/level.c/.h` | the level map (edit it here), floor and edges, repainting the background |
| `src/gfx.c/.h` | the video hardware: screen mode, palette, `gfx_blit_rect`, `gfx_fill`, vsync |
| `src/input.c/.h` | Left / Right / Up read straight from the keyboard matrix |

## 4. How it works

**Frame loop.** Each frame: wait for the 60 Hz vertical sync, scan the keys once, then for each entity in order
`update(e)` and `draw(e)`. main() does not know what an entity is; each keeps its own state, so each can be at a
different point of a different animation. To add one: a struct starting with an `Entity`, its `update` and `draw`,
an init function, and one line in `main.c` (`patrol.c` is a complete small example).

**Animations** (`anim.h`) are data: a list of steps `{ picture number, frames, lift }`. Each step lasts its own number
of frames; `lift` is pixels above the floor (0 except in a jump). An animation loops or plays once (`done` is set).
A picture is named by its number from `gfx_data.h` (`SNOWY_WALK1`, `IMP_STAND` ...): the number of the picture
facing right, and that number + 1 is the one facing left. The converter puts all of a group's pictures in one
array (`snowy_pixels`), so picture n is at `snowy_pixels + n * SNOWY_PIC_BYTES`, which the entity works out when it
draws. The tables hold only small constants, so the compiler stores them as plain data (pointers would need code
that fills the tables in at start-up). Nothing waits for an animation to finish: the entity advances its
`Animator` once per frame and asks which picture number to draw.

**Drawing** (`sprite.c`). `sprite_draw` does nothing if the picture and place are unchanged. Otherwise it
repaints the part of the old picture the new one will not cover (a thin strip for a sideways step, the whole old
rectangle for vertical or large moves) from the level map, then copies the new picture. Pictures are opaque
rectangles: palette index 0 shows as the background colour. There is no transparency yet.

**Level** (`level.c`). 20 columns x 16 rows of 16x12 tiles, written as text: `#` = platform tile, `.` = empty. A
character is 24 pixels (two rows) tall and a platform is one row thick, so platforms are every third row (15 =
floor, 12, 9, 6, 3): the platform above sits exactly on the head of a bear standing below it. The tile size sets
everything; the build stops with a message for any tile other than 16x12.

**Colours.** The screen shows 16 colours at a time, in 4 brightness levels per channel (each channel 00, 55, AA
or FF). `png2gfx.py` maps every pixel of every picture to the nearest of your palette colours and prints a
"colour check" listing any colour that is off those levels or not in the palette, with where it ends up. Your
PNGs are only read, never changed. **Background colour:** palette index 0 is the background. It is chosen by
`BG := 000055` in the Makefile (RRGGBB); every pixel with index 0 (the cleared screen, repainted areas, and the
transparent pixels of every picture) shows it. The border is black, set in `gfx_init`.

**Jumping** (`snowy.c`, table `jump_steps`). Tap Up on the floor; holding it gives one jump. 8 steps following the
pictures 2 3 5 6 6 3 2 and a final 2:

| step | picture | frames | lift |
|---|---|---|---|
| 1 | snowy2 | 2 | 8 |
| 2 | snowy3 | 3 | 22 |
| 3 | snowy5 | 5 | 36 |
| 4 the top | snowy6 | 10 | 44 |
| 5 | snowy6 | 5 | 36 |
| 6 | snowy3 | 3 | 22 |
| 7 | snowy2 | 2 | 8 |
| 8 | snowy2 | 2 | 0 |

32 frames, peaking 44 pixels up: 8 above the top of the lowest platform (36 above the floor). Left and Right steer
in the air at walking speed; a held key moves him 32 pixels over a jump. The numbers are a first guess.

**Screen memory.** The screen is 160 bytes/row x 192 rows at physical `$60000` (GIME `$FF9D/$FF9E` = `$C0/$00`),
four 8K blocks `$30`-`$33`. The CPU sees only 64K, so `gfx.c` maps MMU slots 4, 5 and 6 (`$8000-$DFFF`) onto
three consecutive blocks, a 24K window, once per drawing call, and then steps one row down by adding 160. That
is why no picture may be more than 100 rows tall. Interrupts are masked and the CPU runs at 1.79 MHz
(`$FFD9`); Basic never runs again.

## 5. Limitations and next steps

* Two sprites must not overlap: each repaints the background under itself, which would damage the other. A
  sprite crossing a platform shows a background-coloured box. Nothing stops Snowy jumping into a platform, and he
  cannot land on one yet.
* Possible speed-ups: the row loops of `gfx_blit_rect` and `gfx_fill` in assembly; erasing only the rows a
  jump uncovers; transparency (needs a draw-into-RAM-then-copy approach to avoid flicker); page flipping.
