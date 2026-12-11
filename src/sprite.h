/*
 * sprite.h - something with a position and a picture that must be kept correct on the screen.
 *
 * A Sprite remembers where it WANTS to be (x, y, set by game logic) and what is actually ON the
 * screen (drawn, drawn_x, drawn_y). sprite_draw() compares the two and does the least work that
 * leaves the screen right:
 *   - nothing changed -> nothing to do
 *   - otherwise       -> repaint the background where the old picture was and the new one will
 *                        not be (from the level map, so platform tiles come back), then copy the
 *                        new picture over its own rectangle.
 *
 * Pictures are opaque rectangles for now: palette index 0 in a picture shows as the background
 * colour, so a sprite in front of a platform tile shows a background-coloured box around itself.
 */
#ifndef SPRITE_H
#define SPRITE_H

typedef struct {
    /* ---- where it should be: set by game logic ---- */
    unsigned int x, y;             /* top-left corner in pixels; x must be even */
    unsigned char w_bytes, h;      /* size of its pictures (all the same size) */

    /* ---- what is on screen: maintained by sprite_draw ---- */
    const unsigned char *drawn;    /* picture currently shown; 0 = nothing drawn yet */
    unsigned int drawn_x, drawn_y; /* and where */
} Sprite;

void sprite_init(Sprite *sp, unsigned int x, unsigned int y, unsigned char w_bytes, unsigned char h);

/* Make the screen show 'pic' at (sp->x, sp->y). Cheap if nothing has changed since last time. */
void sprite_draw(Sprite *sp, const unsigned char *pic);

#endif
