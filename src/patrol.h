/*
 * patrol.h - an NPC: an imp that walks back and forth between two points by itself.
 * It exists to show how a second entity is added, and that entities animate independently.
 */
#ifndef PATROL_ENTITY_H
#define PATROL_ENTITY_H

#include "entity.h"
#include "anim.h"
#include "sprite.h"

typedef struct {
    Entity base;                 /* must be first */
    Sprite spr;                  /* position and what is on the screen */
    unsigned char facing_left;
    Animator anim;
    unsigned char step_timer;
} Patrol;

/* Start the imp at x = start_x (even), walking right. */
void patrol_init(Patrol *p, unsigned int start_x);

#endif
