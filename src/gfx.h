#ifndef GFX_H
#define GFX_H

/* Screen: 320x192, 16 colours, 4 bits per pixel -> 160 bytes per row */
#define SCREEN_W_PX     320
#define SCREEN_H        192
#define SCREEN_ROW_BYTES 160

/* Switch the GIME into 320x192x16 graphics, load the palette (border = black),
   and clear the screen to palette index 0. */
void gfx_init(const unsigned char *palette16);

/* Copy a 4bpp image to the screen. x_px must be even (we copy whole bytes). */
void gfx_blit(unsigned int x_px, unsigned int y,
              const unsigned char *pixels,
              unsigned char w_bytes, unsigned char h);

/* Fill a rectangle with one byte value (0x00 = two background pixels). x_px must be even. */
void gfx_fill(unsigned int x_px, unsigned int y,
              unsigned char w_bytes, unsigned char h, unsigned char value);

/* Wait for the next vertical sync (60 Hz). Gives up after roughly 10 frames if none arrives. */
void gfx_wait_vsync(void);

#endif
