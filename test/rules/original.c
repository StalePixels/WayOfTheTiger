/* Runs the original's code in the test's own 48K Spectrum, and logs it.
 *
 * usage: original ROM IMAGES EVENT KEYS POKES PASSES FLAGS RFILE
 *
 * IMAGES is the folder with master.bin and event1.bin to event3.bin, from images.py.
 * EVENT 0 starts at the menu. 1 to 3 start that event from the master program's call, with
 * the values of a practice game. plan.h describes KEYS and POKES.
 * RFILE gets the R register for each time that the event reads it.
 * flags: w a whole game, j the joystick, d a demonstration, s the speaker, f a fast run with wrong times.
 * With SHOTS=FOLDER in the shell, the screen of each pass goes there. */
#include <stdio.h>
#include <string.h>
#include "z80.h"
#include "plan.h"

static int speaker, event;
static FILE *r_file;
static const char *images;

static uint8_t port_in(uint16_t port)
{
    int row, v = 0;

    if ((port & 255) == 0x1F)
        return down(8);
    if (port & 1)
        return 0xFF;
    for (row = 0; row != 8; ++row)
        if (!(port >> 8 & 1 << row))
            v |= down(row);
    return ~v;
}

static void port_out(uint16_t port, uint8_t v)
{
    static uint8_t last;

    if (!(port & 1)) {
        if (speaker && (v ^ last) & 16)
            printf("O %llu\n", (unsigned long long)now);
        last = v;
    }
}

static void shot(const char *name)
{
    static int n;
    char path[512];
    FILE *f;

    if (!getenv("SHOTS"))
        return;
    snprintf(path, sizeof path, "%s/%05d-%s-%d.scr", getenv("SHOTS"), n++, name, pass);
    f = fopen(path, "wb");
    fwrite(mem + 0x4000, 1, 6912, f);
    fclose(f);
}

static void load(const char *name, uint16_t from)
{
    char path[512];
    static uint8_t all[65536];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s.bin", images, name);
    f = fopen(path, "rb");
    fread(all, 1, 65536, f);
    fclose(f);
    memcpy(mem + from, all + from, 65536 - from);
}

/* The place after a pass, and the place where a picture is drawn. */
static const uint16_t shown[4] = { 0, 0x9CF8, 0x9CCB, 0x9CF1 }, drawn[4] = { 0, 0xA0D6, 0xA167, 0xA2DB };

/* The addresses of the state, in the order of the log. 0: not there. */
static const char *const names = "move=%02x step=%02x frame=%02x x=%02x y=%02x fforced=%02x end=%02x force=%02x kills=%d dmg=%d "
    "type=%d state=%02x delay=%d fmove=%02x fstep=%02x fframe=%02x fy=%02x fend=%02x fforce=%02x fdmg=%d "
    "near=%02x first=%d tone=%02x hits=%02x%02x gentle=%02x clash=%02x seed=%02x res=%02x";
static const uint16_t where[4][28] = { { 0 },
    { 0xB0B4, 0xB0BC, 0xB0AE, 0xA0A7, 0xA0A8, 0xB0D2, 0x5B00, 0x5B01, 0xB0AC, 0xB0BF, 0xB0CD, 0xB0CC, 0xB0CE, 0xB0C5, 0xB0C8,
      0xB0B9, 0xB0B8, 0xB0CA, 0xB0C9, 0xB0C1, 0xB0DB, 0xB0C6, 0xB0DA, 0xB0D4, 0xB0D3, 0xB0AD, 0, 0xB0C2 },
    { 0xAF6A, 0xAF6F, 0xAF61, 0xA08E, 0xA08F, 0xAF80, 0x5B00, 0x5B01, 0xAF66, 0xAF71, 0xAF7B, 0xAF7A, 0xAF7C, 0xAF74, 0xAF77,
      0xAF6E, 0xAF6D, 0xAF79, 0xAF78, 0xAF72, 0xAF87, 0xAF75, 0xAF8A, 0xAF82, 0xAF81, 0xAF68, 0, 0xAF73 },
    { 0xB1E9, 0xB1EE, 0xB1E4, 0xA249, 0xA24A, 0xB1FF, 0x5B00, 0x5B01, 0xB1E5, 0xB1F0, 0xB1FA, 0xB1F9, 0xB1FB, 0xB1F3, 0xB1F6,
      0xB1ED, 0xB1EC, 0xB1F8, 0xB1F7, 0xB1F1, 0xB206, 0xB1F4, 0xB209, 0xB201, 0xB200, 0, 0xB1E7, 0xB1F2 } };

static const uint16_t falls[4] = { 0, 0, 0xAF60, 0xB1E2 };      /* he dies */

static int at(int n) { return where[event][n] ? mem[where[event][n]] : 0; }

static int word(uint16_t a) { return mem[a] | mem[a + 1] << 8; }

static void draw_log(void)
{
    static const uint16_t maps[4] = { 0, 0xA0E3, 0xA180, 0xA2E9 }, place[4] = { 0, 0xA0A9, 0xA090, 0xA24B }, frame[4] = { 0, 0xA0AB, 0xA092, 0xA24F };
    static const uint16_t set[4][12] = { { 0 }, { 0xD790, 0xD51A, 0xD42A, 0xD13C, 0xCDF4, 0xCD04, 0xCB06, 0xCA8E, 0xCA16, 0xF800, 0xBEEE },
        { 0x9400, 0xBC40, 0xC27C, 1, 1, 1, 1, 1, 1, 0xF6F2, 0x9B0E }, { 0x9400, 0xBC40, 0xC1AA, 1, 1, 1, 1, 1, 1, 0xF854, 0xCAC0, 0xF800 } };
    int n, x = mem[place[event]];

    for (n = 0; n != 12 && set[event][n] != word(maps[event]); ++n)
        ;
    x = event == 1 ? 2 * x + (int8_t)mem[0xB0B1] - 32 : 2 * (x >= 0xC0 ? x - 256 : x) - 40;
    printf("D %d %02x %d %d\n", n, mem[frame[event]], x, mem[place[event] + 1]);
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    int passes, whole = argc > 7 && strchr(argv[7], 'w') != 0;
    char name[16];

    fread(mem, 1, 16384, f);
    fclose(f);
    images = argv[2];
    event = atoi(argv[3]);
    plan_open(argv[4], argv[5]);
    passes = atoi(argv[6]);
    if (argc > 7) {
        speaker = strchr(argv[7], 's') != 0;
        fast = strchr(argv[7], 'f') != 0;
    }
    r_file = fopen(argv[8], "wb");
    load("master", 0x4000);
    pc = 0x5BF4;
    sp = 0x6000;
    iy = 0x5C3A;
    if (event) {
        sprintf(name, "event%d", event);
        load(name, 0x6000);
        mem[0x5B00] = 0x40;
        mem[0x5B01] = whole ? 0x40 : 0x14;
        mem[0x5B04] = event;
        mem[0x5B05] = argc > 7 && strchr(argv[7], 'j') ? 0 : 0x2F;      /* the joystick, or the keyboard */
        push(0xFFFF);
        r8[A] = argc > 7 && strchr(argv[7], 'd') ? 1 : 0;
        pc = 0x9C40;
    }
    for (;;) {
        if (pc == 0xFFFF) {
            printf("END a=%d time=%llu\n", r8[A], (unsigned long long)now);
            return 0;
        }
        if (pc == 0xBB3E) {        /* the load of an event */
            event = r8[A];
            sprintf(name, "event%d", event);
            load(name, 0x6000);
            printf("LOAD %d\n", event);
            pc = pop();
            continue;
        }
        if (event && pc == shown[event]) {
            const plan_t *k;
            ++pass;
            shot("P");
            printf("P %d ", pass);
            printf(names, at(0), at(1), at(2), at(3), at(4), at(5), at(6), at(7), at(8), at(9), at(10), at(11), at(12), at(13), at(14),
                at(15), at(16), at(17), at(18), at(19), at(20), at(21), at(22), at(23), at(24), at(25), at(26), at(27), 0);
            printf(" pan=%d time=%llu\n", event == 3 && mem[0xA988], (unsigned long long)now);
            if (pass >= passes)
                return 0;
            for (k = plan_pokes; k->from >= 0; ++k)
                if (k->from == pass)
                    mem[k->to == 1 ? where[event][18] : k->to == 2 ? where[event][27] : k->to == 3 ? falls[event] : k->to] = (uint8_t)k->row;
        }
        if (event && pc == drawn[event])
            draw_log();
        if (event > 1 && mem[pc] == 0xED && mem[pc + 1] == 0x5F) {
            step();
            fputc(r8[A], r_file);
            continue;
        }
        if (!event && now > 69888ull * passes)
            return shot("M"), 0;
        step();
    }
}
