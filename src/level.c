#include "level.h"

/* ---- Looking up cells ---------------------------------------------------------------------------
   Tiles are 16 pixels wide, so the column of a screen pixel is found by shifting x right by 4. Their
   height is 12, and dividing by 12 on a 6809 is slow, so level_draw() fills in a table that says which
   tile row each screen line belongs to, and everything else just looks the answer up. */
#if TILE_W_PX != 16
#error level.c assumes tiles 16 pixels wide
#endif
#define COL_SHIFT   4

static unsigned char row_of_y[SCREEN_H];

/* ---- The map ----------------------------------------------------------------------------------
   One string per row of tiles, top row first, exactly 20 characters each. '#' = platform tile,
   '.' = empty. Column c covers x = c * 16 .. c * 16 + 15 and row r covers y = r * 12 .. r * 12 + 11.

   Characters are 24 pixels tall (two rows) and stand on top of a platform, and a platform is 12 pixels
   thick (one row). So a platform placed 3 rows above another sits directly on the head of a character
   standing on the lower one, with no pixels wasted. Hence platforms are every third row: 15 (the
   floor), 12, 9, 6 and 3. A platform in a row closer than that would overlap a standing character.
       row 15  y = 180  floor         characters on the floor occupy rows 13-14 (y 156..179)
       row 12  y = 144                characters on it occupy rows 10-11 (y 120..143)
       row  9  y = 108                ... rows 7-8
       row  6  y =  72                ... rows 4-5
       row  3  y =  36                ... rows 1-2

   The map is written for a 16 x 12 tile. Any other tile size stops the build, because the map would
   no longer fit. */
#if TILE_H != 12
#error level.c has a map for 16 x 12 tiles only: edit the map (and the notes above) for another height
#endif
static const char *const level_rows[LEVEL_ROWS] = {
    "....................",   /* row  0, y =   0 */
    "....................",   /* row  1, y =  12 */
    "....................",   /* row  2, y =  24 */
    ".......######.......",   /* row  3, y =  36 */
    "....................",   /* row  4, y =  48 */
    "....................",   /* row  5, y =  60 */
    ".###............####",   /* row  6, y =  72 */
    "....................",   /* row  7, y =  84 */
    "....................",   /* row  8, y =  96 */
    ".......#####........",   /* row  9, y = 108 */
    "....................",   /* row 10, y = 120 */
    "....................",   /* row 11, y = 132 */
    "..####.........####.",   /* row 12, y = 144 */
    "....................",   /* row 13, y = 156 */
    "....................",   /* row 14, y = 168 */
    "####################"    /* row 15, y = 180 : the floor */
};

unsigned int level_step_x(unsigned int x, unsigned char facing_left)
{
    if (facing_left)
        return (x > WALK_MIN_X + STEP_PX) ? (unsigned int)(x - STEP_PX) : (unsigned int)WALK_MIN_X;
    return (x + STEP_PX < WALK_MAX_X) ? (unsigned int)(x + STEP_PX) : (unsigned int)WALK_MAX_X;
}

unsigned char level_has_tile(unsigned char col, unsigned char row)
{
    return level_rows[row][col] == '#';
}

void level_draw(void)
{
    unsigned char c, r, run;
    unsigned int y;
    const char *row;

    /* Build the table that says which tile row each screen line belongs to: count up, moving to the
       next row after every TILE_H lines. */
    r = 0; run = 0;
    for (y = 0; y < SCREEN_H; ++y) {
        row_of_y[y] = r;
        if (++run == TILE_H) { run = 0; ++r; }
    }

    /* Draw every tile in the map. */
    for (r = 0; r < LEVEL_ROWS; ++r) {
        row = level_rows[r];
        for (c = 0; c < LEVEL_COLS; ++c)
            if (row[c] == '#')
                gfx_blit((unsigned int)c << COL_SHIFT, (unsigned int)r * TILE_H,
                         tile_pixels, TILE_W_BYTES, TILE_H);
    }
}

/* The range of cells (columns c0..c1, rows r0..r1) that a rectangle touches. (Needs the row table
   built by level_draw().) */
#define CELL_RANGE(x, y, w_bytes, h) \
    c0 = (unsigned char)((x) >> COL_SHIFT); \
    c1 = (unsigned char)(((x) + ((unsigned int)(w_bytes) << 1) - 1) >> COL_SHIFT); \
    r0 = row_of_y[(y)]; \
    r1 = row_of_y[(y) + (h) - 1]

unsigned char level_touches_tiles(unsigned int x, unsigned int y,
                                  unsigned char w_bytes, unsigned char h)
{
    unsigned char c, r, c0, c1, r0, r1;

    CELL_RANGE(x, y, w_bytes, h);
    for (r = r0; r <= r1; ++r)
        for (c = c0; c <= c1; ++c)
            if (level_rows[r][c] == '#')
                return 1;
    return 0;
}

void level_restore(unsigned int x, unsigned int y, unsigned char w_bytes, unsigned char h)
{
    unsigned char c, r, c0, c1, r0, r1;
    unsigned int x_end = x + ((unsigned int)w_bytes << 1);      /* just past the right edge, in pixels */
    unsigned int y_end = y + h;                                 /* just past the bottom edge */
    unsigned int tx, ty;                                        /* the current tile's top-left corner */
    unsigned int ix0, ix1, iy0, iy1;                            /* the part of the tile inside the rectangle */
    const char *row;

    /* 1. Background colour over the whole rectangle. */
    gfx_fill(x, y, w_bytes, h, GFX_BACKGROUND);

    /* 2. Then the part of each tile that falls inside it. */
    CELL_RANGE(x, y, w_bytes, h);
    for (r = r0; r <= r1; ++r) {
        row = level_rows[r];
        ty = (unsigned int)r * TILE_H;
        for (c = c0; c <= c1; ++c) {
            if (row[c] != '#')
                continue;
            tx = (unsigned int)c << COL_SHIFT;

            /* Overlap of tile and rectangle. All values are even, so whole bytes are copied. */
            ix0 = (x > tx) ? x : tx;
            ix1 = (x_end < tx + TILE_W_PX) ? x_end : tx + TILE_W_PX;
            iy0 = (y > ty) ? y : ty;
            iy1 = (y_end < ty + TILE_H) ? y_end : ty + TILE_H;

            /* Copy just that piece: start at (ix0 - tx) / 2 bytes into row (iy0 - ty) of the tile
               picture. The tile's rows are TILE_W_BYTES apart. */
            gfx_blit_rect(ix0, iy0,
                          tile_pixels + (iy0 - ty) * TILE_W_BYTES + ((ix0 - tx) >> 1),
                          TILE_W_BYTES,
                          (unsigned char)((ix1 - ix0) >> 1), (unsigned char)(iy1 - iy0));
        }
    }
}
