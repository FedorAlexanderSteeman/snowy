/*
 * patrol.c - the imp: an NPC that walks back and forth between two points by itself.
 *
 * Its pictures come from the "imp" group in the Makefile's GFX_SPECS (assets/imp2.png, imp3.png,
 * imp4.png). The converter turns them into imp_stand_pixels, imp_walk1_pixels, imp_walk2_pixels and
 * their mirrored ..._left_pixels copies, plus IMP_W_BYTES / IMP_H for their size (see gfx_data.h).
 * To change which pictures the imp uses, edit the tables below.
 */
#include "config.h"
#include "level.h"
#include "gfx.h"
#include "gfx_data.h"
#include "patrol.h"

#define IMP_Y         (FLOOR_Y - IMP_H)   /* feet on the floor */
#define PATROL_MIN_X  16U                 /* turns around here ... */
#define PATROL_MAX_X  96U                 /* ... and here */

/* The imp's walk cycle: walk 1, stand, walk 2, stand, looping. Each step: { picture facing right,
   picture facing left, frames it stays on screen, lift (0: the imp never jumps) }. */
static const AnimStep imp_walk_steps[] = {
    { imp_walk1_pixels, imp_walk1_left_pixels, IMP_FRAMES_PER_ANIM, 0 },
    { imp_stand_pixels, imp_stand_left_pixels, IMP_FRAMES_PER_ANIM, 0 },
    { imp_walk2_pixels, imp_walk2_left_pixels, IMP_FRAMES_PER_ANIM, 0 },
    { imp_stand_pixels, imp_stand_left_pixels, IMP_FRAMES_PER_ANIM, 0 }
};

static const Anim imp_walk = { imp_walk_steps, 4, 1 };   /* 4 steps, loops */

static void patrol_update(Entity *self)
{
    Patrol *p = (Patrol *)self;

    /* Turn around at either end of the beat. */
    if (p->spr.x <= PATROL_MIN_X)
        p->facing_left = 0;
    else if (p->spr.x >= PATROL_MAX_X)
        p->facing_left = 1;

    /* One step every IMP_FRAMES_PER_STEP frames (config.h), always walking. */
    if (++p->step_timer >= IMP_FRAMES_PER_STEP) {
        p->step_timer = 0;
        p->spr.x = level_step_x(p->spr.x, p->facing_left);
    }
    animator_tick(&p->anim);
}

static void patrol_draw(Entity *self)
{
    Patrol *p = (Patrol *)self;
    sprite_draw(&p->spr, animator_picture(&p->anim, p->facing_left), p->facing_left);
}

void patrol_init(Patrol *p, unsigned int start_x)
{
    p->base.update = patrol_update;
    p->base.draw = patrol_draw;

    sprite_init(&p->spr, start_x, IMP_Y, IMP_W_BYTES, IMP_H);
    p->facing_left = 0;
    p->anim.anim = 0;
    animator_play(&p->anim, &imp_walk);
    p->step_timer = 0;
}
