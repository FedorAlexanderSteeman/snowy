/*
 * level.h - the playing field: its geometry, and the platforms (tiles) that make up the background.
 *
 * The screen is a grid of cells the size of the platform tile (TILE_W_PX x TILE_H, from the tile
 * picture assets/platform1.png). A cell either holds a platform tile or is empty (plain background
 * colour). The map lives in level.c, drawn as text so it is easy to edit. Characters walk in front
 * of the tiles, so whenever something moves, the background it uncovered has to be repainted from
 * this map ("redrawn on demand").
 *
 * With 16x12 tiles there are 20 columns and 16 rows. A character is 12x24: narrower than one tile
 * and exactly two rows tall.
 */
#ifndef LEVEL_H
#define LEVEL_H

#include "gfx.h"
#include "gfx_data.h"      /* TILE_H, SNOWY_W_PX, SNOWY_H ... (generated from the PNGs) */
#include "config.h"

#if (SCREEN_H % TILE_H) != 0
#error The tile height must divide the screen height (192) exactly
#endif
#if (SCREEN_W_PX % TILE_W_PX) != 0
#error The tile width must divide the screen width (320) exactly
#endif

#define LEVEL_COLS  (SCREEN_W_PX / TILE_W_PX)    /* 20 */
#define LEVEL_ROWS  (SCREEN_H / TILE_H)          /* 16 */

/* The floor is the bottom row of tiles. */
#define FLOOR_Y     (SCREEN_H - TILE_H)                         /* y of the floor's top edge: 180 */

/* Bears stand on the floor: their feet are on its top edge. */
#define STANDING_Y  (FLOOR_Y - SNOWY_H)                         /* y of a bear's top edge: 156 */

/* Left and right limits for a bear's x (its left edge), so it never leaves the screen. */
#define WALK_MIN_X  0U
#define WALK_MAX_X  ((unsigned int)(SCREEN_W_PX - SNOWY_W_PX))  /* 308 */

/* Where does a bear at x end up after taking one step (STEP_PX) in the given direction?
   Stops at the screen edges. */
unsigned int level_step_x(unsigned int x, unsigned char facing_left);

/* Is there a platform tile in this cell? (col 0..LEVEL_COLS-1, row 0..LEVEL_ROWS-1) */
unsigned char level_has_tile(unsigned char col, unsigned char row);

/* Draw the whole background: every tile in the map. Call once, after gfx_init(). */
void level_draw(void);

/* Does any platform tile touch this rectangle? (Same rectangle convention as gfx_blit: x in pixels and
   even, width in bytes, height in rows. It must lie on the screen.) */
unsigned char level_touches_tiles(unsigned int x, unsigned int y,
                                  unsigned char w_bytes, unsigned char h);

/* Repaint the background inside a rectangle (same convention as gfx_blit: x in pixels and even,
   width in bytes, height in rows, on the screen): background colour, then whatever parts of
   platform tiles fall inside it. Used to rub out the part of a moving sprite that it uncovers. */
void level_restore(unsigned int x, unsigned int y, unsigned char w_bytes, unsigned char h);

#endif
