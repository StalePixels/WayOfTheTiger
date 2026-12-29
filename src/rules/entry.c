/* The way in for main memory and bank view. */
#include <arch/zxn.h>

#include "dma/dma.h"
#include "rules/inside.h"

void *rules_open(void)
{
    uint8_t old = ZXN_READ_MMU3();

    if (event_ask == EVENT_DESERT) {
        ZXN_WRITE_MMU3(PAGE_ORIG + 4);
        sp_dma_copy(SP_PTR(WINDOW3 + (DESERT_AT & 0x1FFF)), desert, DESERT_THINGS * 5);
        ZXN_WRITE_MMU3(old);
    }
    rules_start(event_ask, demo_ask);
    return 0;
}

void *rules_next(void)
{
    rules_pass();
    return 0;
}
