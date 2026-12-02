/* addons.c - Pinedra Collection's add-ons for the games on the Doom engine (addons.h).
 *
 * A WAD starts with its kind ("IWAD" a game's own file, "PWAD" an add-on), the number of its lumps
 * and where their directory lies: 16 bytes a lump (where, how long, an 8-character name). A map is
 * a marker lump of the map's name followed by its lumps: THINGS first in Doom's and Hexen's
 * format, BEHAVIOR among them in Hexen's (after BLOCKMAP, the tenth); TEXTMAP first in UDMF. The
 * directory alone is read (a megawad's: some 100 KB), and what it gave is kept for the file's size
 * and time, so the list opens again without reading the card. */
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <fnmatch.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "addons.h"

#define MAX_LUMPS (1 << 20)

/* a lump's name, upper case, ended */
static void lump_name(const unsigned char *e, char *n)
{
    for (int i = 0; i < 8; i++)
        n[i] = (char)toupper(e[8 + i]);
    n[8] = 0;
}

/* a map's marker: ExMy, MAPxx (MAP100 and up too) */
static int map_marker(const char *n, int *episodes)
{
    if (n[0] == 'E' && isdigit((unsigned char)n[1]) && n[2] == 'M' && isdigit((unsigned char)n[3]) && !n[4]) {
        *episodes = 1;
        return 1;
    }
    if (!strncmp(n, "MAP", 3) && isdigit((unsigned char)n[3]) && isdigit((unsigned char)n[4]) &&
        (!n[5] || (isdigit((unsigned char)n[5]) && !n[6]))) {
        *episodes = 0;
        return 1;
    }
    return 0;
}

static unsigned read_class(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return AM_BAD;
    unsigned char h[12];
    unsigned cls = 0;
    unsigned char *dir = NULL;
    struct stat st;
    if (fstat(fileno(f), &st) != 0 || fread(h, 1, 12, f) != 12 || (memcmp(h, "PWAD", 4) && memcmp(h, "IWAD", 4))) {
        fclose(f);
        return AM_BAD;
    }
    if (!memcmp(h, "IWAD", 4))
        cls |= AM_IWAD;
    uint32_t n = h[4] | h[5] << 8 | h[6] << 16 | (uint32_t)h[7] << 24;
    uint32_t ofs = h[8] | h[9] << 8 | h[10] << 16 | (uint32_t)h[11] << 24;
    if (n > MAX_LUMPS || (long long)ofs + 16LL * n > (long long)st.st_size ||
        !(dir = malloc(16 * (size_t)n + 1)) || fseek(f, (long)ofs, SEEK_SET) != 0 || fread(dir, 16, n, f) != n) {
        free(dir);
        fclose(f);
        return cls | AM_BAD;
    }
    fclose(f);
    for (uint32_t i = 0; i + 1 < n; i++) {
        char name[9], next[9];
        int episodes;
        lump_name(dir + 16 * i, name);
        if (!map_marker(name, &episodes))
            continue;
        lump_name(dir + 16 * (i + 1), next);
        if (!strcmp(next, "TEXTMAP")) {
            cls |= AM_OTHER;
            continue;
        }
        if (strcmp(next, "THINGS"))
            continue;                   /* a lump of a map's name that starts none */
        int hexen = 0;
        for (uint32_t k = i + 2; k < n && k < i + 13; k++) {
            char m[9];
            lump_name(dir + 16 * k, m);
            if (!strcmp(m, "BEHAVIOR"))
                hexen = 1;
            if (map_marker(m, &(int){ 0 }))
                break;
        }
        cls |= episodes ? (hexen ? AM_OTHER : AM_DOOM_E) : (hexen ? AM_HEXEN_M : AM_DOOM_M);
    }
    free(dir);
    return cls;
}

/* what read_class gave, by path, size and time */
#define NCACHE 128
static struct { char path[600]; long long size, mtime; unsigned cls; } cache[NCACHE];
static int ncache, cnext;

unsigned addon_class(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0)
        return AM_BAD;
    for (int i = 0; i < ncache; i++)
        if (cache[i].size == (long long)st.st_size && cache[i].mtime == (long long)st.st_mtime &&
            !strcmp(cache[i].path, path))
            return cache[i].cls;
    unsigned cls = read_class(path);
    if (strlen(path) < sizeof cache[0].path) {
        int i = ncache < NCACHE ? ncache++ : cnext++ % NCACHE;
        snprintf(cache[i].path, sizeof cache[i].path, "%s", path);
        cache[i].size = (long long)st.st_size, cache[i].mtime = (long long)st.st_mtime, cache[i].cls = cls;
    }
    return cls;
}

static int ends(const char *s, const char *end)
{
    size_t a = strlen(s), b = strlen(end);
    return a > b && !strcasecmp(s + a - b, end);
}

static int is_patch(const char *s) { return ends(s, ".deh") || ends(s, ".bex"); }

/* a WAD's classes fit a game whose maps are want: maps of its kind, or none at all */
static int fits(unsigned cls, unsigned want)
{
    if (cls & (AM_IWAD | AM_BAD))
        return 0;
    if (!(cls & (AM_DOOM_E | AM_DOOM_M | AM_HEXEN_M | AM_OTHER)))
        return 1;
    return (cls & want) != 0;
}

/* the 2024 edition's files PrBoom+ does not play (a player may copy its folder whole) */
static int not_offered(const char *name)
{
    static const char *const no[] = { "id1*.wad", "id24*.wad", "iddm*.wad", "extras.wad" };
    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++)
        if (!fnmatch(no[i], name, FNM_CASEFOLD))
            return 1;
    return 0;
}

/* a folder: every WAD in it loads, so none may be a game's own or unreadable; their maps together
 * must fit, or there are none and a WAD or (deh) a patch is there */
static int folder_fits(const char *p, unsigned want, int deh)
{
    DIR *d = opendir(p);
    if (!d)
        return 0;
    unsigned all = 0;
    int wads = 0, patches = 0, bad = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.')
            continue;
        char q[1600];
        snprintf(q, sizeof q, "%s/%s", p, e->d_name);
        if (ends(e->d_name, ".wad")) {
            unsigned c = addon_class(q);
            bad |= (c & (AM_IWAD | AM_BAD)) != 0;
            all |= c, wads++;
        } else if (is_patch(e->d_name))
            patches++;
    }
    closedir(d);
    if (bad || (!wads && !(deh && patches)))
        return 0;
    return fits(all, want);
}

/* a patch with a WAD of its name beside it: that WAD's (not an add-on of its own) */
static int patch_of_wad(const char *dir, const char *name)
{
    size_t b = strlen(name) - 4;
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    int found = 0;
    while (!found && (e = readdir(d)))
        found = strlen(e->d_name) == b + 4 && ends(e->d_name, ".wad") && !strncasecmp(e->d_name, name, b);
    closedir(d);
    return found;
}

void addon_label(const char *name, char *out, size_t n)
{
    static const struct { const char *file, *title; } KNOWN[] = {
        { "nerve.wad", "No Rest for the Living" },
        { "masterlevels.wad", "Master Levels" },
        { "sigil.wad", "Sigil" },
        { "sigil2.wad", "Sigil II" },
    };
    for (size_t i = 0; i < sizeof KNOWN / sizeof KNOWN[0]; i++)
        if (!strcasecmp(name, KNOWN[i].file)) {
            snprintf(out, n, "%s", KNOWN[i].title);
            return;
        }
    size_t len = strlen(name);
    if (ends(name, ".wad") || is_patch(name))
        len -= 4;
    if (len > 40) {                     /* the menu's boxes stay inside a 640 x 480 screen: cut, at a
                                         * space where one is near the end */
        size_t cut = 37;
        for (size_t i = 37; i > 24; i--)
            if (name[i] == ' ') {
                cut = i;
                break;
            }
        snprintf(out, n, "%.*s...", (int)cut, name);
    } else
        snprintf(out, n, "%.*s", (int)len, name);
}

static int by_label(const void *a, const void *b)
{
    const addon *x = a, *y = b;
    int c = strcasecmp(x->label, y->label);
    return c ? c : strcmp(x->name, y->name);
}

int addons_list(const char *dir, unsigned want, int deh, addon *out, int max)
{
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    int n = 0;
    struct dirent *e;
    while (n < max && (e = readdir(d))) {
        const char *nm = e->d_name;
        if (nm[0] == '.' || strlen(nm) >= ADDON_NAME)
            continue;                   /* (and the ._ files a Mac leaves) */
        char p[1200];
        struct stat st;
        snprintf(p, sizeof p, "%s/%s", dir, nm);
        if (stat(p, &st) != 0)
            continue;
        int ok;
        if (S_ISDIR(st.st_mode))
            ok = folder_fits(p, want, deh);
        else if (ends(nm, ".wad"))
            ok = !not_offered(nm) && fits(addon_class(p), want);
        else if (is_patch(nm))
            ok = deh && !patch_of_wad(dir, nm);
        else
            continue;
        if (!ok)
            continue;
        snprintf(out[n].name, sizeof out[n].name, "%s", nm);
        addon_label(nm, out[n].label, sizeof out[n].label);
        n++;
    }
    closedir(d);
    qsort(out, (size_t)n, sizeof *out, by_label);
    return n;
}
