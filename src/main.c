/* The start-up, then the original's first program. It never returns. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "game/game.h"

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];

/* A frame of this display in units of 64 T-states of 3.5 MHz: the lines are 224 T-states
 * with the timing of a 48K Spectrum or a Pentagon, and 228 with the others. */
static int16_t frame_measure(void)
{
    uint8_t timing = ZXN_READ_REG(REG_MACHINE_TYPE) & 0x70, fast = sp_video_is_60hz();

    if (timing == RMT_TIMING_PENTAGON)
        return 1120;
    if (timing == RMT_TIMING_48)
        return fast ? 924 : FIFTIETH;
    return fast ? 940 : 1108;
}

int main(void)
{
    uint8_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    z80_outp(0xFE, 0);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0x00);
    stage_first();
    frame_time = frame_measure();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_isr);
    /* The loading screen stays for some seconds, or until a key. */
    for (n = 200; n && !any_key(); --n)
        frame_next();
    intrinsic_di();
    sp_far16(master, SP_BANK16(BANK_VIEW));
    return 0;
}
