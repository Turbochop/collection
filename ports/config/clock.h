/* clock.h - Pinedra Collection's test of a processor clock (clock.c, 0.22.0): the clock a player
 * chooses (Settings, General, "Processor clock"; the question at the first start) is kept only
 * after the board has run it for a while without a fault */
#ifndef PND_CLOCK_H
#define PND_CLOCK_H

/* the ARM's clock now, MHz, through the driver (0: no driver call, the PC's GL) */
int clock_now(void);

/* the test of TARGET MHz (1000 or 1200), from GOOD MHz (the clock the player has now, which counts
 * as passed): each step above GOOD in turn (1200 through 1000), STEP seconds each, both cores
 * loaded. While a step runs, DIR/clock_test holds "STEP GOOD" on the card: a board that freezes
 * leaves it, and the next start finds it (clock_left). 0 when it could not start */
int clock_test_start(const char *dir, int good, int target);

/* the test's state: 0 running, 1 passed, 2 calculation errors, 3 the clock could not be set,
 * 4 stopped by the player, -1 none. *step the clock being tested (or the one that failed),
 * *good the highest passed, *k the share done (0..1) */
int clock_test_state(int *step, int *good, float *k);
/* stop it (B): the clock back, nothing kept */
void clock_test_stop(void);
/* the result taken: the state back to none */
void clock_test_done(void);

/* a test that did not end, found at the start (DIR/clock_test): 1 with the clock it tested and the
 * last passed, the file removed and the clock put back to the board's own; 0 none */
int clock_left(const char *dir, int *step, int *good);

#endif
