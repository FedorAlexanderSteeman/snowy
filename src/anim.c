#include "anim.h"

void animator_play(Animator *a, const AnimStep *steps, unsigned char count, unsigned char loop)
{
    if (a->steps == steps)
        return;                         /* already playing it: don't restart */
    a->steps = steps;
    a->count = count;
    a->loop = loop;
    a->index = 0;
    a->timer = 0;
    a->done = 0;
}

void animator_tick(Animator *a)
{
    /* Has the current step been on screen for its full duration? */
    if (a->timer >= a->steps[a->index].frames) {
        if (a->index + 1 < a->count) {
            ++a->index;                 /* next step */
            a->timer = 0;
        } else if (a->loop) {
            a->index = 0;               /* back to the start */
            a->timer = 0;
        } else {
            a->done = 1;                /* played once: hold the last picture */
            return;
        }
    }
    ++a->timer;                         /* this frame counts towards the (new) current step */
}

unsigned char animator_pic(const Animator *a, unsigned char facing_left)
{
    return a->steps[a->index].pic + facing_left;
}

unsigned char animator_lift(const Animator *a)
{
    return a->steps[a->index].lift;
}
