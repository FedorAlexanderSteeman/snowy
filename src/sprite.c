#include "config.h"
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
    sp->drawn_facing_left = 0;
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

/*
 * Does the new picture rub out the old one's trail by itself?  (Only when TRAIL_PX is set, meaning the
 * pictures carry a background column along their trailing edge.)  That holds for exactly one kind of
 * move: a step of TRAIL_PX pixels, sideways only, in the direction the sprite faces, with the same
 * facing as last time. Then the old picture's leading edge is covered by the new picture, and the strip
 * it leaves behind is the old picture's own background column, which is already background colour.
 * It does NOT hold when the sprite turns round while moving (the old picture's trailing edge was
 * its body, not background), when it moves vertically, or when platform tiles are anywhere near, because
 * the background column would paint over them.
 */
static unsigned char picture_erases_its_own_trail(const Sprite *sp, unsigned char facing_left)
{
#if TRAIL_PX == 0
    return 0;
#else
    unsigned int x_left;

    if (sp->y != sp->drawn_y || facing_left != sp->drawn_facing_left)
        return 0;                                      /* vertical move, or the sprite turned round */

    if (sp->x == sp->drawn_x)
        return 1;                                      /* same place: the new picture covers it all */

    if (sp->x > sp->drawn_x) {                         /* moved right: must be facing right */
        if (facing_left || (unsigned int)(sp->x - sp->drawn_x) != TRAIL_PX)
            return 0;
        x_left = sp->drawn_x;
    } else {                                           /* moved left: must be facing left */
        if (!facing_left || (unsigned int)(sp->drawn_x - sp->x) != TRAIL_PX)
            return 0;
        x_left = sp->x;
    }

    /* The picture's background column would paint over any tile pixels in the area it covers. */
    return !level_touches_tiles(x_left, sp->y, (unsigned char)(sp->w_bytes + (TRAIL_PX >> 1)), sp->h);
#endif
}

void sprite_draw(Sprite *sp, const unsigned char *pic, unsigned char facing_left)
{
    if (pic == sp->drawn && sp->x == sp->drawn_x && sp->y == sp->drawn_y)
        return;                                        /* the screen is already right */

    if (sp->drawn && !picture_erases_its_own_trail(sp, facing_left))
        erase_uncovered(sp);                           /* erase first, so no trace of the old picture is left */
    gfx_blit(sp->x, sp->y, pic, sp->w_bytes, sp->h);   /* then copy the new picture */

    sp->drawn = pic;
    sp->drawn_x = sp->x;
    sp->drawn_y = sp->y;
    sp->drawn_facing_left = facing_left;
}
