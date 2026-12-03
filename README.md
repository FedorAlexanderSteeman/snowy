# Snowy (CoCo 3, CMOC) - Step 4

A floor of 16x16 tiles along the bottom of a 320x192, 16-colour screen, with Snowy standing
on it. Dark blue background, black border. **Left / Right arrow keys walk Snowy; he stops at
the screen edges, faces the way he walks, and his feet animate while he moves.** (Click the
emulator first so it has keyboard focus.)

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
make           # build/snowy.bin
make dsk       # build/snowy.dsk  (SNOWY.BIN on a Disk Basic image)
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
| `assets/snowy2.png`, `snowy3.png`, `snowy4.png` | Snowy: standing, walk 1, walk 2 (facing right) |
| `assets/platform_tile1.png` | the floor tile |
| `tools/png2gfx.py` | PNGs -> `src/gfx_data.c/.h` (4 bits per pixel, one shared palette, mirrored copies) |
| `src/gfx.c/.h` | enter 320x192x16 mode, load palette, clear screen, copy an image / fill a rectangle, wait for vsync |
| `src/input.c/.h` | read the Left / Right arrow keys straight from the keyboard matrix |
| `src/main.c` | draws the floor and Snowy, then the movement and animation loop |
| `Makefile` | regenerate graphics, build, make disk image |

## 4. How it works (short)

* Screen RAM is 160 bytes/row x 192 rows = 30720 bytes, placed at physical `$60000`
  (GIME `$FF9D/$FF9E` = `$C0/$00`, i.e. address / 8): four 8K MMU blocks, `$30`-`$33`.
* The CPU only sees 64K, so to write the screen we point MMU slot 4 (`$FFA4`, CPU `$8000-$9FFF`)
  at one block at a time, write, and restore the previous mapping.
* Code (`$2800`) and stack (below `$8000`) are in other slots and never move.
* Interrupts are masked (`orcc #$50`) so Basic's handlers don't run while slot 4 is remapped.
  No Basic keyboard/timer for now; use the emulator's reset to leave.
* Two pixels per byte, high nibble = left pixel. Palette index 0 is the background (dark blue).
  The border register takes a colour value rather than a palette index; it is set to black.
* There is one 16-colour palette for the whole screen, so `png2gfx.py` converts all the images
  together and hands out palette indices as it meets new colours (currently 8 of 16 used).
  Images are copied as-is, so Snowy only looks transparent against a plain background.

* **Keyboard:** to test a key, pull one column low by writing `$FF02`, then read the rows from
  `$FF00`; a pressed key reads as 0. On the CoCo, Left is column 5 and Right is column 6, both on
  row 3 (bit 3). The Dragon wires them differently, so be careful with tutorials for that machine.
* **Timing:** each pass of the loop waits for the 60 Hz vertical sync (PIA0 `$FF03` bit 7, cleared by
  reading `$FF02`). The wait gives up after about 10 frames, so a missing sync would make the game
  slow instead of hanging it.
* **Movement:** Snowy moves 2 pixels every 2 frames (about 60 px/s). `STEP_PX` and `FRAMES_PER_STEP`
  at the top of `main.c` control that; `STEP_PX` must stay even because images are copied whole bytes.
* **Redrawing:** Snowy is drawn at the new position, then only the 1-byte-wide strip he just left is
  filled with the background colour, instead of clearing and redrawing the whole sprite.

* **Walk cycle:** `cycle_right` / `cycle_left` in `main.c` list the pictures in order: standing,
  walk 1, standing, walk 2. Each is shown for `FRAMES_PER_ANIM` frames (8) while a direction key is held
  and Snowy is not at an edge. Releasing a key, or hitting an edge, returns to the standing picture.
  To try a different flow, reorder the entries or change `FRAMES_PER_ANIM`.
* **Facing left:** the converter makes a mirrored copy of every Snowy picture (`..._left_pixels`).
* **Common size:** all Snowy pictures are padded to the largest one (12x24), feet aligned at the bottom.
  Your `snowy2.png` is 12x23, so it gets one transparent row on top.
* **Greys:** the screen only has 4 brightness levels per colour, and the grey in `snowy3/4` (808080)
  would round to a lighter palette entry than the grey in `snowy2` (686868). `GFX_OPTS` in the
  Makefile has `--map 808080=686868` so they match. The converter prints which source colours end
  up in which palette entry; add `--preview` to also see the pictures as text.

## 5. Next steps

1. Jump and gravity.
2. Real transparency (skip index-0 nibbles) and odd x positions.
3. Double buffering.
