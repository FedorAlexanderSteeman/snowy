/*
 * gfx.c - everything that touches the video hardware.
 *
 * Register facts come from the GIME reference (Sock Master / cococommunity.net).
 *
 * HOW THE SCREEN IS REACHED
 * The CPU sees only 64 KB at a time, but the screen is 30 KB sitting in the CoCo 3's bigger RAM.
 * The MMU lets us choose which 8 KB piece of RAM ("block") shows up in each 8 KB slot of the CPU's
 * address space. We use three slots, 4, 5 and 6 (CPU addresses $8000-$DFFF), as a 24 KB "window"
 * onto the screen: point them at three consecutive RAM blocks and the screen bytes there look like
 * one continuous stretch of memory starting at $8000.
 *
 * The screen starts at physical address $60000, which is block $30. It is 30720 bytes, so it
 * spans blocks $30, $31, $32 and $33.
 *
 * SPEED
 * Working out where a screen byte is (y * 160 + x / 2, which block, where inside it) is expensive
 * on a 6809: CMOC does the multiplication in a subroutine. So every drawing routine does that
 * ONCE, sets up the window, and then walks down the rows with a simple "add 160" for each row.
 */
#include <cmoc.h>
#include "config.h"
#include "gfx.h"

/* ---- Hardware access ----------------------------------------------------------------------------
   The host-side tests replace these two definitions so this file can run on a PC. */
#ifdef GFX_HOST_TEST
#include "gfx_host_hw.h"
#else
#define REG(addr) (*(unsigned char *)(addr))    /* a hardware register at a fixed address */
#define WINDOW    ((unsigned char *)0x8000)     /* start of the 24 KB screen window */
#define MASK_INTERRUPTS  asm { orcc #$50 }      /* set the CPU's I and F flags: no IRQ, no FIRQ */
#endif

/* GIME registers */
#define INIT0      REG(0xFF90)  /* bit7 COCO (1 = CoCo 1/2 video), bit6 MMU enable  */
#define VMODE      REG(0xFF98)  /* bit7 = 1: graphics                               */
#define VRES       REG(0xFF99)  /* lines / bytes per row / colour depth             */
#define BORDER     REG(0xFF9A)  /* border colour: a colour value, not a palette index */
#define VOFF_HI    REG(0xFF9D)  /* video start address, bits 18..11                 */
#define VOFF_LO    REG(0xFF9E)  /* video start address, bits 10..3                  */
#define HOFF       REG(0xFF9F)
#define PALETTE(i) REG(0xFFB0 + (i))

/* SAM: writing to $FFD9 switches the CPU to 1.79 MHz ("POKE 65497,0" in Basic) */
#define SAM_HIGH_SPEED REG(0xFFD9)

/* PIA0: only used here to spot the 60 Hz vertical sync */
#define PIA0_DATA_B REG(0xFF02)
#define PIA0_CTRL_B REG(0xFF03)
static unsigned char pia_sink;   /* somewhere to put reads whose value we do not need */


/* MMU task 0: each register picks the RAM block shown in one 8 KB slot of the CPU's memory */
#define MMU_SLOT4  REG(0xFFA4)  /* CPU $8000-$9FFF */
#define MMU_SLOT5  REG(0xFFA5)  /* CPU $A000-$BFFF */
#define MMU_SLOT6  REG(0xFFA6)  /* CPU $C000-$DFFF */

#define SCREEN_BLOCK0   0x30    /* first RAM block of the screen (physical $60000) */
#define SCREEN_BYTES    30720U  /* 160 * 192 */

/* The window is 24 KB. Starting at most 8 KB into its first block, it still holds this many whole
   screen rows. Taller pictures are drawn in chunks of this many rows. */
#define MAX_ROWS        100

/* Point the window at the screen byte 'off' (an offset from the start of the screen) and return
   the CPU address of that byte. The bytes after it, up to 16 KB further on, follow on contiguously. */
static unsigned char *map_window(unsigned int off)
{
    unsigned char block = (unsigned char)(SCREEN_BLOCK0 + (off >> 13));   /* off / 8192 */

    MMU_SLOT4 = block;
    MMU_SLOT5 = block + 1;
    MMU_SLOT6 = block + 2;
    return WINDOW + (off & 0x1FFF);                                       /* position inside the first block */
}

void gfx_init(const unsigned char *palette16)
{
    unsigned char i, blk;
    unsigned char saved4, saved5, saved6;

    /* We poll the hardware ourselves; keep Basic's interrupt handlers out of the picture. */
    MASK_INTERRUPTS

#if GFX_HIGH_SPEED
    SAM_HIGH_SPEED = 0;                  /* the value written does not matter; the write is the switch */
#endif

    /* The MMU registers can be read back; the top two bits are not used, so mask them off. */
    saved4 = MMU_SLOT4 & 0x3F;
    saved5 = MMU_SLOT5 & 0x3F;
    saved6 = MMU_SLOT6 & 0x3F;

    /* Palette */
    for (i = 0; i < 16; ++i)
        PALETTE(i) = palette16[i];
    BORDER = 0x00;                       /* black */

    /* Where the screen is, then what kind of screen it is */
    VOFF_HI = 0xC0;                      /* $60000 / 8 = $C000 */
    VOFF_LO = 0x00;
    HOFF    = 0x00;
    VRES    = 0x1E;   /* 192 lines (00), 160 bytes/row (111), 16 colours (10) = %0 00 111 10 */
    VMODE   = 0x80;   /* graphics, one line per row */
    INIT0   = 0x44;   /* COCO bit = 0 (CoCo 3 video), MMU on, MC2 = 1; the value RSDOS uses for CoCo 3 graphics */

    /* Clear the four screen blocks to colour index 0, one 8 KB block at a time.
       memset16 writes two bytes per step, about twice as fast as memset. */
    for (blk = 0; blk < 4; ++blk)
        memset16(map_window((unsigned int)blk << 13), 0, 0x2000 / 2);   /* block blk starts at blk * 8192 */

    MMU_SLOT4 = saved4;
    MMU_SLOT5 = saved5;
    MMU_SLOT6 = saved6;
}

void gfx_blit_rect(unsigned int x_px, unsigned int y,
                   const unsigned char *pixels, unsigned char src_stride,
                   unsigned char w_bytes, unsigned char h)
{
    /* Remember what Basic had mapped so we can put it back afterwards. */
    unsigned char saved4 = MMU_SLOT4 & 0x3F;
    unsigned char saved5 = MMU_SLOT5 & 0x3F;
    unsigned char saved6 = MMU_SLOT6 & 0x3F;
    unsigned char rows, r;
    unsigned char *dst;

    /* Normally one pass. Only a picture taller than MAX_ROWS needs more. */
    while (h) {
        rows = (h > MAX_ROWS) ? MAX_ROWS : h;

        /* The one expensive calculation, done once per chunk: where does the top-left byte live? */
        dst = map_window(y * SCREEN_ROW_BYTES + (x_px >> 1));

        for (r = 0; r < rows; ++r) {
            memcpy(dst, pixels, w_bytes);   /* one row of the picture */
            pixels += src_stride;           /* next row of the picture ... */
            dst += SCREEN_ROW_BYTES;        /* ... goes one screen row down: just add 160 */
        }
        y += rows;
        h -= rows;
    }

    MMU_SLOT4 = saved4;
    MMU_SLOT5 = saved5;
    MMU_SLOT6 = saved6;
}

void gfx_blit(unsigned int x_px, unsigned int y,
              const unsigned char *pixels,
              unsigned char w_bytes, unsigned char h)
{
    gfx_blit_rect(x_px, y, pixels, w_bytes, w_bytes, h);   /* rows of the picture are w_bytes apart */
}

void gfx_fill(unsigned int x_px, unsigned int y,
              unsigned char w_bytes, unsigned char h, unsigned char value)
{
    unsigned char saved4 = MMU_SLOT4 & 0x3F;
    unsigned char saved5 = MMU_SLOT5 & 0x3F;
    unsigned char saved6 = MMU_SLOT6 & 0x3F;
    unsigned char rows, r;
    unsigned char *dst;

    while (h) {
        rows = (h > MAX_ROWS) ? MAX_ROWS : h;
        dst = map_window(y * SCREEN_ROW_BYTES + (x_px >> 1));   /* once per chunk, as in gfx_blit_rect */

        for (r = 0; r < rows; ++r) {
            memset(dst, value, w_bytes);
            dst += SCREEN_ROW_BYTES;
        }
        y += rows;
        h -= rows;
    }

    MMU_SLOT4 = saved4;
    MMU_SLOT5 = saved5;
    MMU_SLOT6 = saved6;
}

void gfx_wait_vsync(void)
{
    unsigned int timeout = 4000;        /* gives up after roughly 10 frames rather than hanging */

    /* PIA0 control register B ($FF03) bit 7 is set by every vertical sync, the same flag Basic's
       60 Hz interrupt uses; reading data register B ($FF02) clears it. INIT0 bit 5 (GIME interrupts)
       is 0 in gfx_init, so this old PIA path is the live one.

       The flag is deliberately NOT cleared on the way in. If the last frame's work took longer than
       one frame, a sync has already happened and the flag is already set, so we carry on at once and
       the game runs at the speed the work allows (say 50 frames a second). Clearing it first would
       throw that sync away and wait for the next one, which turns even a small overrun into a whole
       lost frame (30 frames a second). */
    while (timeout && !(PIA0_CTRL_B & 0x80))
        --timeout;
    pia_sink = PIA0_DATA_B;                          /* clear the flag we saw */
}