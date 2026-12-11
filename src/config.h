/*
 * config.h - the knobs. Everything you are likely to want to change while experimenting is here.
 * Change a number (or a 0 to a 1), save, and rebuild. Nothing else needs touching.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Build switches (0 = off, 1 = on) ------------------------------------------------------- */

/* Run the CPU at 1.79 MHz instead of 0.89 MHz. Doubles how much work fits in one frame. */
#ifndef GFX_HIGH_SPEED
#define GFX_HIGH_SPEED  1
#endif

/* Add the imp, a second character that patrols back and forth on its own (see patrol.c). */
#ifndef DEMO_PATROL
#define DEMO_PATROL     1
#endif

/* ---- Game tuning -------------------------------------------------------------------------- */

#define STEP_PX         2U      /* pixels moved per step. Must be even (pictures are copied whole bytes) */
#define FRAMES_PER_STEP 2       /* one step every N frames: 2 px every 2 frames = 60 px per second */
#define FRAMES_PER_ANIM 8       /* default number of frames each picture of the walk cycle stays up */

/* The imp (patrol.c) has its own speed knobs, so it can be slower or faster than Snowy.
     walking speed in pixels per second  =  60 * STEP_PX / IMP_FRAMES_PER_STEP
   with STEP_PX = 2:  2 -> 60 px/s,  3 -> 40,  4 -> 30,  5 -> 24,  6 -> 20,  8 -> 15 px/s.
   IMP_FRAMES_PER_ANIM is how many frames each picture of its walk cycle stays on screen; a full
   cycle is four pictures. If it is much shorter than the step time the feet look like they are
   running on the spot, and if it is much longer they look like they are sliding. */
#ifndef IMP_FRAMES_PER_STEP
#define IMP_FRAMES_PER_STEP  2
#endif
#ifndef IMP_FRAMES_PER_ANIM
#define IMP_FRAMES_PER_ANIM  8
#endif

#endif
