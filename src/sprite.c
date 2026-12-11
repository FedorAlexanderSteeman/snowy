#include "sprite.h"
#include "gfx.h"
#include "level.h"

void sprite_init(Sprite *sp, unsigned int x, unsigned int y, unsigned char w_bytes, unsigned char h)
{
    sp->x = x;
    sp->y = y;
    sp->w_bytes = w_bytes;
    sp->h = h;
    sp->drawn = 0;
    sp->drawn_x = x;
    sp->drawn_y = y;
}

/*
 * Repaint the background where the old picture was and the new one will not be.
 * Sliding sideways by less than the picture's width leaves just a narrow strip; any other move
 * (vertical, or a big jump) repaints the whole old rectangle.
 * level_restore() paints the background colour and then whatever parts of platform tiles lie in
 * the rectangle, so tiles that the sprite uncovers reappear.
 */
static void erase_uncovered(const Sprite *sp)
{
    unsigned int w_px = (unsigned int)sp->w_bytes << 1;
    unsigned int dx;

    if (sp->x == sp->drawn_x && sp->y == sp->drawn_y)
        return;                                        /* same place: the new picture covers it all */

    if (sp->y == sp->drawn_y) {                        /* moved sideways only */
        dx = (sp->x > sp->drawn_x) ? (unsigned int)(sp->x - sp->drawn_x)
                                   : (unsigned int)(sp->drawn_x - sp->x);
        if (dx < w_px) {
            if (sp->x > sp->drawn_x)                   /* moved right: the old left edge is exposed */
                level_restore(sp->drawn_x, sp->y, (unsigned char)(dx >> 1), sp->h);
            else                                       /* moved left: the old right edge is exposed */
                level_restore(sp->x + w_px, sp->y, (unsigned char)(dx >> 1), sp->h);
            return;
        }
    }
    level_restore(sp->drawn_x, sp->drawn_y, sp->w_bytes, sp->h);   /* all of the old rectangle */
}

void sprite_draw(Sprite *sp, const unsigned char *pic)
{
    if (pic == sp->drawn && sp->x == sp->drawn_x && sp->y == sp->drawn_y)
        return;                                        /* the screen is already right */

    if (sp->drawn)
        erase_uncovered(sp);                           /* erase first, so no trace of the old picture is left */
    gfx_blit(sp->x, sp->y, pic, sp->w_bytes, sp->h);   /* then copy the new picture */

    sp->drawn = pic;
    sp->drawn_x = sp->x;
    sp->drawn_y = sp->y;
}
