/* oplmus.c - dsda-doom's OPL2 music player as a program of its own, for Pinedra Collection's music
 * player (ports/config/music.c): Heretic's and Hexen's music as the games play it, by the same
 * synthesizer (DOSBox's OPL emulator) and the same driver of the instruments (Chocolate Doom's),
 * with the game's own instruments (the WAD's GENMIDI lump): the player uses OPL for Heretic and
 * Hexen too.
 *
 *     oplmus WAD OFFSET LENGTH [GAIN]
 *
 * The song is the LENGTH bytes at OFFSET in WAD (a music lump: MUS, which dsda-doom's mus2mid turns
 * into MIDI as the engine does, or MIDI); the instruments are WAD's GENMIDI lump. Out on stdout:
 * 48000 Hz, signed 16-bit, stereo, interleaved, until the song has ended and a second more for its
 * last notes to fade. GAIN: the engine's mus_opl_gain (50 its default, 200 as ports/hexen/run.sh
 * sets it). Built by build.sh with the engine, from its files (prboom2/src: MUSIC/oplplayer.c,
 * opl.c, opl_queue.c, dbopl.c, midifile.c, mus2mid.c, memio.c); GPL 2 or later as they are.
 * oplplayer.c is included here for its own state (whether the song's tracks have ended). */
#include "MUSIC/oplplayer.c"
#include "dsda/configuration.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* what the files above ask of the engine */
static byte *genmidi;
static int gain = 200;

int W_GetNumForName(const char *name)
{
    (void)name;
    return 0;
}

const void *W_LumpByNum(int lump)
{
    (void)lump;
    return genmidi;
}

void *Z_Malloc(size_t size) { return malloc(size ? size : 1); }
void Z_Free(void *p) { free(p); }
void *Z_Calloc(size_t n, size_t n2) { return calloc(n ? n : 1, n2 ? n2 : 1); }
void *Z_Realloc(void *p, size_t n) { return realloc(p, n ? n : 1); }

int lprintf(OutputLevels pri, const char *fmt, ...)
{
    (void)pri, (void)fmt;
    return 0;
}

int dsda_IntConfig(dsda_config_identifier_t id)
{
    return id == dsda_config_mus_opl_gain ? gain : 0;
}

static unsigned rd32(const byte *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

static byte *read_at(FILE *f, long off, size_t n)
{
    byte *d = malloc(n ? n : 1);
    if (d && (fseek(f, off, SEEK_SET) != 0 || fread(d, 1, n, f) != n)) {
        free(d);
        d = NULL;
    }
    return d;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "usage: oplmus WAD OFFSET LENGTH [GAIN] > pcm (48 kHz, s16, stereo)\n");
        return 2;
    }
    if (argc > 4)
        gain = atoi(argv[4]);
    FILE *f = fopen(argv[1], "rb");
    byte h[12], *dir = NULL, *song = NULL;
    size_t len = strtoul(argv[3], NULL, 0);
    if (!f || fread(h, 1, 12, f) != 12 || (memcmp(h, "IWAD", 4) && memcmp(h, "PWAD", 4)) || rd32(h + 4) > 65536 ||
        !(dir = read_at(f, rd32(h + 8), rd32(h + 4) * 16u))) {
        fprintf(stderr, "oplmus: %s is no WAD\n", argv[1]);
        return 1;
    }
    for (unsigned i = rd32(h + 4); i-- > 0;)          /* the last GENMIDI counts */
        if (!strncmp((const char *)dir + 16 * i + 8, "GENMIDI", 8)) {
            genmidi = read_at(f, rd32(dir + 16 * i), rd32(dir + 16 * i + 4));
            break;
        }
    song = len > 0 && len < (1u << 20) ? read_at(f, strtol(argv[2], NULL, 0), len) : NULL;
    fclose(f);
    if (!genmidi || !song) {
        fprintf(stderr, "oplmus: no %s in %s\n", genmidi ? "song" : "GENMIDI", argv[1]);
        return 1;
    }
    /* MUS as MIDI, by the engine's own converter */
    void *mid = song;
    size_t midlen = len;
    MEMFILE *out = NULL;
    if (len >= 4 && !memcmp(song, "MUS\x1a", 4)) {
        MEMFILE *in = mem_fopen_read(song, len);
        out = mem_fopen_write();
        if (mus2mid(in, out)) {
            fprintf(stderr, "oplmus: not a song\n");
            return 1;
        }
        mem_get_buf(out, &mid, &midlen);
        mem_fclose(in);
    }
    if (!opl_synth_player.init(48000)) {
        fprintf(stderr, "oplmus: no instruments (GENMIDI)\n");
        return 1;
    }
    opl_synth_player.setvolume(15);
    const void *handle = opl_synth_player.registersong(mid, (unsigned)midlen);
    if (!handle) {
        fprintf(stderr, "oplmus: not a song\n");
        return 1;
    }
    opl_synth_player.play(handle, 0);
    static short buf[1024 * 2];
    int tail = 0;
    while (tail < 48000) {
        opl_synth_player.render(buf, 1024);
        if (fwrite(buf, 4, 1024, stdout) != 1024)
            break;                      /* the reader has gone */
        if (running_tracks <= 0)
            tail += 1024;
    }
    fflush(stdout);
    return 0;
}
