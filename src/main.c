/*
 * Snowy - Step 4: walk cycle. Left / Right arrows walk Snowy along the floor; his feet
 * animate while he moves, he faces the way he walks, and he stands still when idle.
 */
#include "gfx.h"
#include "gfx_data.h"
#include "input.h"

#define FLOOR_Y   (SCREEN_H - TILE_H)         /* top of the floor: y = 176 */
#define SNOWY_Y   (FLOOR_Y - SNOWY_H)         /* feet on the floor: y = 152 */

/* Movement */
#define STEP_PX         2U    /* pixels per step. Must stay even: images are copied whole bytes */
#define FRAMES_PER_STEP 2     /* one step every N frames: 2 px / 2 frames = 60 px per second */
#define MIN_X           0U
#define MAX_X           ((unsigned int)(SCREEN_W_PX - SNOWY_W_PX))   /* 308 */

/* Animation: while walking, show the next picture of the cycle every N frames */
#define FRAMES_PER_ANIM 8
#define CYCLE_LEN       4

#define BACKGROUND      0x00  /* two pixels of palette index 0 */

/* The walk cycle: standing, walk 1, standing, walk 2. Entry 0 is also the idle picture. */
static const unsigned char *const cycle_right[CYCLE_LEN] = {
    snowy_stand_pixels, snowy_walk1_pixels, snowy_stand_pixels, snowy_walk2_pixels
};
static const unsigned char *const cycle_left[CYCLE_LEN] = {
    snowy_stand_left_pixels, snowy_walk1_left_pixels, snowy_stand_left_pixels, snowy_walk2_left_pixels
};

int main(void)
{
    unsigned int x = (SCREEN_W_PX - SNOWY_W_PX) / 2;   /* start centred: 154 */
    unsigned int nx;
    unsigned char facing_left = 0;
    unsigned char left, right, walking, was_walking = 0;
    unsigned char step_timer = 0, anim_timer = 0, anim = 0;
    const unsigned char *shown;     /* the picture currently on screen */
    const unsigned char *wanted;

    gfx_init(game_palette);

    /* 320 / 16 = 20 tiles side by side */
    {
        unsigned int tx;
        for (tx = 0; tx < SCREEN_W_PX; tx += TILE_W_PX)
            gfx_blit(tx, FLOOR_Y, tile_pixels, TILE_W_BYTES, TILE_H);
    }

    shown = cycle_right[0];
    gfx_blit(x, SNOWY_Y, shown, SNOWY_W_BYTES, SNOWY_H);

    for (;;) {
        gfx_wait_vsync();

        left  = input_left();
        right = input_right();

        /* Face the way the (single) held key points, even when blocked by an edge. */
        if (left && !right)
            facing_left = 1;
        else if (right && !left)
            facing_left = 0;

        /* Walking = one direction key held and Snowy is not already at that edge. */
        walking = 0;
        if (left && !right && x > MIN_X)
            walking = 1;
        else if (right && !left && x < MAX_X)
            walking = 1;

        nx = x;
        if (walking) {
            if (!was_walking) {          /* just started: first step and first walk picture now */
                step_timer = FRAMES_PER_STEP - 1;
                anim = 1;
                anim_timer = 0;
            }
            if (++step_timer >= FRAMES_PER_STEP) {
                step_timer = 0;
                if (facing_left)
                    nx = (x > MIN_X + STEP_PX) ? (unsigned int)(x - STEP_PX) : (unsigned int)MIN_X;
                else
                    nx = (x + STEP_PX < MAX_X) ? (unsigned int)(x + STEP_PX) : (unsigned int)MAX_X;
            }
            if (anim_timer >= FRAMES_PER_ANIM) {     /* each picture is shown for FRAMES_PER_ANIM frames */
                anim_timer = 0;
                anim = (anim + 1) & (CYCLE_LEN - 1);
            }
            ++anim_timer;
        } else {                         /* idle or blocked: stand */
            anim = 0;
            anim_timer = 0;
            step_timer = 0;
        }
        was_walking = walking;

        wanted = facing_left ? cycle_left[anim] : cycle_right[anim];
        if (nx == x && wanted == shown)
            continue;                    /* nothing changed on screen */

        /* Draw the new picture over the old one, then clear any strip he just left behind. */
        gfx_blit(nx, SNOWY_Y, wanted, SNOWY_W_BYTES, SNOWY_H);
        if (nx > x)                      /* moved right: the old left edge is exposed */
            gfx_fill(x, SNOWY_Y, (unsigned char)((nx - x) >> 1), SNOWY_H, BACKGROUND);
        else if (nx < x)                 /* moved left: the old right edge is exposed */
            gfx_fill(nx + SNOWY_W_PX, SNOWY_Y, (unsigned char)((x - nx) >> 1), SNOWY_H, BACKGROUND);
        x = nx;
        shown = wanted;
    }
    return 0;
}
