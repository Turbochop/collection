/* Dark Forces GOB archives. Each directory entry has a data offset, length and
 * 13-byte DOS name. Keep only the directory in memory for the picture and music scans. */
#ifndef DF_GOB_H
#define DF_GOB_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[14];
    unsigned off, len;
} df_entry;

static df_entry *df_directory(FILE *f, unsigned *count)
{
    uint8_t h[8], row[21];
    long end;
    *count = 0;
    if (fseek(f, 0, SEEK_END) || (end = ftell(f)) < 12 || fseek(f, 0, SEEK_SET) ||
        fread(h, 1, 8, f) != 8 || memcmp(h, "GOB\n", 4))
        return NULL;
    unsigned dir = rd32(h + 4);
    if (dir < 8 || dir > (unsigned long)end - 4 || fseek(f, dir, SEEK_SET) || fread(h, 1, 4, f) != 4)
        return NULL;
    unsigned n = rd32(h);
    if (!n || n > 65536 || n > (end - dir - 4) / 21)
        return NULL;
    df_entry *entries = calloc(n, sizeof *entries);
    if (!entries)
        return NULL;
    for (unsigned i = 0; i < n; i++) {
        if (fread(row, 1, 21, f) != 21) {
            free(entries);
            return NULL;
        }
        unsigned off = rd32(row), len = rd32(row + 4);
        if (off < 8 || off > dir || len > dir - off)
            continue;
        df_entry *e = &entries[(*count)++];
        memcpy(e->name, row + 8, 13);
        e->off = off;
        e->len = len;
    }
    return entries;
}
#endif
