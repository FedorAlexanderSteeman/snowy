#include "anim.h"

void animator_play(Animator *a, const Anim *anim)
{
    if (a->anim == anim)
        return;                         /* already playing it: don't restart */
    a->anim = anim;
    a->index = 0;
    a->timer = 0;
    a->done = 0;
}

void animator_tick(Animator *a)
{
    const AnimStep *step = &a->anim->steps[a->index];

    /* Has the current step been on screen for its full duration? */
    if (a->timer >= step->frames) {
        if (a->index + 1 < a->anim->count) {
            ++a->index;                 /* next step */
            a->timer = 0;
        } else if (a->anim->loop) {
            a->index = 0;               /* back to the start */
            a->timer = 0;
        } else {
            a->done = 1;                /* played once: hold the last picture */
            return;
        }
    }
    ++a->timer;                         /* this frame counts towards the (new) current step */
}

const unsigned char *animator_picture(const Animator *a, unsigned char facing_left)
{
    const AnimStep *step = &a->anim->steps[a->index];
    return facing_left ? step->left : step->right;
}

unsigned char animator_lift(const Animator *a)
{
    return a->anim->steps[a->index].lift;
}
