/*
 * gfx.c - CoCo 3 320x192x16 graphics, the simple way.
 *
 * Register facts come from the GIME reference (Sock Master / cococommunity.net).
 */
#include "gfx.h"

#define REG(addr) (*(unsigned char *)(addr))

/* GIME registers */
#define INIT0    REG(0xFF90)  /* bit7 COCO (1 = CoCo 1/2 video), bit6 MMU enable  */
#define VMODE    REG(0xFF98)  /* bit7 = 1: graphics                               */
#define VRES     REG(0xFF99)  /* lines / bytes per row / colour depth             */
#define BORDER   REG(0xFF9A)
#define VOFF_HI  REG(0xFF9D)  /* video start address, bits 18..11                 */
#define VOFF_LO  REG(0xFF9E)  /* video start address, bits 10..3                  */
#define HOFF     REG(0xFF9F)
#define PALETTE(i) REG(0xFFB0 + (i))

/* PIA0, only used here for vsync */
#define PIA0_DATA_B REG(0xFF02)
#define PIA0_CTRL_B REG(0xFF03)
static unsigned char pia_sink;   /* a place to put reads whose value we do not need */

/* MMU task 0: slot 4 maps the CPU's $8000-$9FFF to one 8K physical block */
#define MMU_SLOT4   REG(0xFFA4)
#define WINDOW      ((unsigned char *)0x8000)
#define WINDOW_SIZE 0x2000U

/*
 * The screen lives at physical $60000 (block $30). 320x192x16 is 30720 bytes,
 * so it spans four 8K blocks: $30, $31, $32, $33.
 * VOFF = physical address / 8 = $60000 / 8 = $C000.
 */
#define SCREEN_BLOCK0 0x30

/* Point the $8000 window at byte 'off' of the screen; return the window address. */
static unsigned char *screen_ptr(unsigned int off)
{
    MMU_SLOT4 = (unsigned char)(SCREEN_BLOCK0 + (off >> 13));
    return WINDOW + (off & 0x1FFF);
}

void gfx_init(const unsigned char *palette16)
{
    unsigned char i, blk;
    unsigned char saved_slot4;

    /* We poll hardware ourselves; keep Basic's interrupt handlers out of the picture. */
    asm { orcc #$50 }

    saved_slot4 = MMU_SLOT4 & 0x3F;      /* remember Basic's mapping (top 2 bits are junk) */

    /* Palette */
    for (i = 0; i < 16; ++i)
        PALETTE(i) = palette16[i];
    BORDER = 0x00;                       /* border takes a colour value (not an index): black */

    /* Where the screen is, then what kind of screen it is */
    VOFF_HI = 0xC0;
    VOFF_LO = 0x00;
    HOFF    = 0x00;
    VRES    = 0x1E;   /* 192 lines (00), 160 bytes/row (111), 16 colours (10) = %0 00 111 10 */
    VMODE   = 0x80;   /* graphics, one line per row */
    INIT0   = 0x44;   /* COCO bit = 0 (CoCo 3 video), MMU on, MC2 = 1; same value RSDOS uses for CoCo 3 graphics */

    /* Clear all four blocks to colour index 0 */
    for (blk = 0; blk < 4; ++blk) {
        MMU_SLOT4 = (unsigned char)(SCREEN_BLOCK0 + blk);
        for (i = 0; i < 8; ++i) {            /* 8 x 1K = 8K, keeps the loop counter 8-bit */
            unsigned char *p = WINDOW + ((unsigned int)i << 10);
            unsigned int n = 1024;
            while (n--) *p++ = 0;
        }
    }

    MMU_SLOT4 = saved_slot4;
}

/*
 * Rows are at most a few bytes wide, so a row only rarely crosses a 8K block boundary.
 * If it does not, map the block once and copy; if it does, fall back to mapping per byte.
 */
void gfx_blit(unsigned int x_px, unsigned int y,
              const unsigned char *pixels,
              unsigned char w_bytes, unsigned char h)
{
    unsigned char row, col;
    unsigned char saved_slot4 = MMU_SLOT4 & 0x3F;
    unsigned int off;
    unsigned char *dst;

    for (row = 0; row < h; ++row) {
        off = (y + row) * SCREEN_ROW_BYTES + (x_px >> 1);
        if ((off >> 13) == ((off + w_bytes - 1) >> 13)) {
            dst = screen_ptr(off);
            for (col = 0; col < w_bytes; ++col)
                *dst++ = *pixels++;
        } else {
            for (col = 0; col < w_bytes; ++col)
                *screen_ptr(off + col) = *pixels++;
        }
    }

    MMU_SLOT4 = saved_slot4;
}

/* Fill a rectangle with one byte (two pixels of the same colour index: 0x00 = background). */
void gfx_fill(unsigned int x_px, unsigned int y,
              unsigned char w_bytes, unsigned char h, unsigned char value)
{
    unsigned char row, col;
    unsigned char saved_slot4 = MMU_SLOT4 & 0x3F;
    unsigned int off;
    unsigned char *dst;

    for (row = 0; row < h; ++row) {
        off = (y + row) * SCREEN_ROW_BYTES + (x_px >> 1);
        if ((off >> 13) == ((off + w_bytes - 1) >> 13)) {
            dst = screen_ptr(off);
            for (col = 0; col < w_bytes; ++col)
                *dst++ = value;
        } else {
            for (col = 0; col < w_bytes; ++col)
                *screen_ptr(off + col) = value;
        }
    }

    MMU_SLOT4 = saved_slot4;
}

/*
 * Wait for the next 60 Hz vertical sync by polling PIA0 (the same flag Basic's IRQ uses).
 *   $FF03 bit 7 = vsync flag; reading $FF02 clears it.
 * INIT0 bit 5 (GIME IRQ enable) is 0 in gfx_init, so the PIA path is the live one.
 * The timeout means a missing sync slows the game down instead of hanging it.
 */
void gfx_wait_vsync(void)
{
    unsigned int timeout = 4000;

    pia_sink = PIA0_DATA_B;                          /* clear any stale flag */
    while (timeout && !(PIA0_CTRL_B & 0x80))
        --timeout;
    pia_sink = PIA0_DATA_B;                          /* clear the flag we just saw */
}
