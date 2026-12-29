/* The machine for the rules: frames, keys, and the lights of the four dials. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "input/input.h"
#include "game/game.h"
#include "rules/rules.h"

volatile uint8_t ticks;
uint8_t event_ask, demo_ask, sticks_ask;
orig_read_t read_ask;
int16_t frame_time;

void frame_isr(void)
{
    ++ticks;
}

void frame_next(void)
{
    while (!ticks)
        ;
    --ticks;
}

uint8_t r_last;                 /* for the tests */

uint8_t rules_r(void) __naked __z88dk_fastcall __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ; return r_last = R;
    ld a,r
    ld (_r_last),a
    ld l,a
    ret
__endasm;
}

uint8_t keys_row(uint8_t row)
{
    return ~z80_inp((uint16_t)(uint8_t)~(1 << row) << 8 | 0xFE) & 0x1F;
}

/* The port has a joystick only in some modes. */
uint8_t keys_stick(void)
{
    uint8_t modes = ZXN_READ_REG(REG_PERIPHERAL_1), one = SP_JOY_MODE_1(modes), two = SP_JOY_MODE_2(modes);

    if (one == SP_JOY_KEMPSTON1 || one == SP_JOY_MD1 || two == SP_JOY_KEMPSTON1 || two == SP_JOY_MD1)
        return sp_joy1_read() & 0x1F;
    return 0;
}

uint8_t any_key(void)
{
    uint8_t row, v = 0;

    for (row = 0; row != 8; ++row)
        v |= keys_row(row);
    return v;
}

void keys_up(void)
{
    do
        frame_next();
    while (any_key());
}

/* ---- The dials ---- */

/* 16 lights go round a dial, and each has 4 pixels: x and y of each light, from the event. */
static uint8_t lights[32];
static const uint16_t lights_at[3] = { 0x9F5A, 0x9F50, 0xA0F4 };
#define DIAL_Y 0xAF
static const uint8_t dial_x[4] = { 0x17, 0x47, 0xAF, 0xDF };    /* in the order of DIAL_ */

void dials_open(void)
{
    uint16_t at = lights_at[event_ask - 1] - 0x6000;
    const uint8_t *p;
    uint8_t n, old = ZXN_READ_MMU3();

    ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(at >> 13));
    p = SP_PTR(WINDOW3 + (at & 0x1FFF));
    for (n = 0; n != 32; ++n)
        lights[n] = *p++;       /* the row, then the column */
    ZXN_WRITE_MMU3(old);
}

static void light(uint8_t dial, uint8_t value, uint8_t on)
{
    const uint8_t *p = lights + ((value >> 2) << 1);
    uint8_t y = DIAL_Y + p[0] + (value >> 1 & 1), x = dial_x[dial] + p[1] + (value & 1);
    uint8_t old = ZXN_READ_MMU2();

    ZXN_WRITE_MMU2(SPO_PAGE_L2 + (y >> 5));
    *SP_PTR(WINDOW2 + ((uint16_t)(y & 31) << 8) + x) = C_FOE_ON + (dial & 1 ? 2 : 0) + !on;
    ZXN_WRITE_MMU2(old);
}

void dial_fill(uint8_t dial, uint8_t value)
{
    uint8_t n;

    for (n = 0; n != 64; ++n)
        light(dial, n, 0);
    for (n = 0; n != value; ++n)
        light(dial, n, 1);
    if (value)
        noise(value << 1);
}

void dial_drop(uint8_t dial, uint8_t value)
{
    if (value < 64)
        light(dial, value, 0);
}
