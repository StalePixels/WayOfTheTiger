/* The sounds: noise and tones on the speaker, at the original's times. The game stands still
 * for them, as the original does. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game/game.h"

static void slow(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x00); }
static void quick(void) { ZXN_NEXTREG(REG_TURBO_MODE, 0x03); }

/* The first bytes of the ROM: bits 3 and 4 of each are the level of the speaker, and half of
 * it is how long that stays, in steps of 13 T-states. 0 stays for 256.
 *     for (p = 0; n; --n, ++p) {
 *         speaker(*p & 0x18);
 *         wait(13 * (*p >> 1 ? *p >> 1 : 256) + 64);
 *     } */
static void noise_play(uint8_t n) __naked __z88dk_fastcall __preserves_regs(h,iyl,iyh)
{
    (void)n;
__asm
    ld c,l
    ld de,0
noise_next:
    ld a,(de)
    inc de
    ld b,a
    srl b
    and 0x18
    nop
    nop
    out (0xFE),a
noise_wait:
    djnz noise_wait
    dec c
    jr nz,noise_next
    ld a,c
    out (0xFE),a
    ret
__endasm;
}

/* (v + 6) * 8 half waves. The first one has as many steps of 13 T-states and 10 more, and each
 * later one a step less.
 *     for (length = (v + 6) * 8 + 10; length != 10; --length) {
 *         speaker(level ^= 0x18);
 *         wait(13 * length + 42);
 *     } */
#define TONE_END 9              /* a step less than 10: the loop itself takes its time */
static void tone_play(uint8_t v) __naked __z88dk_fastcall __preserves_regs(d,iyl,iyh)
{
    (void)v;
__asm
    ld a,l                      ; bit 7 of v, a picture that is mirrored, does not count
    add a,a
    add a,a
    add a,a
    add a,6*8+TONE_END
    ld l,a
    ld e,0
tone_next:
    ld a,e
    xor 0x18
    ld e,a
    out (0xFE),a
    ld b,l
tone_wait:
    djnz tone_wait
    dec l
    ld a,l
    cp TONE_END
    jr nz,tone_next
    xor a
    out (0xFE),a
    ret
__endasm;
}

void noise(uint8_t n)
{
    intrinsic_di();
    slow();
    noise_play(n);
    quick();
    intrinsic_ei();
    time_drop();
}

void tone(uint8_t v)
{
    intrinsic_di();
    slow();
    tone_play(v);
    quick();
    intrinsic_ei();
    time_drop();
}
