// pmvis.cpp - a C entry to projectM 2.2.1 for Pinedra Collection's visualizer (ports/config: the
// Music Player's Visualizer button). Built into libprojectM.so.2 with the library (build.sh);
// Collection opens it with dlopen when the visualizer opens first, so that Collection starts and
// runs without it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include "projectM.hpp"

// The presets come as one tar file (pinedra/projectm/presets.tar): as files, 649 of 5 KB each took 82
// MB on an SD card whose exFAT gives each file 128 KB. It is unpacked into /tmp (the MiSTer's RAM),
// each .milk file by its own name, when the visualizer opens first; returns that folder, "" when
// nothing came out of it. GNU's tar: a name over 100 bytes comes in a record of its own before its
// file's (type L, "././@LongLink")
static std::string unpack(const char *tar)
{
    const char *dir = "/tmp/pinedra-projectm";
    mkdir(dir, 0755);
    // what an earlier set left there (an update without a restart of the MiSTer) goes first
    if (DIR *d = opendir(dir)) {
        while (struct dirent *e = readdir(d))
            if (e->d_name[0] != '.')
                unlink((std::string(dir) + "/" + e->d_name).c_str());
        closedir(d);
    }
    FILE *f = fopen(tar, "rb");
    if (!f)
        return "";
    unsigned char h[512];
    int n = 0;
    std::string longname;
    while (fread(h, 1, 512, f) == 512 && h[0]) {
        char sz[13];
        memcpy(sz, h + 124, 12);
        sz[12] = 0;
        long size = strtol(sz, NULL, 8);
        long padded = (size + 511) / 512 * 512;
        if (h[156] == 'L' && size > 0 && size < 4096) {
            // the next file's long name
            std::string ln((size_t)padded, '\0');
            if (fread(&ln[0], 1, (size_t)padded, f) != (size_t)padded)
                break;
            longname = ln.c_str();
            continue;
        }
        char name[101];
        memcpy(name, h, 100);
        name[100] = 0;
        std::string full = longname.empty() ? std::string(name) : longname;
        longname.clear();
        const char *base = strrchr(full.c_str(), '/');
        base = base ? base + 1 : full.c_str();
        size_t bl = strlen(base);
        bool milk = (h[156] == '0' || h[156] == 0) && bl > 5 && !strcmp(base + bl - 5, ".milk") && base[0] != '.';
        if (milk && size > 0 && size < (1 << 20)) {
            std::string out = std::string(dir) + "/" + base;
            char *buf = (char *)malloc((size_t)padded);
            FILE *o = buf && fread(buf, 1, (size_t)padded, f) == (size_t)padded ? fopen(out.c_str(), "wb") : NULL;
            if (o) {
                fwrite(buf, 1, (size_t)size, o);
                fclose(o);
                n++;
            }
            free(buf);
            if (!o)
                break;
        } else if (fseek(f, padded, SEEK_CUR) != 0)
            break;
    }
    fclose(f);
    return n ? dir : "";
}

extern "C" {

// a projectM drawing into the current GL context's window of w x h, the presets of the folder
// presets or of the tar file presets (*.tar: unpack), shuffled, each about secs seconds, 5 s blends;
// its warp mesh mx x my, its texture tex
void *pmv_create(int w, int h, const char *presets, int mx, int my, int tex, int secs)
{
    size_t pl = strlen(presets);
    std::string folder = pl > 4 && !strcmp(presets + pl - 4, ".tar") ? unpack(presets) : std::string(presets);
    if (folder.empty())
        return NULL;
    projectM::Settings s;
    s.meshX = mx, s.meshY = my, s.fps = 60, s.textureSize = tex, s.windowWidth = w, s.windowHeight = h;
    s.presetURL = folder;
    s.titleFontURL = s.menuFontURL = "";
    // a blend of 5 s into the next preset (projectM's own 10 s would blend half of a preset's 20 s):
    // it draws both presets meanwhile. A change by a key stays a cut
    s.smoothPresetDuration = 5, s.presetDuration = secs;
    // a cut on a loud beat only when the music jumps a lot (projectM's 1 cuts every few seconds)
    s.beatSensitivity = 10, s.aspectCorrection = true, s.easterEgg = 0;
    s.shuffleEnabled = true, s.softCutRatingsEnabled = false;
    projectM *pm = new projectM(s);
    if (pm->getPlaylistSize() == 0) {
        delete pm;
        return NULL;
    }
    pm->selectRandom(true);
    return pm;
}

// frames of 16-bit stereo, interleaved
void pmv_pcm(void *p, const short *stereo, int frames)
{
    ((projectM *)p)->pcm()->addPCM16Data(stereo, (short)frames);
}

void pmv_render(void *p) { ((projectM *)p)->renderFrame(); }

void pmv_resize(void *p, int w, int h) { ((projectM *)p)->projectM_resetGL(w, h); }

// another preset at once: dir > 0 the next, < 0 the one before
void pmv_step(void *p, int dir)
{
    projectM *pm = (projectM *)p;
    if (dir > 0)
        pm->selectRandom(true);
    else
        pm->selectPrevious(true);
}

// the preset's name (its file's, without the ending); 0 when none
int pmv_preset(void *p, char *out, int n)
{
    projectM *pm = (projectM *)p;
    unsigned idx;
    if (!pm->selectedPresetIndex(idx)) {
        snprintf(out, n, "%s", "");
        return 0;
    }
    std::string name = pm->getPresetName(idx);
    size_t dot = name.rfind(".milk");
    if (dot != std::string::npos)
        name.erase(dot);
    snprintf(out, n, "%s", name.c_str());
    return 1;
}

void pmv_destroy(void *p) { delete (projectM *)p; }
}
