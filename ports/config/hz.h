/* hz.h - which of Frame rate's options Pinedra Collection offers for the TV on HDMI (config.c; the host
 * check tests/hztest.c). The rule is the driver's (its hz_tick): for N frames a
 * second the screen runs at N, at twice N under 45; 50 and 60 are standard modes every TV takes,
 * and any other needs the screen's rate inside the TV's FreeSync range. */
#ifndef PND_CONFIG_HZ_H
#define PND_CONFIG_HZ_H

#define HZ_TV_UNKNOWN (-2)              /* not asked yet, or a driver that cannot tell */
/* the TV: HZ_TV_UNKNOWN, -1 none on HDMI, 0 one without FreeSync, 1 one with the range lo to hi */

/* the screen's rate for n frames a second */
static inline int hz_screen(int n) { return n < 45 ? 2 * n : n; }

/* n frames a second (0: the screen's own) is offered: not above the game's own limit top, and a
 * rate the driver would set on this TV. An unknown TV is offered everything, as before 0.7.6 */
static inline int hz_offered(int n, int top, int tv, int lo, int hi)
{
    int mode = hz_screen(n);
    if (n > top)
        return 0;
    if (n == 0 || mode == 50 || mode == 60 || tv == HZ_TV_UNKNOWN)
        return 1;
    return tv == 1 && mode >= lo && mode <= hi;
}

#endif
