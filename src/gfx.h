/*
 * gfx.h - the CoCo 3 320x192, 16-colour screen.
 *
 * Pixels are 4 bits each (a palette index 0..15), two per byte, left pixel in the high nibble.
 * One screen row is therefore 160 bytes. All x positions and widths below are in pixels or bytes
 * as noted; x positions must be EVEN because pictures are copied a whole byte (2 pixels) at a time.
 */
#ifndef GFX_H
#define GFX_H

#define SCREEN_W_PX      320
#define SCREEN_H         192
#define SCREEN_ROW_BYTES 160

/* The value for two background pixels (palette index 0 in both nibbles). */
#define GFX_BACKGROUND   0x00

/* Switch the GIME into 320x192x16 graphics, load the palette (border = black), optionally run the
   CPU at double speed (config.h), and clear the screen to palette index 0. */
void gfx_init(const unsigned char *palette16);

/* Copy a picture to the screen: w_bytes bytes (= 2 * w_bytes pixels) by h rows, top-left corner
   at pixel (x_px, y). x_px must be even. Every pixel is copied, including palette index 0, which
   shows as the background colour (there is no transparency yet: pictures are opaque rectangles). */
void gfx_blit(unsigned int x_px, unsigned int y,
              const unsigned char *pixels,
              unsigned char w_bytes, unsigned char h);

/* The same, but the source rows are src_stride bytes apart instead of w_bytes: lets you copy just a
   piece out of the middle of a larger picture (pass a pointer to the piece's first byte). */
void gfx_blit_rect(unsigned int x_px, unsigned int y,
                   const unsigned char *pixels, unsigned char src_stride,
                   unsigned char w_bytes, unsigned char h);

/* Fill a rectangle with one byte value (GFX_BACKGROUND = two background pixels). x_px must be even. */
void gfx_fill(unsigned int x_px, unsigned int y,
              unsigned char w_bytes, unsigned char h, unsigned char value);

/* Wait for the next vertical sync (60 Hz). Gives up after roughly 10 frames if none arrives. */
void gfx_wait_vsync(void);

#endif
