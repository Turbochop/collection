/* storage.h - the MiSTer's drives Pinedra's games can live on: the SD card's data partition
 * (/media/fat), the USB drives MiSTer mounts at /media/usb0 to usb7 (one drive mounted twice is
 * named once) and a network share at /media/fat/cifs; each with its name and its room. */
#ifndef PND_STORAGE_H
#define PND_STORAGE_H

#define STORE_MAX 10

typedef struct {
    char mount[128];            /* where it is mounted */
    char dev[128];              /* its device (/dev/sdc1) */
    char fs[32];                /* its file system (exfat, ext4, vfat, cifs, ...) */
    char name[64];              /* "SD card", the drive's label ("GAMES"), "USB drive 2", "Network share" */
    long long free, size;       /* bytes */
} store;

/* the drives there now, the SD card first; FAT: the card's top (/media/fat, a test tree's own) */
int storage_scan(const char *fat, store *s, int max);
/* the drive a path lies on (the longest mount that holds it), -1 none */
int storage_of(const store *s, int n, const char *path);

#endif
