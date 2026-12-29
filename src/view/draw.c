/* Layer 2: the inside of the frame, and texts. The windows are MMU2 for the screen and MMU3
 * for what goes there. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "palette/palette.h"
#include "inside.h"

void view_colours(void)
{
    uint8_t old = ZXN_READ_MMU3();

    ZXN_WRITE_MMU3(PAGE_COLOURS);
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_0, C_SCENE, SP_PTR(WINDOW3), SCENE_COLOURS);
    sp_pal_9bit_load(RPC_SELECT_SPRITES_PALETTE_0, 0, SP_PTR(WINDOW3 + SPRITE_COLOURS_AT), 0);
    ZXN_WRITE_MMU3(old);
}

void view_clear(void)
{
    uint8_t y, old = ZXN_READ_MMU2();

    for (y = TOP; y != BOTTOM; ++y) {
        ZXN_WRITE_MMU2(SPO_PAGE_L2 + (y >> 5));
        sp_dma_fill(SP_PTR(WINDOW2 + ((uint16_t)(y & 31) << 8) + LEFT), WIDTH, 0);
    }
    ZXN_WRITE_MMU2(old);
}

void view_line(uint8_t row)
{
    uint8_t n, old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3();
    uint16_t at = (uint16_t)(row & 3) << 11 | LEFT;

    ZXN_WRITE_MMU2(SPO_PAGE_L2 + (row >> 2));
    ZXN_WRITE_MMU3(PAGE_SCENE + (row >> 2));
    for (n = 8; n; --n, at += 256)
        sp_dma_copy(SP_PTR(WINDOW3 + at), SP_PTR(WINDOW2 + at), WIDTH);
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}

/* A text ends with bit 7, or before a character below 10. */
void view_text(uint8_t row, uint8_t column, uint16_t at, uint8_t pick)
{
    uint8_t old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3(), c, bits, y, k, ink, paper, instead = 0;
    const uint8_t *from, *font;
    uint8_t *to, *left;

    at = at >= 0xBB3E ? at - 0xBB3E + MASTER_2 : at - 0x5BF4;
    ZXN_WRITE_MMU2(SPO_PAGE_L2 + (row >> 2));
    ZXN_WRITE_MMU3(PAGE_MASTER);
    from = SP_PTR(WINDOW3 + at);
    left = SP_PTR(WINDOW2 + ((uint16_t)(row & 3) << 11) + (column << 3));
    ink = C_TEXT;
    paper = 0;
    if (pick == 1) {
        ink = C_PICK;
        paper = C_PICK_BACK;
    } else
        instead = pick;
    do {
        c = *from++;
        if ((c & 0x7F) < 10)
            break;
        font = SP_PTR(ROM_FONT + ((uint16_t)((instead ? instead : c) & 0x7F) << 3));
        instead = 0;
        for (y = 0; y != 8; ++y) {
            bits = *font++;
            to = left + ((uint16_t)y << 8);
            for (k = 8; k; --k) {
                *to++ = bits & 0x80 ? ink + y : paper;
                bits <<= 1;
            }
        }
        left += 8;
    } while (!(c & 0x80));
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}
