#!/usr/bin/env python3
"""
png2gfx.py - convert PNGs into C data for a CoCo 3 16-colour (4bpp) screen.

All images share ONE 16-entry palette, because the screen has only one.

Image specs (listed after the options):

    tile=assets/platform1.png               a plain image, converted as it is
    snowy:stand=assets/snowy2.png           one frame of a sprite GROUP ("snowy")
    snowy:walk1=assets/snowy3.png

All frames in a group are padded to one common size (the largest frame; smaller ones are
bottom-aligned so the feet stay put) and each also gets a mirrored copy named <frame>_left.

Output: <out>.h and <out>.c
    plain image   tile_pixels,                 TILE_W_PX, TILE_W_BYTES, TILE_H
    group frame   snowy_stand_pixels,          SNOWY_W_PX, SNOWY_W_BYTES, SNOWY_H  (group-wide)
                  snowy_stand_left_pixels

Colours
* The GIME palette has 4 levels per colour channel (6 bits), so each RGB value is rounded to the
  nearest of 0, 85, 170, 255. These are RGB-monitor values.
* Palette index 0 = background (--bg). Pixels with alpha < 128 become index 0.
* With --palette FILE.png the 16 screen colours are the ones you drew in that image, in reading
  order (left to right, top to bottom). Slot 0 is the transparent/background slot. Every pixel of
  every picture is then mapped to the NEAREST of the other 15 colours, so all pictures are
  restricted to that one palette. The mapping is printed so you can check it.
* Without --palette, every other distinct colour gets the next free index, in the order the
  images are listed.
* --map RRGGBB=RRGGBB replaces one source colour by another before rounding (useful when two
  slightly different greys in your art would otherwise round to different palette entries).
* Pixels are packed two per byte, left pixel in the high nibble.
* --preview prints every image as ASCII art (index digits; '.' = background).
"""
import argparse
import os
import sys
from collections import Counter, defaultdict
from PIL import Image, ImageOps


def to_gime(r, g, b):
    """8-bit RGB -> 6-bit GIME value:  bit5=R1 bit4=G1 bit3=B1 bit2=R0 bit1=G0 bit0=B0"""
    r2, g2, b2 = (min(3, round(v / 85)) for v in (r, g, b))
    return (((r2 >> 1) << 5) | ((g2 >> 1) << 4) | ((b2 >> 1) << 3) |
            ((r2 & 1) << 2) | ((g2 & 1) << 1) | (b2 & 1))


def hex_rgb(s):
    s = s.lstrip("#")
    return (int(s[0:2], 16), int(s[2:4], 16), int(s[4:6], 16))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True, help="output path without extension")
    ap.add_argument("--bg", default="000055", help="background colour, RRGGBB hex (what palette slot 0 shows on screen)")
    ap.add_argument("--palette", metavar="PNG", help="image holding the 16 palette colours in reading order; slot 0 = transparent")
    ap.add_argument("--map", action="append", default=[], metavar="FROM=TO",
                    help="replace source colour FROM by TO (RRGGBB) before rounding; repeatable")
    ap.add_argument("--trail", type=int, default=0, metavar="PX",
                    help="check (read-only) that the PX leftmost pixel columns of every sprite-group picture are empty")
    ap.add_argument("--preview", action="store_true", help="also print each image as ASCII art")
    ap.add_argument("images", nargs="+", help="[GROUP:]NAME=file.png")
    args = ap.parse_args()

    remap = {}
    for m in args.map:
        a, b = m.split("=", 1)
        remap[hex_rgb(a)] = hex_rgb(b)

    # ---- load everything -------------------------------------------------------------
    originals = []                # (path, image exactly as loaded): only used for the colour check
    plain = []                    # (name, path, image)
    groups = {}                   # group -> list of (frame, path, image), in order
    for spec in args.images:
        left, path = spec.split("=", 1)
        im = Image.open(path).convert("RGBA")
        originals.append((path, im))
        if ":" in left:
            g, n = left.split(":", 1)
            groups.setdefault(g, []).append((n, path, im))
        else:
            plain.append((left, path, im))

    # ---- build the list of entries to emit: (symbol, group-or-None, path, image) -----
    entries = []
    group_dims = {}
    for name, path, im in plain:
        if im.size[0] % 2:
            wide = Image.new("RGBA", (im.size[0] + 1, im.size[1]), (0, 0, 0, 0))
            wide.paste(im, (0, 0))
            im = wide
        entries.append((name, None, path, im))
    for g, frames in groups.items():
        W = max(im.size[0] for _, _, im in frames)
        W += W % 2
        H = max(im.size[1] for _, _, im in frames)
        group_dims[g] = (W, H)
        for n, path, im in frames:
            canvas = Image.new("RGBA", (W, H), (0, 0, 0, 0))
            canvas.paste(im, ((W - im.size[0]) // 2, H - im.size[1]))   # centred, bottom-aligned
            if im.size != (W, H):
                print(f"note: {path} is {im.size[0]}x{im.size[1]}; padded to {W}x{H}, feet aligned at the bottom")
            entries.append((f"{g}_{n}", g, path, canvas))
            entries.append((f"{g}_{n}_left", g, path + " (mirrored)", ImageOps.mirror(canvas)))

    # ---- palette ---------------------------------------------------------------------
    fixed = None                  # list of 16 (r, g, b) when --palette is used
    if args.palette:
        pim = Image.open(args.palette).convert("RGBA")
        pw, ph = pim.size
        if pw * ph != 16:
            sys.exit(f"error: {args.palette} must contain exactly 16 pixels (e.g. 8x2); it has {pw * ph}")
        slots = [pim.getpixel((x, y)) for y in range(ph) for x in range(pw)]
        if slots[0][3] >= 128:
            print(f"warning: slot 0 of {args.palette} is not transparent; it is always treated as transparent/background")
        fixed = [(0, 0, 0)] + [p[:3] for p in slots[1:]]
        palette = [to_gime(*hex_rgb(args.bg))] + [to_gime(*p) for p in fixed[1:]]
        seen = {}
        for i, v in enumerate(palette):
            if i in seen.values():
                continue
            twins = [j for j, w in enumerate(palette) if w == v]
            if len(twins) > 1 and twins[0] == i:
                print(f"warning: palette slots {twins} look identical on the screen (GIME ${v:02X})")
            seen[v] = i
    else:
        palette = [to_gime(*hex_rgb(args.bg))]
    index_of = {}                 # dynamic mode: GIME value -> palette index
    nearest = {}                  # fixed mode: source colour -> (index, distance)
    source_of = {}                # palette index -> set of source colours that landed there

    def map_colour(rgb):
        """Palette index for an opaque source colour."""
        if fixed is not None:
            if rgb not in nearest:
                best = min(range(1, 16), key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, fixed[i])))
                dist = sum((a - b) ** 2 for a, b in zip(rgb, fixed[best])) ** 0.5
                nearest[rgb] = (best, dist)
            return nearest[rgb][0]
        v = to_gime(*rgb)
        if v not in index_of:
            if len(palette) >= 16:
                sys.exit("error: more than 15 colours + background after rounding")
            index_of[v] = len(palette)
            palette.append(v)
        return index_of[v]

    # ---- quantise --------------------------------------------------------------------
    converted = []                # (symbol, group, path, w, h, packed bytes, indices)
    for sym, g, path, im in entries:
        w, h = im.size
        pix = []
        for y in range(h):
            for x in range(w):
                r, gr, b, a = im.getpixel((x, y))
                if a < 128:
                    pix.append(0)
                    continue
                r, gr, b = remap.get((r, gr, b), (r, gr, b))
                idx = map_colour((r, gr, b))
                source_of.setdefault(idx, set()).add((r, gr, b))
                pix.append(idx)
        data = [(pix[y * w + x] << 4) | pix[y * w + x + 1] for y in range(h) for x in range(0, w, 2)]
        converted.append((sym, g, path, w, h, data, pix))

    # ---- write C ---------------------------------------------------------------------
    stem = os.path.basename(args.out)
    guard = stem.upper()
    pal16 = palette + [0] * (16 - len(palette))

    with open(args.out + ".h", "w", newline="\n") as f:
        f.write("/* GENERATED by tools/png2gfx.py - do not edit */\n")
        f.write(f"#ifndef {guard}_H\n#define {guard}_H\n\n")
        f.write("extern const unsigned char game_palette[16];   /* index 0 = background */\n\n")
        for g, (W, H) in group_dims.items():
            G = g.upper()
            f.write(f"/* sprite group '{g}': every frame is the same size */\n")
            f.write(f"#define {G}_W_PX     {W}\n#define {G}_W_BYTES  {W // 2}\n#define {G}_H        {H}\n\n")
        for sym, g, path, w, h, data, _ in converted:
            if g is None:
                S = sym.upper()
                f.write(f"/* {path} */\n#define {S}_W_PX     {w}\n#define {S}_W_BYTES  {w // 2}\n#define {S}_H        {h}\n")
            else:
                f.write(f"/* {path} */\n")
            f.write(f"extern const unsigned char {sym}_pixels[{len(data)}];\n\n")
        f.write("#endif\n")

    with open(args.out + ".c", "w", newline="\n") as f:
        f.write("/* GENERATED by tools/png2gfx.py - do not edit */\n")
        f.write(f'#include "{stem}.h"\n\n')
        f.write("const unsigned char game_palette[16] = {\n    " + ", ".join(f"0x{v:02X}" for v in pal16) + "\n};\n\n")
        for sym, g, path, w, h, data, _ in converted:
            wb = w // 2
            f.write(f"const unsigned char {sym}_pixels[{len(data)}] = {{\n")
            for y in range(h):
                row = data[y * wb:(y + 1) * wb]
                f.write("    " + ", ".join(f"0x{v:02X}" for v in row) + ("," if y < h - 1 else "") + "\n")
            f.write("};\n\n")

    # ---- colour check ----------------------------------------------------------------
    # Your pictures are only READ here; nothing below changes them. This lists colours the screen
    # cannot show exactly (a channel not 00, 55, AA or FF), and colours that are not one of the
    # palette slots, and where each ends up.
    levels = {0, 85, 170, 255}
    lines = []
    for path, pim in originals:
        cnt, where, semi = Counter(), defaultdict(list), []
        pw_, ph_ = pim.size
        for y in range(ph_):
            for x in range(pw_):
                r, gr, b, a = pim.getpixel((x, y))
                if 0 < a < 255:
                    semi.append((x, y, a))
                if a >= 128:
                    cnt[(r, gr, b)] += 1
                    where[(r, gr, b)].append((x, y))
        for rgb, n in sorted(cnt.items(), key=lambda kv: -kv[1]):
            off = any(c not in levels for c in rgb)
            slot = None
            if fixed is not None:
                slot = nearest.get(remap.get(rgb, rgb), (None, 0))[0]
                exact = fixed[slot] == rgb if slot is not None else False
            else:
                exact = not off
            if exact:
                continue
            why = "is not one of the screen's colour levels (00/55/AA/FF)" if off else "is not in the palette"
            dest = f" -> shown as slot {slot} ({'%02X%02X%02X' % fixed[slot]})" if slot is not None else ""
            pos = f" at {where[rgb][:3]}" if n <= 3 else ""
            lines.append(f"  {os.path.basename(path)}: {'%02X%02X%02X' % rgb} x{n}{pos} {why}{dest}")
        for x, y, a in semi:
            lines.append(f"  {os.path.basename(path)}: pixel ({x},{y}) is semi-transparent (alpha {a}); "
                         f"{'drawn as a solid pixel' if a >= 128 else 'treated as transparent'}")
    # Trail column check (only with --trail PX): each right-facing picture of a sprite group must keep its
    # leftmost PX columns empty (background), because a sprite stepping sideways then needs no separate
    # erase. The mirrored left-facing copy automatically has them on its right edge. Read-only.
    if args.trail:
        bad = []
        for sym, g, path, w, h, data, pix in converted:
            if g is None or sym.endswith("_left"):
                continue
            filled = [(x, y) for y in range(h) for x in range(args.trail) if pix[y * w + x] != 0]
            if filled:
                bad.append(f"  {os.path.basename(path)}: {len(filled)} non-background pixel(s) in the leftmost "
                           f"{args.trail} columns, first at x={filled[0][0]} y={filled[0][1]} "
                           f"(of the {w}-pixel-wide frame, after any padding)")
        if bad:
            lines.append("TRAIL CHECK: these pictures do not have an empty background column on their left edge, so "
                         "TRAIL_PX must stay 0 until they do:")
            lines += bad
        else:
            lines.append(f"trail check: every sprite picture has {args.trail} empty background pixel columns on its left edge")
    print("colour check (your pictures are not changed):" if lines else "colour check: every colour is an exact palette colour")
    for ln in lines:
        print(ln)

    # ---- report ----------------------------------------------------------------------
    print("palette (index = GIME value <- source colours):")
    for i, v in enumerate(palette):
        src = ", ".join("%02X%02X%02X" % c for c in sorted(source_of.get(i, [])))
        if i == 0:
            label = "  background / transparent"
        elif fixed is not None:
            label = "  = %02X%02X%02X in %s" % (fixed[i] + (os.path.basename(args.palette),)) + (f"   <- {src}" if src else "   (unused)")
        else:
            label = f"  <- {src}"
        print(f"  {i:2d} = ${v:02X}{label}")
    if fixed is not None:
        far = [(rgb, d, i) for rgb, (i, d) in nearest.items() if d > 40]
        for rgb, d, i in sorted(far, key=lambda t: -t[1]):
            print("note: source colour %02X%02X%02X is not in the palette; used the nearest, slot %d (distance %.0f)" % (rgb + (i, d)))
    for sym, g, path, w, h, data, pix in converted:
        if sym.endswith("_left"):
            continue
        print(f"{sym}: {w}x{h}")
        if not args.preview:
            continue
        for y in range(h):
            print("  " + "".join("." if pix[y * w + x] == 0 else format(pix[y * w + x], "X") for x in range(w)))


if __name__ == "__main__":
    main()
