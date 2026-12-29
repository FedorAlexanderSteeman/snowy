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
    sprite group  ONE array snowy_pixels holding every picture one after another (frame, its mirror
                  image, next frame, ...), plus SNOWY_W_PX, SNOWY_W_BYTES, SNOWY_H, SNOWY_PIC_BYTES and
                  a picture number per frame: SNOWY_STAND, SNOWY_WALK1, ... (facing right; +1 for the
                  mirrored, left-facing picture). Picture n is at  snowy_pixels + n * SNOWY_PIC_BYTES.

Colours
* The GIME palette has 4 levels per colour channel (6 bits), so each RGB value is rounded to the
  nearest of 0, 85, 170, 255. These are RGB-monitor values.
* Palette index 0 = background (--bg). Pixels with alpha < 128 become index 0.
* --palette FILE.png (required): the 16 screen colours are the ones you drew in that image, in reading
  order (left to right, top to bottom). Slot 0 is the transparent/background slot. Every pixel of
  every picture is mapped to the NEAREST of the other 15 colours, so all pictures are restricted to
  that one palette. The mapping is printed so you can check it.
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
    ap.add_argument("--palette", required=True, metavar="PNG", help="image holding the 16 palette colours in reading order; slot 0 = transparent")
    ap.add_argument("--preview", action="store_true", help="also print each image as ASCII art")
    ap.add_argument("images", nargs="+", help="[GROUP:]NAME=file.png")
    args = ap.parse_args()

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
    pim = Image.open(args.palette).convert("RGBA")
    pw, ph = pim.size
    if pw * ph != 16:
        sys.exit(f"error: {args.palette} must contain exactly 16 pixels (e.g. 8x2); it has {pw * ph}")
    slots = [pim.getpixel((x, y)) for y in range(ph) for x in range(pw)]
    if slots[0][3] >= 128:
        print(f"warning: slot 0 of {args.palette} is not transparent; it is always treated as transparent/background")
    fixed = [(0, 0, 0)] + [p[:3] for p in slots[1:]]
    palette = [to_gime(*hex_rgb(args.bg))] + [to_gime(*p) for p in fixed[1:]]
    for i, v in enumerate(palette):
        twins = [j for j, w in enumerate(palette) if w == v]
        if len(twins) > 1 and twins[0] == i:
            print(f"warning: palette slots {twins} look identical on the screen (GIME ${v:02X})")
    nearest = {}                  # source colour -> (palette index, distance)
    source_of = {}                # palette index -> set of source colours that landed there

    def map_colour(rgb):
        """Palette index of the nearest of palette slots 1..15 for an opaque source colour."""
        if rgb not in nearest:
            best = min(range(1, 16), key=lambda i: sum((a - b) ** 2 for a, b in zip(rgb, fixed[i])))
            nearest[rgb] = (best, sum((a - b) ** 2 for a, b in zip(rgb, fixed[best])) ** 0.5)
        return nearest[rgb][0]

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
                idx = map_colour((r, gr, b))
                source_of.setdefault(idx, set()).add((r, gr, b))
                pix.append(idx)
        data = [(pix[y * w + x] << 4) | pix[y * w + x + 1] for y in range(h) for x in range(0, w, 2)]
        converted.append((sym, g, path, w, h, data, pix))

    # ---- write C ---------------------------------------------------------------------
    stem = os.path.basename(args.out)
    guard = stem.upper()
    pal16 = palette + [0] * (16 - len(palette))

    # All pictures of a sprite group go into ONE array, one after another: frame, its mirror image, next
    # frame, its mirror image... A picture's number is its position in that list, so the right-facing
    # picture of a frame has an even number and the left-facing one is that number + 1. The address of
    # picture n is  <group>_pixels + n * <GROUP>_PIC_BYTES.
    pics = {g: [c for c in converted if c[1] == g] for g in group_dims}
    plain_imgs = [c for c in converted if c[1] is None]

    def label(g, sym):
        n = sym[len(g) + 1:]
        return n[:-5] if n.endswith("_left") else n, n.endswith("_left")

    with open(args.out + ".h", "w", newline="\n") as f:
        f.write("/* GENERATED by tools/png2gfx.py - do not edit */\n")
        f.write(f"#ifndef {guard}_H\n#define {guard}_H\n\n")
        f.write("extern const unsigned char game_palette[16];   /* index 0 = background */\n\n")
        for g, (W, H) in group_dims.items():
            G = g.upper()
            f.write(f"/* sprite group '{g}': every picture is the same size and they sit one after another in {g}_pixels */\n")
            f.write(f"#define {G}_W_PX       {W}\n#define {G}_W_BYTES    {W // 2}\n#define {G}_H          {H}\n")
            f.write(f"#define {G}_PIC_BYTES  {W // 2 * H}    /* bytes in one picture */\n")
            f.write("/* picture numbers (facing right; add 1 for the mirrored, left-facing picture) */\n")
            for k, (sym, _g, path, w, h, data, _) in enumerate(pics[g]):
                name, left = label(g, sym)
                if not left:
                    f.write(f"#define {G}_{name.upper():<8} {k}      /* {os.path.basename(path)} */\n")
            f.write(f"extern const unsigned char {g}_pixels[{len(pics[g]) * (W // 2 * H)}];\n\n")
        for sym, g, path, w, h, data, _ in plain_imgs:
            S = sym.upper()
            f.write(f"/* {path} */\n#define {S}_W_PX     {w}\n#define {S}_W_BYTES  {w // 2}\n#define {S}_H        {h}\n")
            f.write(f"extern const unsigned char {sym}_pixels[{len(data)}];\n\n")
        f.write("#endif\n")

    def write_rows(f, w, h, data):
        wb = w // 2
        for y in range(h):
            row = data[y * wb:(y + 1) * wb]
            f.write("    " + ", ".join(f"0x{v:02X}" for v in row) + ",\n")

    with open(args.out + ".c", "w", newline="\n") as f:
        f.write("/* GENERATED by tools/png2gfx.py - do not edit */\n")
        f.write(f'#include "{stem}.h"\n\n')
        f.write("const unsigned char game_palette[16] = {\n    " + ", ".join(f"0x{v:02X}" for v in pal16) + "\n};\n\n")
        for g, (W, H) in group_dims.items():
            f.write(f"const unsigned char {g}_pixels[{len(pics[g]) * (W // 2 * H)}] = {{\n")
            for k, (sym, _g, path, w, h, data, _) in enumerate(pics[g]):
                name, left = label(g, sym)
                f.write(f"    /* picture {k}: {name}{' (facing left)' if left else ''} */\n")
                write_rows(f, w, h, data)
            f.write("};\n\n")
        for sym, g, path, w, h, data, _ in plain_imgs:
            f.write(f"const unsigned char {sym}_pixels[{len(data)}] = {{\n")
            write_rows(f, w, h, data)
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
            slot = nearest[rgb][0]
            if fixed[slot] == rgb:
                continue
            why = "is not one of the screen's colour levels (00/55/AA/FF)" if off else "is not in the palette"
            dest = f" -> shown as slot {slot} ({'%02X%02X%02X' % fixed[slot]})"
            pos = f" at {where[rgb][:3]}" if n <= 3 else ""
            lines.append(f"  {os.path.basename(path)}: {'%02X%02X%02X' % rgb} x{n}{pos} {why}{dest}")
        for x, y, a in semi:
            lines.append(f"  {os.path.basename(path)}: pixel ({x},{y}) is semi-transparent (alpha {a}); "
                         f"{'drawn as a solid pixel' if a >= 128 else 'treated as transparent'}")
    print("colour check (your pictures are not changed):" if lines else "colour check: every colour is an exact palette colour")
    for ln in lines:
        print(ln)

    # ---- report ----------------------------------------------------------------------
    print("palette (index = GIME value <- source colours):")
    for i, v in enumerate(palette):
        src = ", ".join("%02X%02X%02X" % c for c in sorted(source_of.get(i, [])))
        if i == 0:
            label = "  background / transparent"
        else:
            label = "  = %02X%02X%02X in %s" % (fixed[i] + (os.path.basename(args.palette),)) + (f"   <- {src}" if src else "   (unused)")
        print(f"  {i:2d} = ${v:02X}{label}")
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
