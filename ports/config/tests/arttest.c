/* arttest.c - art.c's pictures from a tree of Pinedra's files (the card's /media/fat/pinedra or a
 * copy): each ID=DIR given is made from ROOT/DIR and written as OUT/ID.ppm, with the time it took.
 *
 *     cc -O2 -I STB_DIR -o arttest tests/arttest.c art.c -lm
 *     ./arttest /media/fat/pinedra /tmp/art quake=quake q2=q2 doom=doom ...
 *
 * With ART_CACHE=DIR in the environment through art_get and that folder of kept pictures.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../art.h"

static double secs(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "usage: arttest ROOT OUT ID=DIR ...\n");
        return 2;
    }
    static uint8_t px[ART_W * ART_H * 4];
    int bad = 0;
    double all = secs();
    for (int i = 3; i < argc; i++) {
        char id[64], dir[1024], path[1200];
        const char *eq = strchr(argv[i], '=');
        if (!eq || eq - argv[i] >= (int)sizeof id)
            return 2;
        snprintf(id, sizeof id, "%.*s", (int)(eq - argv[i]), argv[i]);
        snprintf(dir, sizeof dir, "%s/%s", argv[1], eq + 1);
        double t = secs();
        const char *cache = getenv("ART_CACHE");
        int ok = cache ? art_get(cache, dir, id, px) : art_make(dir, id, px);
        t = secs() - t;
        printf("%-12s %s %6.1f ms\n", id, ok ? "ok  " : "NONE", t * 1000);
        if (!ok) {
            bad++;
            continue;
        }
        snprintf(path, sizeof path, "%s/%s.ppm", argv[2], id);
        FILE *f = fopen(path, "wb");
        if (!f)
            return 1;
        fprintf(f, "P6\n%d %d\n255\n", ART_W, ART_H);
        for (int k = 0; k < ART_W * ART_H; k++)
            fwrite(px + 4 * k, 1, 3, f);
        fclose(f);
    }
    printf("all: %.1f ms, %d without a picture\n", (secs() - all) * 1000, bad);
    return 0;
}
