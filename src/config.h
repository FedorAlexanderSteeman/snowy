/*
 * config.h - the numbers you are likely to change while experimenting. Change one, save, rebuild.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Snowy ----------------------------------------------------------------------------------- */

#define STEP_PX         2U      /* pixels moved per step. Must be even (pictures are copied whole bytes) */
#define FRAMES_PER_STEP 2       /* one step every N frames: 2 px every 2 frames = 60 px per second */
#define FRAMES_PER_ANIM 8       /* frames each picture of Snowy's walk cycle stays on screen */

/* ---- The imp (patrol.c): its own speed settings, so it can be slower or faster than Snowy ---------
     walking speed in pixels per second  =  60 * STEP_PX / IMP_FRAMES_PER_STEP
   with STEP_PX = 2:  2 -> 60 px/s,  3 -> 40,  4 -> 30,  5 -> 24,  6 -> 20,  8 -> 15 px/s.
   IMP_FRAMES_PER_ANIM is how many frames each picture of its walk cycle stays on screen; a full cycle
   is four pictures. Much shorter than the step time looks like running on the spot, much longer like
   sliding. */
#define IMP_FRAMES_PER_STEP  2
#define IMP_FRAMES_PER_ANIM  8

#endif
