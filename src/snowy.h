/*
 * snowy.h - Snowy, the player's bear.
 *
 * (The include guard is SNOWY_ENTITY_H, not SNOWY_H: gfx_data.h already defines SNOWY_H as the
 * height of Snowy's pictures.)
 */
#ifndef SNOWY_ENTITY_H
#define SNOWY_ENTITY_H

#include "entity.h"
#include "anim.h"
#include "sprite.h"

typedef struct {
    Entity base;                 /* must be first: main() only sees this part */

    /* ---- Snowy's state (changed by update) ---- */
    Sprite spr;                  /* his position (spr.x, spr.y) and what is on the screen */
    unsigned char facing_left;
    Animator anim;               /* where Snowy is in his current animation */
    unsigned char step_timer;    /* frames since his last step */
    unsigned char up_was_down;   /* was the Up arrow held last frame? (a jump needs a fresh key press) */
} Snowy;

/* The animations, public so other bears (patrol.c) can borrow them. */
extern const Anim snowy_anim_idle;
extern const Anim snowy_anim_walk;
extern const Anim snowy_anim_jump;

/* Put Snowy in the middle of the floor, standing still, facing right. */
void snowy_init(Snowy *s);

#endif
