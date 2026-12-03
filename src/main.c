/*
 * Snowy - Step 3: walk Snowy left and right along the floor with the arrow keys.
 */
#include "gfx.h"
#include "gfx_data.h"
#include "input.h"

#define FLOOR_Y   (SCREEN_H - TILE_H)         /* top of the floor: y = 176 */
#define SNOWY_Y   (FLOOR_Y - SNOWY_H)         /* feet on the floor: y = 152 */

#define STEP_PX         2U    /* pixels per step. Must stay even: images are copied whole bytes */
#define FRAMES_PER_STEP 2     /* one step every N frames: 2 px / 2 frames = 60 px per second */
#define MIN_X           0U
#define MAX_X           ((unsigned int)(SCREEN_W_PX - SNOWY_W_PX))   /* 308: right edge of Snowy at the screen edge */

#define BACKGROUND      0x00  /* two pixels of palette index 0 */

/* Where does Snowy go next? Stops at the edges; both keys at once cancel out. */
static unsigned int next_x(unsigned int x, unsigned char left, unsigned char right)
{
    if (left && !right)
        return (x > MIN_X + STEP_PX) ? (unsigned int)(x - STEP_PX) : (unsigned int)MIN_X;
    if (right && !left)
        return (x + STEP_PX < MAX_X) ? (unsigned int)(x + STEP_PX) : (unsigned int)MAX_X;
    return x;
}

int main(void)
{
    unsigned int x = (SCREEN_W_PX - SNOWY_W_PX) / 2;   /* start centred: 154 */
    unsigned int nx;
    unsigned char frame = 0;

    gfx_init(game_palette);

    /* 320 / 16 = 20 tiles side by side */
    {
        unsigned int tx;
        for (tx = 0; tx < SCREEN_W_PX; tx += TILE_W_PX)
            gfx_blit(tx, FLOOR_Y, tile_pixels, TILE_W_BYTES, TILE_H);
    }

    gfx_blit(x, SNOWY_Y, snowy_pixels, SNOWY_W_BYTES, SNOWY_H);

    for (;;) {
        gfx_wait_vsync();
        if (++frame < FRAMES_PER_STEP)
            continue;
        frame = 0;

        nx = next_x(x, input_left(), input_right());
        if (nx == x)
            continue;

        /* Draw Snowy at the new spot, then clear the strip he just left behind. */
        gfx_blit(nx, SNOWY_Y, snowy_pixels, SNOWY_W_BYTES, SNOWY_H);
        if (nx > x)     /* moved right: the old left edge is exposed */
            gfx_fill(x, SNOWY_Y, (unsigned char)((nx - x) >> 1), SNOWY_H, BACKGROUND);
        else            /* moved left: the old right edge is exposed */
            gfx_fill(nx + SNOWY_W_PX, SNOWY_Y, (unsigned char)((x - nx) >> 1), SNOWY_H, BACKGROUND);
        x = nx;
    }
    return 0;
}
