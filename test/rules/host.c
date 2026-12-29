/* Runs src/rules on this computer and logs it as original.c does.
 *
 * usage: host IMAGES EVENT KEYS POKES PASSES FLAGS RFILE
 * RFILE has the R register for each `ld a,r` of the original's run. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"
#include "plan.h"

static uint8_t memory[65536], r_values[1 << 20];
static size_t r_count, r_at;
const uint8_t *orig_mem = memory;

void put(uint8_t set, uint8_t frame, int16_t x, uint8_t y, uint8_t who)
{
    (void)who;
    printf("D %d %02x %d %d\n", set, frame, x, y);
}
uint8_t rules_r(void) { return r_at < r_count ? r_values[r_at++] : (r_at++, 0); }
uint8_t keys_row(uint8_t row) { return (uint8_t)down(row); }
uint8_t keys_stick(void) { return (uint8_t)down(8); }
void dial_fill(uint8_t dial, uint8_t value) { (void)dial, (void)value; }
void dial_drop(uint8_t dial, uint8_t value) { (void)dial, (void)value; }

static void state(void)
{
    printf("P %d ", pass);
    printf("move=%02x step=%02x frame=%02x x=%02x y=%02x fforced=%02x end=%02x force=%02x kills=%d dmg=%d "
        "type=%d state=%02x delay=%d fmove=%02x fstep=%02x fframe=%02x fy=%02x fend=%02x fforce=%02x fdmg=%d "
        "near=%02x first=%d tone=%02x hits=%02x%02x gentle=%02x clash=%02x seed=%02x res=%02x",
        game.move, game.step, game.frame, game.x, game.y, game.foe_forced, game.endurance, game.force, game.kills, game.damage,
        game.type, game.state, game.delay, game.foe_move, game.foe_step, game.foe_frame, game.foe_y, game.foe_endurance,
        game.foe_force, game.foe_damage, game.near, game.first, game.tone, game.hit_player, game.hit_foe, game.gentle, game.clash, game.seed, game.result);
    printf("\n");
}

int main(int argc, char **argv)
{
    char path[512];
    FILE *f;
    int passes = atoi(argv[5]);
    const plan_t *k;

    (void)argc;
    snprintf(path, sizeof path, "%s/event%s.bin", argv[1], argv[2]);
    f = fopen(path, "rb");
    if (fread(memory, 1, 65536, f) != 65536)
        return 2;
    fclose(f);
    f = fopen(argv[7], "rb");
    r_count = fread(r_values, 1, sizeof r_values, f);
    fclose(f);
    plan_open(argv[3], argv[4]);
    game.sticks = strchr(argv[6], 'j') ? 0 : 0x2F;
    game.endurance = 0x40;
    game.force = strchr(argv[6], 'w') ? 0x40 : 0x14;
    memcpy(desert, memory + DESERT_AT, DESERT_THINGS * 5);
    rules_start((uint8_t)atoi(argv[2]), strchr(argv[6], 'd') != NULL);
    while (pass < passes) {
        rules_pass();
        ++pass;
        state();
        for (k = plan_pokes; k->from >= 0; ++k)
            if (k->from == pass) {
                if (k->to == 0x5B01) game.force = (uint8_t)k->row;
                else if (k->to == 0x5B00) game.endurance = (uint8_t)k->row;
                else if (k->to == 1) game.foe_force = (uint8_t)k->row;
                else if (k->to == 2) game.seed = (uint8_t)k->row;
                else if (k->to == 3) game.falls = (uint8_t)k->row;
            }
        if (game.result != RESULT_GOES) {
            printf("END a=%d\n", game.result);
            break;
        }
    }
    printf("R %zu\n", r_at);
    return 0;
}
