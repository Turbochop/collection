/* gdtest.c - gdrom.c on a disc folder: gdtest DIR [PATTERN] lists the top folder's files matching
 * PATTERN; gdtest DIR -x PATH OUT copies a file out */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../gdrom.h"

static void show(const char *name, const gd_file *f, void *ctx)
{
    (void)ctx;
    printf("%8u %10u %s\n", f->lba, f->size, name);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    gd *g = gd_open(argv[1]);
    if (!g) {
        printf("no disc in %s\n", argv[1]);
        return 1;
    }
    if (argc == 5 && !strcmp(argv[2], "-x")) {
        size_t n;
        uint8_t *b = gd_load(g, argv[3], &n);
        if (!b) {
            printf("no %s\n", argv[3]);
            return 1;
        }
        FILE *f = fopen(argv[4], "wb");
        fwrite(b, 1, n, f);
        fclose(f);
        printf("%s: %zu bytes\n", argv[3], n);
        free(b);
    } else
        printf("%d files\n", gd_each(g, "", argc > 2 ? argv[2] : "*", show, NULL));
    gd_close(g);
    return 0;
}
