/* restest.c - Pinedra Collection's Resolution menu with its 640 x 240 entry: what each place stores
 * (../res.h; where left and right went until Config 0.11.1, gone with them). Built and run on the PC:
 *
 *     cc -std=gnu11 -Wall -Wextra -o /tmp/restest ports/config/tests/restest.c && /tmp/restest
 *
 * The sizes are config.c's (RES), 640 x 480 the third. */
#include <stdio.h>
#include <string.h>
#include "../res.h"

static const char *RES[] = { "480x360", "640x360", "640x480", "720x540", "800x600", "960x540", "960x720", "1024x768",
                             "1280x720", "1280x1024", "1440x1080", "1920x1080" };
#define N ((int)(sizeof RES / sizeof RES[0]))
#define DEF 2
static int bad;

/* a place as the settings file would hold it */
static const char *stored(int place)
{
    static char s[2][48];
    static int i;
    int k, p;
    res_of_place(place, DEF, &k, &p);
    i ^= 1;
    snprintf(s[i], sizeof s[i], "res=%s%s", RES[k], p ? " crt_240p=1" : "");
    return s[i];
}

static void want(const char *what, const char *got, const char *exp)
{
    if (strcmp(got, exp))
        printf("FAIL %s: %s, expected %s\n", what, got, exp), bad++;
}

int main(void)
{
    /* every stored state has one place, and the place gives the state back */
    for (int k = 0; k < N; k++)
        for (int p = 0; p < 2; p++) {
            int place = res_place(k, p, DEF), k2, p2;
            res_of_place(place, DEF, &k2, &p2);
            if (k2 != k || p2 != (p && k == DEF))
                printf("FAIL place of %s with the switch %d: back as %s, %d\n", RES[k], p, RES[k2], p2), bad++;
        }
    /* the switch beside any other size is that size (the driver halves 640 x 480 alone) */
    want("800x600 with a stale switch", stored(res_place(4, 1, DEF)), "res=800x600");
    want("720x540 with a stale switch", stored(res_place(3, 1, DEF)), "res=720x540");
    printf(bad ? "%d FAILED\n" : "restest: all passed\n", bad);
    return bad != 0;
}
