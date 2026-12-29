/* The plan of a run, for original.c and host.c: which keys are down, and changes of memory.
 *
 * KEYS: "FROM TO ROW BIT;". From pass FROM to pass TO a key is down. ROW is the number of
 * the half row, 0 for 0xFEFE to 7 for 0x7FFE. ROW 8 is the Kempston port, with BIT its
 * value. The number of the pass has 1000000 more for each time that the title waited.
 * POKES: "PASS ADDRESS VALUE;". */
#include <stdio.h>
#include <string.h>

typedef struct {
    int from, to, row, bit;
} plan_t;
static plan_t *plan_keys, *plan_pokes;
static int pass, waits;

static plan_t *plan_read(const char *s, const char *form)
{
    int n = 0, size = 0;
    const char *p;
    plan_t *all;

    for (p = s; *p; ++p)
        size += *p == ';';
    all = calloc(size + 2, sizeof *all);
    for (p = s; *p; p = strchr(p, ';') ? strchr(p, ';') + 1 : p + strlen(p)) {
        char line[64];
        snprintf(line, sizeof line, "%.60s", p);
        if (sscanf(line, form, &all[n].from, &all[n].to, &all[n].row, &all[n].bit) >= 3)
            ++n;
    }
    all[n].from = -1;
    return all;
}

static void plan_open(const char *keys, const char *pokes)
{
    plan_keys = plan_read(keys, "%d %d %d %d");
    plan_pokes = plan_read(pokes, "%d %d %d");
}

static int down(int row)
{
    int at = pass + waits * 1000000, v = 0;
    const plan_t *k;

    for (k = plan_keys; k->from >= 0; ++k)
        if (k->row == row && at >= k->from && at < k->to)
            v |= row == 8 ? k->bit : 1 << k->bit;
    return v;
}
