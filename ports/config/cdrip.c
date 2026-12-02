/* cdrip.c - The audio tracks of a CD image (a cue sheet and its one BINARY file, 2352-byte sectors,
 * GOG's game.cue and game.gog) as Ogg Vorbis files, for Pinedra Collection's install of a game's CD
 * music (install.c): the MiSTer has no encoder of its own. Built by build.sh with libvorbis.
 *
 *     cdrip [-j JOBS] CUE OUTDIR [QUALITY]
 *
 * QUALITY: libvorbis' VBR quality, -0.1 to 1.0 (0.4 without: about 128 kbit/s; 3 times real time
 * on the MiSTer's A9 with a game beside it). Each AUDIO track N becomes OUTDIR/trackNN.ogg
 * (written as .part, then renamed), from its INDEX 01 to the next track's (or the file's end).
 * JOBS: encoders at once (processes, the tracks shared out longest first; 1 without), one a core.
 * Progress on stdout for Config's gauge: "total SECTORS" first, then "+SECTORS trackNN" as they
 * are done, about once a second each (a line is one write: the encoders' lines do not mix). Exit
 * status 0 when every audio track is there. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <vorbis/vorbisenc.h>

#define SECTOR 2352
#define MAXTRACKS 99

static struct {
    int num, audio;
    long start, end;            /* INDEX 01's sector, the next track's */
    int job;                    /* the encoder it goes to */
} tracks[MAXTRACKS];
static int ntracks;

static int parse_cue(const char *cue, char *bin, size_t n)
{
    FILE *f = fopen(cue, "r");
    if (!f)
        return 0;
    char line[512], name[400];
    bin[0] = 0;
    while (fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ' || *s == '\t')
            s++;
        int num, mm, ss, ff;
        char mode[32];
        if (sscanf(s, "FILE \"%399[^\"]\"", name) == 1) {
            /* beside the cue sheet */
            const char *slash = strrchr(cue, '/');
            if (slash)
                snprintf(bin, n, "%.*s/%s", (int)(slash - cue), cue, name);
            else
                snprintf(bin, n, "%s", name);
        } else if (sscanf(s, "TRACK %d %31s", &num, mode) == 2 && ntracks < MAXTRACKS) {
            tracks[ntracks].num = num;
            tracks[ntracks].audio = !strcmp(mode, "AUDIO");
            tracks[ntracks].start = -1;
            ntracks++;
        } else if (sscanf(s, "INDEX 01 %d:%d:%d", &mm, &ss, &ff) == 3 && ntracks) {
            tracks[ntracks - 1].start = ((long)mm * 60 + ss) * 75 + ff;
        }
    }
    fclose(f);
    return bin[0] && ntracks > 0;
}

/* one track's sectors [first, end) of the image into path */
static int encode(FILE *img, long first, long end, const char *path, float q, int num)
{
    char part[1110];
    snprintf(part, sizeof part, "%s.part", path);
    FILE *out = fopen(part, "wb");
    if (!out)
        return 0;
    vorbis_info vi;
    vorbis_comment vc;
    vorbis_dsp_state vd;
    vorbis_block vb;
    ogg_stream_state os;
    ogg_page og;
    ogg_packet op, hc, hcc;
    vorbis_info_init(&vi);
    if (vorbis_encode_init_vbr(&vi, 2, 44100, q)) {
        fclose(out);
        return 0;
    }
    vorbis_comment_init(&vc);
    char tn[16];
    snprintf(tn, sizeof tn, "%d", num);
    vorbis_comment_add_tag(&vc, "TRACKNUMBER", tn);
    vorbis_analysis_init(&vd, &vi);
    vorbis_block_init(&vd, &vb);
    ogg_stream_init(&os, num);
    vorbis_analysis_headerout(&vd, &vc, &op, &hc, &hcc);
    ogg_stream_packetin(&os, &op);
    ogg_stream_packetin(&os, &hc);
    ogg_stream_packetin(&os, &hcc);
    while (ogg_stream_flush(&os, &og)) {
        fwrite(og.header, 1, (size_t)og.header_len, out);
        fwrite(og.body, 1, (size_t)og.body_len, out);
    }
    fseek(img, first * SECTOR, SEEK_SET);
    static unsigned char buf[SECTOR * 75];       /* a second of audio */
    long left = end - first, told = 0;
    time_t shown = time(NULL);
    int eos = 0, ok = 1;
    while (!eos) {
        long secs = left < 75 ? left : 75;
        size_t got = secs > 0 ? fread(buf, SECTOR, (size_t)secs, img) : 0;
        if (secs > 0 && got == 0) {
            ok = 0;                                 /* the image is shorter than its cue sheet */
            got = 0;
        }
        left -= (long)got;
        told += (long)got;
        long frames = (long)got * SECTOR / 4;
        if (frames == 0) {
            vorbis_analysis_wrote(&vd, 0);
        } else {
            float **b = vorbis_analysis_buffer(&vd, (int)frames);
            for (long i = 0; i < frames; i++) {
                /* little-endian 16-bit stereo, as a CD's audio */
                b[0][i] = (short)(buf[4 * i] | buf[4 * i + 1] << 8) / 32768.f;
                b[1][i] = (short)(buf[4 * i + 2] | buf[4 * i + 3] << 8) / 32768.f;
            }
            vorbis_analysis_wrote(&vd, (int)frames);
        }
        while (vorbis_analysis_blockout(&vd, &vb) == 1) {
            vorbis_analysis(&vb, NULL);
            vorbis_bitrate_addblock(&vb);
            while (vorbis_bitrate_flushpacket(&vd, &op)) {
                ogg_stream_packetin(&os, &op);
                while (!eos && ogg_stream_pageout(&os, &og)) {
                    fwrite(og.header, 1, (size_t)og.header_len, out);
                    fwrite(og.body, 1, (size_t)og.body_len, out);
                    eos = ogg_page_eos(&og);
                }
            }
        }
        if (time(NULL) != shown) {
            shown = time(NULL);
            printf("+%ld track%02d\n", told, num);
            fflush(stdout);
            told = 0;
        }
    }
    ogg_stream_clear(&os);
    vorbis_block_clear(&vb);
    vorbis_dsp_clear(&vd);
    vorbis_comment_clear(&vc);
    vorbis_info_clear(&vi);
    if (fclose(out) || !ok || rename(part, path)) {
        remove(part);
        return 0;
    }
    printf("+%ld track%02d\n", told, num);
    fflush(stdout);
    return 1;
}

/* the tracks of one encoder, in their order on the CD */
static int run_job(FILE *img, const char *outdir, float q, int job)
{
    for (int i = 0; i < ntracks; i++) {
        if (tracks[i].job != job)
            continue;
        char path[1100];
        snprintf(path, sizeof path, "%s/track%02d.ogg", outdir, tracks[i].num);
        if (!encode(img, tracks[i].start, tracks[i].end, path, q, tracks[i].num)) {
            fprintf(stderr, "cdrip: track %d into %s failed\n", tracks[i].num, path);
            return 0;
        }
    }
    return 1;
}

int main(int argc, char **argv)
{
    int jobs = 1, a = 1;
    if (argc > 2 && !strcmp(argv[1], "-j")) {
        jobs = atoi(argv[2]);
        a = 3;
    }
    if (argc - a < 2 || jobs < 1 || jobs > 8) {
        fprintf(stderr, "usage: cdrip [-j JOBS] CUE OUTDIR [QUALITY]\n");
        return 2;
    }
    const char *cue = argv[a], *outdir = argv[a + 1];
    float q = argc - a > 2 ? (float)atof(argv[a + 2]) : 0.4f;
    char bin[1024];
    if (!parse_cue(cue, bin, sizeof bin)) {
        fprintf(stderr, "cdrip: %s is not a cue sheet with a FILE and tracks\n", cue);
        return 1;
    }
    FILE *img = fopen(bin, "rb");
    if (!img) {
        fprintf(stderr, "cdrip: %s: %s\n", bin, strerror(errno));
        return 1;
    }
    fseek(img, 0, SEEK_END);
    long sectors = ftell(img) / SECTOR;
    fclose(img);
    /* the audio tracks, shared out longest first to the encoder with the least so far */
    long total = 0, load[8] = { 0 };
    for (int i = 0; i < ntracks; i++) {
        tracks[i].end = i + 1 < ntracks ? tracks[i + 1].start : sectors;
        tracks[i].job = -1;
        if (tracks[i].audio && tracks[i].start >= 0 && tracks[i].end > tracks[i].start)
            total += tracks[i].end - tracks[i].start;
    }
    for (;;) {
        int best = -1;
        for (int i = 0; i < ntracks; i++)
            if (tracks[i].audio && tracks[i].job < 0 && tracks[i].start >= 0 && tracks[i].end > tracks[i].start &&
                (best < 0 || tracks[i].end - tracks[i].start > tracks[best].end - tracks[best].start))
                best = i;
        if (best < 0)
            break;
        int j = 0;
        for (int k = 1; k < jobs; k++)
            if (load[k] < load[j])
                j = k;
        tracks[best].job = j;
        load[j] += tracks[best].end - tracks[best].start;
    }
    if (!total) {
        fprintf(stderr, "cdrip: %s has no audio tracks\n", cue);
        return 1;
    }
    printf("total %ld\n", total);
    fflush(stdout);
    pid_t pids[8];
    for (int j = 0; j < jobs; j++) {
        pids[j] = fork();
        if (pids[j] < 0) {
            fprintf(stderr, "cdrip: %s\n", strerror(errno));
            return 1;
        }
        if (pids[j] == 0) {
            FILE *f = fopen(bin, "rb");
            _exit(f && run_job(f, outdir, q, j) ? 0 : 1);
        }
    }
    int bad = 0;
    for (int j = 0; j < jobs; j++) {
        int st;
        if (waitpid(pids[j], &st, 0) < 0 || !WIFEXITED(st) || WEXITSTATUS(st))
            bad = 1;
    }
    return bad;
}
