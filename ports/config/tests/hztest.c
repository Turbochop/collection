/* hztest.c - Pinedra Collection's Frame rate: which rates are offered for which TV (../hz.h; the row's
 * menu lists those). Built and run on the PC:
 *
 *     cc -std=gnu11 -Wall -Wextra -o /tmp/hztest ports/config/tests/hztest.c && /tmp/hztest
 *
 * The rates are config.c's (SETTINGS, "Frame rate"). Ten changes to hz.h, one at a time, each made
 * it fail (the screen's rate, the game's limit, the two standard modes, the unknown TV, either end
 * of the range, a TV without a range, a step onto a rate not offered, a step going round); the last
 * two went with left and right's hz_next in Config 0.11.1. */
#include <stdio.h>
#include <string.h>
#include "../hz.h"

static const int R[] = { 0, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100 };
#define N ((int)(sizeof R / sizeof R[0]))
static int bad;

/* the rates offered, as a text */
static const char *list(int top, int tv, int lo, int hi)
{
    static char s[128];
    s[0] = 0;
    for (int i = 0; i < N; i++)
        if (hz_offered(R[i], top, tv, lo, hi))
            sprintf(s + strlen(s), "%s%d", s[0] ? " " : "", R[i]);
    return s;
}

static void want(const char *what, const char *got, const char *exp)
{
    if (strcmp(got, exp))
        printf("FAIL %s: %s, not %s\n", what, got, exp), bad++;
}

int main(void)
{
    const char *all = "0 25 30 35 40 45 50 55 60 65 70 75 80 85 90 95 100", *plain = "0 25 30 50 60";
    want("an unknown TV", list(100, HZ_TV_UNKNOWN, 0, 0), all);
    want("no TV on HDMI", list(100, -1, 0, 0), plain);
    want("a TV without FreeSync", list(100, 0, 0, 0), plain);
    want("FreeSync 40 to 120", list(100, 1, 40, 120), all);
    /* the range counts only with a TV that has one (numbers left from the TV before do not) */
    want("a TV without FreeSync, an old range", list(100, 0, 40, 120), plain);
    want("no TV, an old range", list(100, -1, 40, 120), plain);
    /* 35 runs the screen at 70 and 40 at 80: the screen's rate counts, not the game's */
    want("FreeSync 48 to 75", list(100, 1, 48, 75), "0 25 30 35 50 55 60 65 70 75");
    want("FreeSync 48 to 60", list(100, 1, 48, 60), "0 25 30 50 55 60");
    want("FreeSync 40 to 60", list(100, 1, 40, 60), "0 25 30 45 50 55 60");
    /* 45 runs the screen at 45 (only the rates under 45 run it at twice theirs) */
    want("FreeSync 90 to 100", list(100, 1, 90, 100), "0 25 30 50 60 90 95 100");
    /* Quake: 70 at most */
    want("Quake, FreeSync 40 to 120", list(70, 1, 40, 120), "0 25 30 35 40 45 50 55 60 65 70");
    want("Quake, an unknown TV", list(70, HZ_TV_UNKNOWN, 0, 0), "0 25 30 35 40 45 50 55 60 65 70");
    want("Quake, no FreeSync", list(70, 0, 0, 0), plain);
    printf(bad ? "%d FAILED\n" : "hztest: all pass\n", bad);
    return bad != 0;
}
