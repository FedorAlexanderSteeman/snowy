/*
 * snowy.c - Snowy: how he looks, how he moves, how he is drawn.
 */
#include "config.h"
#include "level.h"
#include "gfx.h"
#include "gfx_data.h"
#include "input.h"
#include "snowy.h"

/* Walking must move less than a picture's width per step, or sprite_draw() has to rub out the
   whole old picture instead of a thin strip. (It still works, just slower.) */
#if STEP_PX >= SNOWY_W_PX
#error STEP_PX is not smaller than the picture width
#endif

/* ---- Animations -----------------------------------------------------------------------------
   Each step: { picture facing right, picture facing left, frames it stays on screen }. */

/* Standing still: one picture. 255 frames, then it simply loops, so it never visibly changes.
   Each step is { picture facing right, picture facing left, frames, lift }. Lift is how many pixels
   the step raises Snowy above the floor: 0 for everything except the jump. */
static const AnimStep idle_steps[] = {
    { snowy_stand_pixels, snowy_stand_left_pixels, 255, 0 }
};

/* Walking: stand, walk 1, stand, walk 2, looping. This list starts at walk 1 (the cycle
   "stand, walk 1, stand, walk 2" entered one step in) so the legs move the moment a key is
   pressed. To try a different rhythm, change the order or the frame counts. */
static const AnimStep walk_steps[] = {
    { snowy_walk1_pixels, snowy_walk1_left_pixels, FRAMES_PER_ANIM, 0 },
    { snowy_stand_pixels, snowy_stand_left_pixels, FRAMES_PER_ANIM, 0 },
    { snowy_walk2_pixels, snowy_walk2_left_pixels, FRAMES_PER_ANIM, 0 },
    { snowy_stand_pixels, snowy_stand_left_pixels, FRAMES_PER_ANIM, 0 }
};

/* Jumping. The pictures follow the sequence  2 3 5 6 6 3 2  (assets/snowy2.png, snowy3.png, snowy5.png,
   snowy6.png): picture 2 (standing) to push off, 3, 5, then 6 at the top and again coming down, then 3
   and 2 to land, and a final 2 when he touches the floor.
   Each step has its own duration and its own height above the floor ("lift", in pixels). Short steps
   with big height changes make him move fast; long steps with small changes make him hang. So he
   leaves the floor quickly, slows towards the top, hangs there, then speeds up again falling.
   The peak is 44 pixels. A platform's top edge is 36 pixels above the floor (it is one 12 pixel
   tile row thick, three rows above the floor), so at the top of the jump his feet are 8 pixels above a
   platform's top edge and he could come down on it. (Nothing makes him land there yet.)
   Heights above the floor, step by step: 8, 22, 36, 44, 36, 22, 8, 0. The whole jump lasts 32 frames,
   a little over half a second. Change the numbers to change the feel of the jump. */
static const AnimStep jump_steps[] = {
    /* picture facing right,   picture facing left,      frames, lift  */
    { snowy_stand_pixels, snowy_stand_left_pixels,         2,     8 },   /* push off     (snowy2) */
    { snowy_walk1_pixels, snowy_walk1_left_pixels,         3,    22 },   /* rising       (snowy3) */
    { snowy_jump1_pixels, snowy_jump1_left_pixels,         5,    36 },   /* rising       (snowy5) */
    { snowy_jump2_pixels, snowy_jump2_left_pixels,        10,    44 },   /* the top      (snowy6) */
    { snowy_jump2_pixels, snowy_jump2_left_pixels,         5,    36 },   /* falling      (snowy6) */
    { snowy_walk1_pixels, snowy_walk1_left_pixels,         3,    22 },   /* falling      (snowy3) */
    { snowy_stand_pixels, snowy_stand_left_pixels,         2,     8 },   /* nearly down  (snowy2) */
    { snowy_stand_pixels, snowy_stand_left_pixels,         2,     0 }    /* touchdown    (snowy2) */
};

const Anim snowy_anim_idle = { idle_steps, 1, 1 };   /* 1 step, loops */
const Anim snowy_anim_walk = { walk_steps, 4, 1 };   /* 4 steps, loops */
const Anim snowy_anim_jump = { jump_steps, 8, 0 };   /* 8 steps, plays once */

/* ---- update: Snowy decides what to do this frame ---------------------------------------------- */

static void snowy_update(Entity *self)
{
    Snowy *s = (Snowy *)self;          /* the Entity part is the start of the whole Snowy */
    unsigned char walking = 0;
    unsigned char jump_pressed = (input.up && !s->up_was_down);   /* the Up key went down this frame */

    s->up_was_down = input.up;

    /* Face the way the (single) held key points, on the floor or in the air, even if an edge
       stops him from moving. */
    if (input.left && !input.right)
        s->facing_left = 1;
    else if (input.right && !input.left)
        s->facing_left = 0;

    /* ---- Up on the floor starts a jump (even while walking, which keeps going in the air). ---- */
    if (jump_pressed && s->anim.anim != &snowy_anim_jump)
        animator_play(&s->anim, &snowy_anim_jump);

    /* ---- In the air. ---- */
    if (s->anim.anim == &snowy_anim_jump) {
        /* He can still steer: while a direction key is held he keeps moving sideways at walking speed,
           so he can jump straight up or diagonally. Let go and he goes straight up and down. */
        if ((input.left && !input.right && s->spr.x > WALK_MIN_X) ||
            (input.right && !input.left && s->spr.x < WALK_MAX_X)) {
            if (++s->step_timer >= FRAMES_PER_STEP) {
                s->step_timer = 0;
                s->spr.x = level_step_x(s->spr.x, s->facing_left);
            }
        } else {
            s->step_timer = 0;
        }

        animator_tick(&s->anim);
        if (s->anim.done) {                        /* the last step has been shown: he has landed */
            animator_play(&s->anim, &snowy_anim_idle);
            s->spr.y = STANDING_Y;
        } else {
            s->spr.y = STANDING_Y - animator_lift(&s->anim);   /* the height this step wants */
        }
        return;
    }

    /* ---- On the floor: walking or standing. ---- */

    /* Walking = exactly one direction key held, and Snowy is not already at that edge. */
    if (input.left && !input.right && s->spr.x > WALK_MIN_X)
        walking = 1;
    else if (input.right && !input.left && s->spr.x < WALK_MAX_X)
        walking = 1;

    if (walking) {
        /* Just started walking? Make the very first step happen right away. */
        if (s->anim.anim != &snowy_anim_walk)
            s->step_timer = FRAMES_PER_STEP - 1;

        animator_play(&s->anim, &snowy_anim_walk);

        /* One step every FRAMES_PER_STEP frames. */
        if (++s->step_timer >= FRAMES_PER_STEP) {
            s->step_timer = 0;
            s->spr.x = level_step_x(s->spr.x, s->facing_left);
        }
    } else {
        /* Idle, or pushing against an edge: stand still. */
        animator_play(&s->anim, &snowy_anim_idle);
        s->step_timer = 0;
    }

    animator_tick(&s->anim);           /* one frame passes in whatever animation is playing */
}

/* ---- draw: put Snowy on the screen the way his state says ------------------------------------- */

static void snowy_draw(Entity *self)
{
    Snowy *s = (Snowy *)self;

    /* The sprite remembers what is on screen and does the least work needed to make it right:
       nothing if nothing changed, and it repaints platform tiles Snowy walks in front of. */
    sprite_draw(&s->spr, animator_picture(&s->anim, s->facing_left), s->facing_left);
}

void snowy_init(Snowy *s)
{
    s->base.update = snowy_update;
    s->base.draw = snowy_draw;

    /* Centred on the floor: x = 154, which is even. */
    sprite_init(&s->spr, (SCREEN_W_PX - SNOWY_W_PX) / 2, STANDING_Y, SNOWY_W_BYTES, SNOWY_H);
    s->facing_left = 0;
    s->anim.anim = 0;                          /* no animation yet ... */
    animator_play(&s->anim, &snowy_anim_idle); /* ... so this starts the idle one */
    s->step_timer = 0;
    s->up_was_down = 0;
}
