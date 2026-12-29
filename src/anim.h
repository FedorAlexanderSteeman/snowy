/*
 * anim.h - animations as data, and a small "player" that keeps track of where an entity is in one.
 *
 * An animation is a list of steps. Each step names the picture to show and HOW MANY FRAMES it stays on
 * screen. Steps may all have different durations, which is how a jump speeds up and slows down.
 *
 *     static const AnimStep my_steps[] = {
 *         { SNOWY_WALK1, 8, 0 },     // picture number, shown for 8 frames, not raised
 *         { SNOWY_STAND, 3, 12 },    // then for 3 frames, raised 12 pixels
 *     };
 *     animator_play(&a, my_steps, 2, 1);      // the 2 steps, looping
 *
 * A picture is named by its NUMBER in the generated gfx_data.h (SNOWY_WALK1 ...): the number of the
 * picture facing right, and that number + 1 is the one facing left. The table holds only small
 * constants, so the compiler stores it as plain data and no start-up code is needed to build it. The
 * entity turns the number into an address when it draws (see snowy.c).
 *
 * Each entity owns an Animator. Every frame it calls animator_tick() once; the Animator counts frames
 * and moves on to the next step when the current one has been shown long enough. Nothing ever waits:
 * the entity simply asks animator_pic() which picture to draw right now.
 */
#ifndef ANIM_H
#define ANIM_H

typedef struct {
    unsigned char pic;            /* number of the picture facing right (+1 = facing left) */
    unsigned char frames;         /* how many frames this step lasts, 1..255 */
    unsigned char lift;           /* pixels the entity is raised above its normal standing place during
                                     this step (a jump); 0 for anything that is not a jump */
} AnimStep;

typedef struct {
    const AnimStep *steps;        /* the animation being played (0 = none yet) */
    unsigned char count;          /* number of steps */
    unsigned char loop;           /* 1 = start over after the last step; 0 = play once, then hold the last picture */
    unsigned char index;          /* which step we are on */
    unsigned char timer;          /* frames spent on this step so far */
    unsigned char done;           /* set when a non-looping animation has finished */
} Animator;

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* Start playing an animation from its first step. Does nothing if it is already the one playing,
   so it is safe to call every frame. */
void animator_play(Animator *a, const AnimStep *steps, unsigned char count, unsigned char loop);

/* Advance by one frame. Call exactly once per frame. */
void animator_tick(Animator *a);

/* Number of the picture to draw right now: the step's picture, +1 if facing left. */
unsigned char animator_pic(const Animator *a, unsigned char facing_left);

/* How many pixels the current step raises the entity (0 for anything that is not a jump). */
unsigned char animator_lift(const Animator *a);

#endif
