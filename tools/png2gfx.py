#!/usr/bin/env python3
"""
png2gfx.py - convert PNGs into C data for a CoCo 3 16-colour (4bpp) screen.

All images share ONE 16-entry palette, because the screen has only one.

Image specs (listed after the options):

    tile=assets/platform_tile1.png          a plain image, converted as it is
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
* Every other distinct colour gets the next free index, in the order images are listed.
* --map RRGGBB=RRGGBB replaces one source colour by another before rounding (useful when two
  slightly different greys in your art would otherwise round to different palette entries).
* Pixels are packed two per byte, left pixel in the high nibble.
* --preview prints every image as ASCII art (index digits; '.' = background).
"""
import argparse
import os
import sys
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
    ap.add_argument("--bg", default="000055", help="background colour, RRGGBB hex")
    ap.add_argument("--map", action="append", default=[], metavar="FROM=TO",
                    help="replace source colour FROM by TO (RRGGBB) before rounding; repeatable")
    ap.add_argument("--preview", action="store_true", help="also print each image as ASCII art")
    ap.add_argument("images", nargs="+", help="[GROUP:]NAME=file.png")
    args = ap.parse_args()

    remap = {}
    for m in args.map:
        a, b = m.split("=", 1)
        remap[hex_rgb(a)] = hex_rgb(b)

    # ---- load everything -------------------------------------------------------------
    plain = []                    # (name, path, image)
    groups = {}                   # group -> list of (frame, path, image), in order
    for spec in args.images:
        left, path = spec.split("=", 1)
        im = Image.open(path).convert("RGBA")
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

    # ---- quantise --------------------------------------------------------------------
    palette = [to_gime(*hex_rgb(args.bg))]
    index_of = {}
    source_of = {}                # GIME value -> set of source colours that landed there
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
                v = to_gime(r, gr, b)
                if v not in index_of:
                    if len(palette) >= 16:
                        sys.exit("error: more than 15 colours + background after rounding")
                    index_of[v] = len(palette)
                    palette.append(v)
                source_of.setdefault(v, set()).add((r, gr, b))
                pix.append(index_of[v])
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

    # ---- report ----------------------------------------------------------------------
    print("palette (index = GIME value <- source colours):")
    for i, v in enumerate(palette):
        src = ", ".join("%02X%02X%02X" % c for c in sorted(source_of.get(v, [])))
        print(f"  {i:2d} = ${v:02X}" + ("  background" if i == 0 else f"  <- {src}"))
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
