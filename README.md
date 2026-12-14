# Snowy (CoCo 3, CMOC) - Step 10

A level of 16x16 platform tiles (the floor plus some platforms, drawn from a text map in `level.c`)
with Snowy on it, and optionally an imp patrolling by itself (`DEMO_PATROL` in `config.h`). Dark blue
background, black border. **Left / Right arrow keys walk Snowy, and the Up arrow makes him jump (straight up, or diagonally if a direction key is held); he stops at the screen edges, faces
the way he walks, and his feet animate while he moves.** The level is made of 16x12 tiles (20 columns, 16 rows), a character
is exactly two rows tall, and platforms are every third row, so a platform sits directly on top of the head
of a bear standing beneath it. Tiles a sprite uncovers are repainted from the map (this matters once he can jump). Every character is an "entity" that keeps its own state; main loops over them each frame.
All pictures use one 16-colour palette, defined by you in `assets/palette.png`. (Click the emulator
first so it has keyboard focus.)

## 1. Tools (MSYS2)

CMOC is a Unix-style (autotools) program with no current official Windows build, so it is
built and run from an MSYS2 shell. If you already have MSYS2 with `make`, `gcc`, `bison`,
`flex` and `perl`, you only need the two source builds below. Otherwise:
`pacman -S make gcc bison flex perl`.

Untested note: I have not seen CMOC built under MSYS2 specifically. It uses the same
Cygwin-derived runtime as Cygwin (where it is known to build), so it should work. If
`./configure` complains, send me the message.

In an MSYS2 shell, download the current tarballs (LWTOOLS from lwtools.ca, CMOC from
sarrazip.com/dev/cmoc.html), then build LWTOOLS first, CMOC second:
```
tar xzf lwtools-*.tar.gz && cd lwtools-* && make && make install && cd ..
tar xzf cmoc-*.tar.gz    && cd cmoc-*    && ./configure && make && make install
```
Check: `cmoc --version`, `lwasm --version`, `writecocofile --help`.

## 2. The project

Keep it anywhere on a normal Windows drive, e.g. `C:\dev\snowy`. Open that folder in
VS Code. **Ctrl+Shift+B** runs `make` through MSYS2's bash (see `.vscode/tasks.json`;
edit the path there if MSYS2 is not in `C:\msys64`).

```
make           # builds build/snowy.bin AND build/snowy.dsk (SNOWY.BIN on a Disk Basic image)
```
`build\snowy.dsk` is already on your Windows drive, so mount it directly in your emulator
and type: `LOADM"SNOWY":EXEC`

**Artwork is converted automatically.** `make` regenerates `src/gfx_data.c/.h` whenever a PNG in
`assets/` (or `tools/png2gfx.py`) is newer than them, so the graphics are always fresh. `make gfx`
forces it. This needs Python with Pillow. The Makefile uses `.venv\Scripts\python.exe` if the
project has a venv, otherwise the Windows `py` launcher (`make PYTHON=...` overrides). If `make`
says Pillow is missing, install it in the venv from PowerShell: `pip install pillow`.

Colours: the palette values are for an **RGB** monitor. If the emulator is set to composite
(XRoar: TV input), the same values show up as different colours. Switch it to RGB.

## 3. What each file does

| File | Purpose |
|---|---|
| `assets/palette.png` | **the palette**: 16 colours in reading order (8x2), slot 0 = transparent/background |
| `assets/snowy2/3/4.png` | Snowy: stand, walk 1, walk 2, facing right |
| `assets/snowy5/6.png` | Snowy's jump pictures. The jump is the sequence 2 3 5 6 6 3 2, so it also uses `snowy2.png` and `snowy3.png` |
| `assets/imp2/3/4.png` | the imp: stand, walk 1, walk 2, facing right |
| `assets/platform1.png` | the platform tile, 16 wide x 12 tall |
| `tools/png2gfx.py` | PNGs -> `src/gfx_data.c/.h` (4 bits per pixel, the palette from `palette.png`, mirrored copies) |
| `src/config.h` | **the knobs**: high-speed CPU, demo patrol, step and animation speeds (Snowy's and the imp's). `TRAIL_PX` is set in the Makefile |
| `src/main.c` | start-up, then the frame loop: vsync, read keys, `update` + `draw` every entity in order |
| `src/entity.h` | what an entity is: two function pointers, `update` and `draw` |
| `src/anim.c/.h` | animations as data (a list of pictures, each with its own frame count) and the `Animator` that tracks position in one |
| `src/snowy.c/.h` | Snowy: his animations and his rules (keys -> walking) |
| `src/patrol.c/.h` | the imp: an NPC that patrols by itself, with its own walk cycle (`DEMO_PATROL` in `config.h`) |
| `src/level.c/.h` | the level: the tile map (edit it here!), floor height and edges, one step, and repainting the background on demand |
| `src/sprite.c/.h` | a sprite = position + what is on screen; `sprite_draw` repaints what a move uncovers, then copies the picture |
| `src/gfx.c/.h` | the video hardware: screen mode, palette, `gfx_blit` / `gfx_blit_rect`, `gfx_fill`, vsync |
| `src/input.c/.h` | read the Left / Right / Up arrow keys straight from the keyboard matrix |
| `Makefile` | regenerate graphics, build, make the disk image |

## 4. How it works

**The frame loop** (`main.c`). Every frame: wait for the 60 Hz vertical sync, scan the keyboard
once, then for each entity in the list, in order: `update(e)` then `draw(e)`. main() does not know
what an entity is or what state it is in. Each entity keeps its own state, so each can be at a
different point of a different animation, and they all advance one frame together.

**An entity** (`entity.h`) is a struct whose first member is an `Entity` (two function pointers)
followed by its own state (see `Snowy` in `snowy.h`). `update` changes the state (read keys, move,
step the animation); `draw` puts the entity on the screen the way its state says. Snowy's `draw`
is one line: `sprite_draw(&s->spr, picture)` (see below).

**Animations** (`anim.h`) are data: a list of `AnimStep { picture facing right, picture facing
left, frames }`. Each step lasts its own number of frames, so a jump can speed up and slow down.
An `Anim` can loop (walking) or play once and hold its last picture (`done` is set when it finishes;
good for a jump). The entity calls `animator_tick()` once per frame and `animator_picture()` to
ask what to draw. Nothing ever waits for an animation to finish.

**Walk cycle** (`walk_steps` in `snowy.c`): walk 1, stand, walk 2, stand, 8 frames each (`FRAMES_PER_ANIM`).
That is your stand, walk 1, stand, walk 2 entered at walk 1, so the legs move the moment a key is
pressed. To try a different flow, reorder the steps or change their frame counts. Letting go of the
key, or hitting an edge, switches to the idle animation.

**Adding an entity** (steps are also in `entity.h`): make a struct with an `Entity` first and
your own state after it; write its `update` and `draw`; set the two pointers in an `init`
function; add it to the list in `main.c`. `patrol.c` is a complete small example.

**Platforms and repainting** (`level.c`, `sprite.c`, `gfx.c`).
* The background is a grid of cells the size of the platform tile: 16 x 12 pixels, so 20 columns and 16 rows
  (320 / 16 and 192 / 12 both come out even). `level.c` holds the map as text: `#` is a platform tile, `.` is empty,
  one string per row (20 characters). Edit it and rebuild.
* **Platforms every third row** (rows 15 = the floor, 12, 9, 6 and 3). A character is 24 pixels tall, two rows, and
  stands on a platform's top edge. A platform is one row thick, so a platform three rows above another sits directly
  on the head of a bear standing on the lower one, with no pixels wasted. A platform closer than that would overlap
  a standing bear.
* **The tile size sets everything.** `TILE_W_PX` and `TILE_H` come from the tile picture, and the floor position
  (`FLOOR_Y` = 180) and where characters stand (`STANDING_Y` = 156) follow from them. The map in `level.c` is written
  for 16x12 tiles; the build stops with a message for any other size. (Columns are found with a shift by 4, since
  16 is a power of two; rows need a small lookup table, since 12 is not.)
* A `Sprite` remembers where it wants to be and what is on the screen. `sprite_draw`:
  - if nothing changed, does nothing;
  - otherwise repaints the background where the old picture was and the new one will not be (a thin
    strip for a sideways step, the whole old rectangle for bigger moves), then copies the new picture.
* The repaint (`level_restore`) comes from the map: background colour, then the parts of platform tiles
  inside the rectangle. So tiles a sprite uncovers reappear, and no copy of the background is kept in memory.
* **No transparency yet.** Pictures are opaque rectangles: palette index 0 shows as the background colour,
  so a sprite in front of a platform tile would show a background-coloured box around it. With the
  layout above this cannot happen while walking. (A transparent blit was tried and removed for now;
  see the next steps.)

**Jumping** (`snowy.c`). Tap the Up arrow on the floor (while standing or walking) and Snowy jumps. Holding Up
gives one jump, not a bounce: a new key press is needed for the next one.
* The jump is an `Anim` of 8 steps that plays once, following the picture sequence **2 3 5 6 6 3 2** and a final 2 for
  the touch-down. Each step has its own **duration** and its own **lift** (pixels above the floor), so the jump
  speeds up and slows down:

  | step | picture | frames | lift |
  |---|---|---|---|
  | 1 push off | snowy2 | 2 | 8 |
  | 2 | snowy3 | 3 | 22 |
  | 3 | snowy5 | 5 | 36 |
  | 4 the top | snowy6 | 10 | 44 |
  | 5 | snowy6 | 5 | 36 |
  | 6 | snowy3 | 3 | 22 |
  | 7 | snowy2 | 2 | 8 |
  | 8 touch-down | snowy2 | 2 | 0 |

  The whole jump is 32 frames (a bit over half a second). Edit `jump_steps` in `snowy.c` to change the feel; the
  frames and lifts are my first guess, not a design.
* **Height:** the lowest platform's top edge is 36 pixels above the floor (three 12-pixel rows). The jump peaks 44
  pixels up, so his feet are 8 pixels above that edge at the top, high enough to come down on it. Nothing makes him
  land there yet: he always comes back to the floor.
* **Steering in the air:** Left and Right still work while he is up, at walking speed, so he can jump straight up
  (no key), or diagonally (a direction key held), including walking-into-a-jump, which carries on in the same
  direction. Let go in mid-air and he goes straight up or down again. He faces the way the held key points, even
  in the air. At a screen edge he just stops moving sideways. Over a full jump a held direction key moves him
  32 pixels.
* `Sprite` already handles vertical movement, so the screen is repainted correctly as he rises and falls.
* **Not done yet:** nothing blocks him, so he can jump into a platform above him, and he cannot land on a
  platform. While he overlaps a platform tile, the opaque picture shows a background-coloured box (no
  transparency yet).

**Self-erasing pictures (`TRAIL_PX`, off by default).** Erasing the strip a sideways step leaves behind costs about a
third of a step frame. If your pictures carry their own empty column, that erase is not needed. Nothing in the
generated data is changed; the column is part of your PNGs.
* **What the pictures need:** every frame of every sprite group (Snowy's, the imp's), drawn facing right, has its
  leftmost 2 pixels (one byte) empty/transparent, so a frame is 14 pixels wide instead of 12 and the body sits in
  the right 12. The converter mirrors each frame for the left-facing copy, so those get the empty column on their
  right edge automatically. All frames of a group must have the column, including standing and the jump pictures.
* **Turning it on:** set `TRAIL_PX := 2` in the Makefile and run `make`. Every build then prints a read-only
  "trail check" listing any picture whose leftmost 2 columns are not empty; leave `TRAIL_PX` at 0 until the list
  is empty, because pictures without the column would leave trails. Your PNGs and the generated data are never
  written to.
* **When a step needs no erase:** only a step of exactly `TRAIL_PX` pixels, sideways, in the direction the sprite
  faces, with the same facing as the previous frame, and with no platform tile in the area. The picture's empty
  column then covers the one thing a step uncovers, so the sprite is simply drawn.
* **Everything else still erases, so it cannot leave traces:** any vertical movement (every jump step), a sprite
  that turns round while moving (its old trailing edge was its body, not background), a step of any other size,
  and anything near a platform tile (the empty column would paint over the tile).
* **Side effects:** the picture's x position is its left edge, including the empty column, so the body sits
  2 pixels in from x when facing right and flush to x when facing left, and a sprite's maximum x is 2 pixels lower
  (the picture is wider). With `TRAIL_PX` at 0 nothing changes.

**Facing and mirroring:** the converter makes a mirrored copy of every Snowy picture
(`..._left_pixels`). All Snowy pictures are padded to the largest (12x24), feet aligned at the bottom.
`snowy2.png` is 12x23, so it gets one transparent row on top.

**The palette** (`assets/palette.png`). The screen shows 16 colours at a time. Draw them in
`palette.png`, 8x2 pixels, in reading order (left to right, top to bottom): slot 0 is the
transparent/background slot (it shows as the dark blue `--bg` colour); slots 1 to 15 are your colours.
`png2gfx.py` maps every pixel of every picture to the **nearest** of those colours, so no picture can
use a colour outside the palette, and it prints the mapping when it runs. The CoCo 3 can only show 4
brightness levels per colour channel, so each palette colour is also rounded to the nearest of those
(for example `FFA0A0` shows as `FFAAAA`); the converter prints the resulting value for each slot and warns
if two slots would look identical on screen. Change a colour by editing `palette.png` and running `make`.

**Colour check.** Every time the graphics are regenerated, `png2gfx.py` prints a "colour check" listing any pixel
colour that is not one of the screen's levels (each channel must be 00, 55, AA or FF) or is not one of the palette
slots, with the picture, the colour, how many pixels, and where it will be shown instead. Your pictures are only
read and never changed; fix them in your editor and run `make` again until the list is empty.

**The imp** (`patrol.c`). Its pictures are the `imp` group in the Makefile's `GFX_SPECS`
(`imp2/3/4.png` = stand, walk 1, walk 2). The converter makes `imp_stand_pixels`, `imp_walk1_pixels`,
`imp_walk2_pixels`, the mirrored `..._left_pixels`, and `IMP_W_BYTES` / `IMP_H`. `patrol.c` lists them
in its own walk-cycle table. To point an NPC at other artwork: add a group to `GFX_SPECS`, then use its
`<group>_<frame>_pixels` names and `<GROUP>_W_BYTES` / `<GROUP>_H` in the NPC's source file.

**Limitation:** two sprites must not overlap each other: each one repaints the background under
itself, which would damage the other. (Platforms are fine.) A draw order for overlapping sprites
comes later.

## 5. Screen memory and speed

* The screen is 160 bytes/row x 192 rows = 30720 bytes at physical `$60000` (GIME `$FF9D/$FF9E` =
  `$C0/$00`, i.e. address / 8): four 8K MMU blocks, `$30`-`$33`.
* The CPU only sees 64K. To write the screen, `gfx.c` points MMU slots 4, 5 and 6 (CPU `$8000-$DFFF`)
  at three consecutive blocks, giving a 24K window onto the screen, then puts Basic's mapping back.
  Code (`$2800`) and stack (below `$8000`) are in other slots and never move.
* **The expensive part is working out where a screen byte is** (`y * 160 + x / 2`, which block,
  where inside it): the 6809 has no 16-bit multiply, so CMOC calls a subroutine. `gfx_blit` and
  `gfx_fill` do that **once per call** and then move one row down by adding 160. (Before, they did it
  for every row and re-mapped the MMU for every row, roughly half of the time spent.)
* Interrupts are masked (`orcc #$50`) so Basic's handlers don't run while the window is remapped.
  No Basic keyboard/timer; use the emulator's reset to leave.
* `GFX_HIGH_SPEED` (`config.h`) runs the CPU at 1.79 MHz instead of 0.89 MHz by writing `$FFD9`.
* Two pixels per byte, high nibble = left pixel. Palette index 0 is the background (dark blue).
  The border register takes a colour value rather than a palette index; it is set to black.

## 6. Next steps

1. Platforms and the jump: landing on a platform, being stopped by one overhead, jumping while walking
   (the jump is straight up for now). `level_has_tile()` is there for collision tests.
2. Transparency, needed whenever a character overlaps a platform in mid-jump. The first attempt (skip
   index-0 pixels while copying) was too slow in C, and because the background was repainted on the visible
   screen before the sprite was drawn, it flickered. Likely fixes: draw each changed region into a small RAM
   buffer (background, tile parts, sprite) and copy it to the screen in one go; only mask the rows that
   overlap tiles; and/or write the masked row loop in assembly (about 30 cycles per byte instead of 40 to
   120 in CMOC's C).
3. Double buffering (page flipping): draw on a hidden page, then point `$FF9D/$FF9E` at it. Two 30 KB
   pages fit in the free blocks `$30`-`$37` (at `$60000` and `$68000`). This also removes flicker.
4. Draw order for overlapping sprites, other tile types (more characters in the map), scrolling.
