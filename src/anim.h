/*
 * anim.h - animations as data, and a small "player" that keeps track of where an entity is in one.
 *
 * An Anim is a list of steps. Each step names the picture to show (one for each facing direction)
 * and HOW MANY FRAMES it stays on screen. Steps may all have different durations, which is how a
 * jump can speed up and slow down: give it a handful of steps with different frame counts.
 *
 *     const AnimStep steps[] = {
 *         { pic_right_a, pic_left_a, 8, 0 },   // shown for 8 frames, not raised
 *         { pic_right_b, pic_left_b, 3, 12 },  // then for 3 frames, raised 12 pixels
 *         ...
 *     };
 *     const Anim my_anim = { steps, 2, 1 };    // 2 steps, loops
 *
 * Each entity owns an Animator. Every frame it calls animator_tick() once; the Animator counts
 * frames and moves on to the next step when the current one has been shown long enough. Nothing
 * ever waits: the entity simply asks animator_picture() what to draw right now.
 */
#ifndef ANIM_H
#define ANIM_H

typedef struct {
    const unsigned char *right;   /* picture when facing right */
    const unsigned char *left;    /* picture when facing left  */
    unsigned char frames;         /* how many frames this step lasts, 1..255 */
    unsigned char lift;           /* pixels the entity is raised above its normal standing place during
                                     this step (a jump). 0 for anything that is not a jump. */
} AnimStep;

typedef struct {
    const AnimStep *steps;
    unsigned char count;          /* number of steps */
    unsigned char loop;           /* 1 = start over after the last step; 0 = play once, then hold the last picture */
} Anim;

typedef struct {
    const Anim *anim;             /* the animation being played */
    unsigned char index;          /* which step we are on */
    unsigned char timer;          /* frames spent on this step so far */
    unsigned char done;           /* set when a non-looping animation has finished */
} Animator;

/* Start playing 'anim' from its first step. Does nothing if it is already the one playing,
   so it is safe to call every frame. */
void animator_play(Animator *a, const Anim *anim);

/* Advance by one frame. Call exactly once per frame. */
void animator_tick(Animator *a);

/* How many pixels the current step raises the entity (0 for anything that is not a jump). */
unsigned char animator_lift(const Animator *a);

/* The picture to draw right now, for the given facing direction. */
const unsigned char *animator_picture(const Animator *a, unsigned char facing_left);

#endif
