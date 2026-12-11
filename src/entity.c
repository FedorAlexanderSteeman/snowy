#include "entity.h"
#include "gfx.h"

#define BACKGROUND 0x00     /* two pixels of palette index 0 */

void entity_init(Entity *e, unsigned int x, unsigned int y,
                 unsigned char w_bytes, unsigned char h,
                 const Anim *anim, void (*update)(Entity *e))
{
    e->x = x;
    e->y = y;
    e->facing_left = 0;
    e->anim = anim;
    e->anim_index = 0;
    e->anim_timer = 0;
    e->step_timer = 0;
    e->update = update;
    e->w_bytes = w_bytes;
    e->h = h;
    e->drawn_x = x;
    e->drawn_y = y;
    e->drawn = 0;
}

void entity_play(Entity *e, const Anim *anim)
{
    if (e->anim == anim)
        return;
    e->anim = anim;
    e->anim_index = 0;
    e->anim_timer = 0;
}

/* Each step is shown for its 'frames' frames, then we move on to the next, looping. */
void entity_animate(Entity *e)
{
    if (e->anim_timer >= e->anim->steps[e->anim_index].frames) {
        e->anim_timer = 0;
        ++e->anim_index;
        if (e->anim_index >= e->anim->count)
            e->anim_index = 0;
    }
    ++e->anim_timer;
}

void entities_update(Entity *list, unsigned char n)
{
    unsigned char i;
    for (i = 0; i < n; ++i)
        if (list[i].update)
            list[i].update(&list[i]);
}

/* The picture this entity should be showing right now. */
static const unsigned char *current_picture(const Entity *e)
{
    const AnimStep *s = &e->anim->steps[e->anim_index];
    return e->facing_left ? s->left : s->right;
}

/*
 * Erase the part of the old picture that the new picture will not cover.
 * Moving sideways by less than the picture width leaves just a narrow strip; anything else
 * (vertical or big moves) rubs out the whole old rectangle.
 */
static void erase_uncovered(const Entity *e)
{
    unsigned int w_px = (unsigned int)e->w_bytes << 1;
    unsigned int dx;

    if (e->x == e->drawn_x && e->y == e->drawn_y)
        return;                                         /* same place: the new picture covers it all */

    if (e->y == e->drawn_y) {
        if (e->x > e->drawn_x) {                        /* moved right: old left edge is exposed */
            dx = e->x - e->drawn_x;
            if (dx < w_px) {
                gfx_fill(e->drawn_x, e->drawn_y, (unsigned char)(dx >> 1), e->h, BACKGROUND);
                return;
            }
        } else {                                        /* moved left: old right edge is exposed */
            dx = e->drawn_x - e->x;
            if (dx < w_px) {
                gfx_fill(e->x + w_px, e->drawn_y, (unsigned char)(dx >> 1), e->h, BACKGROUND);
                return;
            }
        }
    }
    gfx_fill(e->drawn_x, e->drawn_y, e->w_bytes, e->h, BACKGROUND);
}

void entities_render(Entity *list, unsigned char n)
{
    unsigned char i;
    Entity *e;
    const unsigned char *pic;

    /* Pass 1: erase, for every entity, before anything is drawn. */
    for (i = 0; i < n; ++i) {
        e = &list[i];
        if (e->drawn)
            erase_uncovered(e);
    }

    /* Pass 2: draw whatever is new or different. */
    for (i = 0; i < n; ++i) {
        e = &list[i];
        pic = current_picture(e);
        if (pic == e->drawn && e->x == e->drawn_x && e->y == e->drawn_y)
            continue;                                   /* already on screen exactly like this */
        gfx_blit(e->x, e->y, pic, e->w_bytes, e->h);
        e->drawn = pic;
        e->drawn_x = e->x;
        e->drawn_y = e->y;
    }
}
