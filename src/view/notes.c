/* The notes at the start of an event, on the AY chip. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "inside.h"

static void slow(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x00); }
static void quick(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x03); }

/* n times 64 T-states, more than 0, at 3.5 MHz.
 *     while (n--) wait(64); */
static void delay(uint16_t n) __naked __z88dk_fastcall __preserves_regs(c,d,e,iyl,iyh)
{
    (void)n;
__asm
delay_next:
    ld b,2                      ; 7
delay_more:
    djnz delay_more             ; 21
    jp delay_on                 ; 10
delay_on:
    dec hl                      ; 6
    ld a,h                      ; 4
    or l                        ; 4
    jr nz,delay_next            ; 12
    ret
__endasm;
}

static void ay(uint8_t reg, uint8_t v)
{
    z80_outp(__IO_AY_REG, reg);
    z80_outp(__IO_AY_DAT, v);
}

#define AY_MIXER  7
#define AY_VOLUME 8

void notes_first(void)
{
    ay(AY_VOLUME, 0);
    ay(AY_VOLUME + 1, 0);
    ay(AY_VOLUME + 2, 0);
    ay(AY_MIXER, 0x3E);         /* one tone */
}

/* A note is a number of waves less 1, and the length that the ROM's BEEPER takes: a wave has
 * 8 times that and 241 T-states. There is a short rest after each second note. Two zeros end the tune. */
static const uint8_t *note_at;

/* The next two bytes of the event. The notes of event 1 go on in the next page. */
static uint16_t note_word(void)
{
    uint16_t v = 0;
    uint8_t n;

    for (n = 2; n; --n) {
        v = v >> 8 | (uint16_t)*note_at++ << 8;
        if ((uint16_t)note_at == WINDOW3 + 0x2000) {
            ZXN_WRITE_MMU3(ZXN_READ_MMU3() + 1);
            note_at = SP_PTR(WINDOW3);
        }
    }
    return v;
}

void tune(uint16_t from)
{
    uint8_t odd = 0, old = ZXN_READ_MMU3();
    uint16_t half, waves, length;
    uint32_t time;

    note_at = SP_PTR(WINDOW3 + (from & 0x1FFF));
    from -= 0x6000;
    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(from >> 13));
    for (;;) {
        waves = note_word();
        length = note_word();
        if (!waves)
            break;
        half = length + 30;
        time = (uint32_t)half * (waves + 1) >> 3;
        half >>= 2;             /* the AY has 1.75 MHz, and 16 steps for a wave */
        intrinsic_di();
        ay(0, (uint8_t)half);
        ay(1, half >> 8);
        ay(AY_VOLUME, 12);
        slow();
        delay((uint16_t)time);
        quick();
        ay(AY_VOLUME, 0);
        if (odd) {
            slow();
            delay(832);
            quick();
        }
        intrinsic_ei();
        odd ^= 1;
    }
    ZXN_WRITE_MMU3(old);
    time_drop();
}
