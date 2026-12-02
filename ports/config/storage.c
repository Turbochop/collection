/* storage.c - the MiSTer's drives (storage.h), from /proc/mounts and /dev/disk/by-label */
#define _GNU_SOURCE
#include <dirent.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include "storage.h"

static void room(store *s)
{
    struct statvfs v;
    if (statvfs(s->mount, &v) == 0) {
        s->free = (long long)v.f_bavail * (long long)v.f_frsize;
        s->size = (long long)v.f_blocks * (long long)v.f_frsize;
    } else
        s->free = s->size = -1;
}

/* the label a device has (/dev/disk/by-label/NAME -> ../../sdc1), "" none */
static void label_of(const char *dev, char *out, size_t n)
{
    out[0] = 0;
    const char *b = strrchr(dev, '/');
    b = b ? b + 1 : dev;
    DIR *d = opendir("/dev/disk/by-label");
    struct dirent *e;
    while (d && (e = readdir(d))) {
        char p[512], t[256];
        if (e->d_name[0] == '.')
            continue;
        snprintf(p, sizeof p, "/dev/disk/by-label/%s", e->d_name);
        ssize_t k = readlink(p, t, sizeof t - 1);
        if (k <= 0)
            continue;
        t[k] = 0;
        const char *tb = strrchr(t, '/');
        if (!strcmp(tb ? tb + 1 : t, b)) {
            /* udev writes some characters escaped (\x20 for a space) */
            size_t o = 0;
            for (const char *c = e->d_name; *c && o + 1 < n; c++) {
                unsigned v;
                if (c[0] == '\\' && c[1] == 'x' && sscanf(c + 2, "%2x", &v) == 1)
                    out[o++] = (char)v, c += 3;
                else
                    out[o++] = *c;
            }
            out[o] = 0;
            break;
        }
    }
    if (d)
        closedir(d);
}

int storage_scan(const char *fat, store *s, int max)
{
    int n = 0;
    if (max <= 0)
        return 0;
    /* the card's own: always there */
    memset(&s[0], 0, sizeof s[0]);
    snprintf(s[0].mount, sizeof s[0].mount, "%s", fat);
    snprintf(s[0].name, sizeof s[0].name, "SD card");
    room(&s[0]);
    n = 1;
    if (strcmp(fat, "/media/fat")) {
        /* a test tree: its own top, and PND_TEST_STORES's folders as drives ("PATH=NAME;...") */
        const char *e = getenv("PND_TEST_STORES");
        char list[1024];
        snprintf(list, sizeof list, "%s", e ? e : "");
        for (char *sv, *t = strtok_r(list, ";", &sv); t && n < max; t = strtok_r(NULL, ";", &sv)) {
            char *eq = strchr(t, '=');
            if (!eq)
                continue;
            *eq = 0;
            memset(&s[n], 0, sizeof s[n]);
            snprintf(s[n].mount, sizeof s[n].mount, "%s", t);
            snprintf(s[n].name, sizeof s[n].name, "%s", eq + 1);
            room(&s[n]);
            n++;
        }
        return n;
    }
    FILE *f = fopen("/proc/mounts", "r");
    char line[512];
    while (f && n < max && fgets(line, sizeof line, f)) {
        char dev[128], mnt[128], fs[32];
        if (sscanf(line, "%127s %127s %31s", dev, mnt, fs) != 3)
            continue;
        int usb = !strncmp(mnt, "/media/usb", 10) && mnt[10] >= '0' && mnt[10] <= '9' && !mnt[11];
        int cifs = !strcmp(mnt, "/media/fat/cifs");
        if (!strcmp(mnt, fat)) {
            snprintf(s[0].dev, sizeof s[0].dev, "%s", dev);
            snprintf(s[0].fs, sizeof s[0].fs, "%s", fs);
            continue;
        }
        if (!usb && !cifs)
            continue;
        int dup = 0;                    /* MiSTer mounts a drive twice at times (usb0 and usb2) */
        for (int i = 1; i < n; i++)
            dup |= !strcmp(s[i].dev, dev);
        if (dup)
            continue;
        store *t = &s[n];
        memset(t, 0, sizeof *t);
        snprintf(t->mount, sizeof t->mount, "%s", mnt);
        snprintf(t->dev, sizeof t->dev, "%s", dev);
        snprintf(t->fs, sizeof t->fs, "%s", fs);
        if (cifs)
            snprintf(t->name, sizeof t->name, "Network share");
        else {
            label_of(dev, t->name, sizeof t->name);
            if (!t->name[0])
                snprintf(t->name, sizeof t->name, "USB drive %c", mnt[10]);
        }
        room(t);
        n++;
    }
    if (f)
        fclose(f);
    return n;
}

int storage_of(const store *s, int n, const char *path)
{
    int best = -1;
    size_t bl = 0;
    for (int i = 0; i < n; i++) {
        size_t l = strlen(s[i].mount);
        if (!strncmp(path, s[i].mount, l) && (path[l] == '/' || !path[l]) && l > bl)
            best = i, bl = l;
    }
    return best;
}
