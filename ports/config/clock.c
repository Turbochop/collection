/* clock.c - Pinedra Collection's test of a processor clock (0.22.0): a question at a new release's
 * first start, after the changelog, explains why 1000 MHz is worth running (or more, on a board that
 * takes it, with cooling to match), and a setting in Collection's settings chooses the clock for
 * every title.
 *
 * The MiSTer's ARM runs at 800 MHz as it comes; the driver can run it at 1000 or 1200 for a program
 * (driver 0.5.17), and from driver 0.5.57 on it takes the player's choice in all.cfg (cpu_mhz=) for
 * Collection's games (0.5.59: only those). Not every board takes those clocks: one board tested
 * freezes at 1200 the instant it switches, and some boards in the forum freeze at 1000. A clock in
 * the settings that freezes the board would freeze every game's start, so a clock is kept only after
 * a test:
 *
 *   - Two workers, one on each core, repeat the same round of work: an 8 MB buffer filled by an
 *     integer series (past the caches, into the DDR), a walk of 256 K dependent places in it (each
 *     word chooses the next), a chaotic float series on 4096 values (the logistic map: a bit
 *     wrong anywhere changes all that follows) and a sum over the buffer. Its result, one 64-bit
 *     number, is first worked out at the board's own clock (the reference), then at the clock
 *     tested, again and again for STEP_SECS: any round with another result is a calculation
 *     error. Collection's own drawing goes on beside them (the driver thread, the core).
 *     7-Zip's benchmark was tried first: its default run took the A9 over five minutes and 444 MB
 *     of the MiSTer's 491, and one pass with a 1 MB dictionary still had not ended after two.
 *   - Before each step, DIR/clock_test is written and flushed to the card: "STEP GOOD". A board that
 *     freezes is turned off and on, and the next start finds the file (clock_left): the player's
 *     clock goes to GOOD, the last passed.
 *   - The clock is set and read through the driver's pnd_gl_cpu_set and pnd_gl_cpu_mhz (dlsym: the
 *     PC's GL has neither), and put back to the board's own clock when the test ends however it
 *     ends: Collection itself runs at the clock it found (run.sh: PND_CPU_FORCE=0). */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "clock.h"

#define STEP_SECS 30
#define BUF_WORDS (2u << 20)            /* 8 MB a worker */
#define WALK (1 << 18)
#define FLOATS 4096
#define FLOAT_ITERS 64

static int (*get_mhz)(void), (*set_mhz)(int);

static int resolve(void)
{
    if (!get_mhz) {
        *(void **)&get_mhz = dlsym(RTLD_DEFAULT, "pnd_gl_cpu_mhz");
        *(void **)&set_mhz = dlsym(RTLD_DEFAULT, "pnd_gl_cpu_set");
    }
    return get_mhz && set_mhz;
}

int clock_now(void)
{
    return resolve() ? get_mhz() : 0;
}

static double now_s(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

/* one round of the work above, its result */
static uint64_t round_work(uint32_t *buf, float *fl, uint32_t seed)
{
    uint32_t x = seed * 2654435761u + 1;
    for (uint32_t i = 0; i < BUF_WORDS; i++) {
        x = x * 1664525u + 1013904223u;
        buf[i] = x;
    }
    uint64_t h = 1469598103934665603ull;
    uint32_t p = 0;
    for (uint32_t i = 0; i < WALK; i++) {
        uint32_t v = buf[p];
        h = (h ^ v) * 1099511628211ull;
        buf[p] = v + i;
        p = (v ^ (uint32_t)(h >> 32)) & (BUF_WORDS - 1);
    }
    for (int i = 0; i < FLOATS; i++)
        fl[i] = 0.05f + 0.9f * (float)(buf[i] >> 8) / 16777216.0f;
    for (int r = 0; r < FLOAT_ITERS; r++)
        for (int i = 0; i < FLOATS; i++)
            fl[i] = 3.99f * fl[i] * (1.0f - fl[i]);
    for (int i = 0; i < FLOATS; i++) {
        uint32_t b;
        memcpy(&b, &fl[i], 4);
        h = (h ^ b) * 1099511628211ull;
    }
    for (uint32_t i = 0; i < BUF_WORDS; i++)
        h += (uint64_t)buf[i] * (i | 1);
    return h;
}

/* the test's state, shared with Collection's frame (clock_test_state) */
static _Atomic int st = -1, st_step, st_good, st_stop;
static _Atomic int w_bad;               /* a worker found another result */
static _Atomic int w_run;               /* the workers repeat their rounds while 1 */
static _Atomic float st_k;
static char marker[1100];
static int t_good, t_target, t_base;

typedef struct {
    int core;
    uint64_t ref;
    uint32_t *buf;
    float *fl;
} worker;

static void *work(void *arg)
{
    worker *w = arg;
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(w->core, &set);
    pthread_setaffinity_np(pthread_self(), sizeof set, &set);
    while (atomic_load(&w_run))
        if (round_work(w->buf, w->fl, 0x5EED + (uint32_t)w->core) != w->ref)
            atomic_store(&w_bad, 1);
    return NULL;
}

/* the file that says a step runs, on the card for good before the clock changes */
static int marker_put(int step, int good)
{
    int fd = open(marker, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return 0;
    char t[32];
    int n = snprintf(t, sizeof t, "%d %d\n", step, good);
    int ok = write(fd, t, (size_t)n) == n && fsync(fd) == 0;
    close(fd);
    sync();
    return ok;
}

static void marker_drop(void)
{
    unlink(marker);
    sync();
}

static void *tester(void *arg)
{
    (void)arg;
    worker w[2];
    int ok = 1, result = 1;
    for (int c = 0; c < 2; c++) {
        w[c].core = c;
        w[c].buf = malloc(BUF_WORDS * sizeof(uint32_t));
        w[c].fl = malloc(FLOATS * sizeof(float));
        ok &= w[c].buf && w[c].fl;
    }
    if (!ok)
        result = 3;
    else {
        /* the reference at the board's own clock */
        for (int c = 0; c < 2; c++)
            w[c].ref = round_work(w[c].buf, w[c].fl, 0x5EED + (uint32_t)c);
        int steps[2], ns = 0;
        for (int m = 1000; m <= 1200; m += 200)
            if (m > t_good && m <= t_target)
                steps[ns++] = m;
        for (int i = 0; i < ns && result == 1; i++) {
            int step = steps[i];
            atomic_store(&st_step, step);
            if (!marker_put(step, atomic_load(&st_good))) {
                result = 3;
                break;
            }
            if (set_mhz(step) != step || get_mhz() != step) {
                result = 3;
                break;
            }
            atomic_store(&w_bad, 0);
            atomic_store(&w_run, 1);
            pthread_t th[2];
            int made = 0;
            for (int c = 0; c < 2; c++)
                made += pthread_create(&th[c], NULL, work, &w[c]) == 0;
            double t0 = now_s();
            while (now_s() - t0 < STEP_SECS && !atomic_load(&w_bad) && !atomic_load(&st_stop)) {
                atomic_store(&st_k, (float)((i + (now_s() - t0) / STEP_SECS) / ns));
                usleep(100000);
            }
            atomic_store(&w_run, 0);
            for (int c = 0; c < made; c++)
                pthread_join(th[c], NULL);
            if (made < 2)
                result = 3;
            else if (atomic_load(&w_bad))
                result = 2;
            else if (atomic_load(&st_stop))
                result = 4;
            else
                atomic_store(&st_good, step);
        }
    }
    set_mhz(t_base);
    marker_drop();
    for (int c = 0; c < 2; c++)
        free(w[c].buf), free(w[c].fl);
    atomic_store(&st_k, 1);
    atomic_store(&st, result);
    return NULL;
}

int clock_test_start(const char *dir, int good, int target)
{
    if (atomic_load(&st) == 0 || !resolve() || target <= good)
        return 0;
    snprintf(marker, sizeof marker, "%s/clock_test", dir);
    t_good = good, t_target = target, t_base = get_mhz();
    if (t_base <= 0)
        t_base = 800;
    atomic_store(&st_good, good);
    atomic_store(&st_step, good < 1000 ? 1000 : 1200);
    atomic_store(&st_k, 0);
    atomic_store(&st_stop, 0);
    atomic_store(&st, 0);
    pthread_t t;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    int made = pthread_create(&t, &at, tester, NULL) == 0;
    pthread_attr_destroy(&at);
    if (!made)
        atomic_store(&st, -1);
    return made;
}

int clock_test_state(int *step, int *good, float *k)
{
    *step = atomic_load(&st_step), *good = atomic_load(&st_good), *k = atomic_load(&st_k);
    return atomic_load(&st);
}

void clock_test_stop(void)
{
    atomic_store(&st_stop, 1);
}

void clock_test_done(void)
{
    if (atomic_load(&st) > 0)
        atomic_store(&st, -1);
}

int clock_left(const char *dir, int *step, int *good)
{
    char p[1100];
    snprintf(p, sizeof p, "%s/clock_test", dir);
    FILE *f = fopen(p, "r");
    if (!f)
        return 0;
    int n = fscanf(f, "%d %d", step, good);
    fclose(f);
    unlink(p);
    sync();
    if (n != 2 || (*good != 800 && *good != 1000))
        *step = 1000, *good = 800;
    /* a test that ended without its end (a freeze, or Collection stopped) may have left the clock
     * up: back to the board's own */
    if (resolve() && get_mhz() > 800)
        set_mhz(800);
    return 1;
}
