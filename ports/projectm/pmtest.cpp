// pmtest.cpp - projectM 2.2.1 (the last version that draws with OpenGL's fixed functions) on the
// Pinedra GPU: its presets to music, the time a frame takes and the CPU it needs. A test of whether
// projectM can be Pinedra Collection's music visualizer, beside its music player.
//
//     pmtest [-s WxH] [-t SECONDS] [-p PRESETS] [-m MESHXxMESHY] [-x TEXSIZE] [-d SECONDS]
//            [-o SHOTDIR] [MUSIC]
//
// PRESETS: a folder of .milk files (each shown for -d seconds, 15 without, in the folder's order,
// hard cuts). MUSIC: a file SDL2_mixer plays (Ogg, MP3, WAV, MIDI), its sound handed to projectM as
// it plays; without one a made-up beat (a kick, a bass and a hat at 120 a minute). Every second a line:
// frames, the average and slowest frame, the CPU (this process, both cores = 200 %), the preset.
// -o: a picture (PPM) of every preset's last frame there.
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <GL/gl.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/time.h>

#include <mutex>
#include <string>

#include "projectM.hpp"

static std::mutex pcm_lock;
static short pcm_buf[4096 * 2];         // the latest frames, stereo interleaved
static int pcm_n;

static void on_mix(void *, Uint8 *stream, int len)
{
    std::lock_guard<std::mutex> g(pcm_lock);
    int frames = len / 4;
    const short *s = (const short *)stream;
    if (frames > 4096)
        s += (frames - 4096) * 2, frames = 4096;
    int keep = 4096 - frames < pcm_n ? 4096 - frames : pcm_n;
    memmove(pcm_buf, pcm_buf + (pcm_n - keep) * 2, (size_t)keep * 4);
    memcpy(pcm_buf + keep * 2, s, (size_t)frames * 4);
    pcm_n = keep + frames;
}

// a made-up beat: the frames from sample t on
static void beat(short *out, int frames, long t0)
{
    for (int i = 0; i < frames; i++) {
        double t = (t0 + i) / 48000.0, b = fmod(t, 0.5), e = fmod(t, 0.25);
        double kick = b < 0.15 ? sin(2 * M_PI * (50 + 80 * exp(-b * 30)) * b) * exp(-b * 18) : 0;
        double bass = 0.4 * sin(2 * M_PI * 55 * t) * (0.6 + 0.4 * sin(2 * M_PI * 0.25 * t));
        double hat = e > 0.125 && e < 0.155 ? ((rand() & 0xffff) / 32768.0 - 1) * 0.3 * exp(-(e - 0.125) * 120) : 0;
        double v = (kick * 0.8 + bass + hat) * 12000;
        out[2 * i] = out[2 * i + 1] = (short)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
}

static double cpu_s(void)
{
    struct rusage u;
    getrusage(RUSAGE_SELF, &u);
    return u.ru_utime.tv_sec + u.ru_stime.tv_sec + (u.ru_utime.tv_usec + u.ru_stime.tv_usec) / 1e6;
}

static void shot(const char *dir, int n, int w, int h)
{
    char p[1024];
    snprintf(p, sizeof p, "%s/pm_%02d.ppm", dir, n);
    unsigned char *px = (unsigned char *)malloc((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    FILE *f = fopen(p, "wb");
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (int y = h - 1; y >= 0; y--)
            for (int x = 0; x < w; x++)
                fwrite(px + ((size_t)y * w + x) * 4, 1, 3, f);
        fclose(f);
    }
    free(px);
}

int main(int argc, char **argv)
{
    int w = 640, h = 480, secs = 20, mx = 32, my = 24, tex = 512, dur = 15;
    const char *presets = "presets", *music = NULL, *shots = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-s") && i + 1 < argc)
            sscanf(argv[++i], "%dx%d", &w, &h);
        else if (!strcmp(argv[i], "-t") && i + 1 < argc)
            secs = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-p") && i + 1 < argc)
            presets = argv[++i];
        else if (!strcmp(argv[i], "-m") && i + 1 < argc)
            sscanf(argv[++i], "%dx%d", &mx, &my);
        else if (!strcmp(argv[i], "-x") && i + 1 < argc)
            tex = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-d") && i + 1 < argc)
            dur = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-o") && i + 1 < argc)
            shots = argv[++i];
        else
            music = argv[i];
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_Window *win = SDL_CreateWindow("pmtest", 0, 0, w, h, SDL_WINDOW_OPENGL);
    SDL_GLContext ctx = win ? SDL_GL_CreateContext(win) : NULL;
    if (!ctx) {
        fprintf(stderr, "no window: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetSwapInterval(1);
    printf("GL: %s | %s\n", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION));

    Mix_Music *mus = NULL;
    if (music) {
        if (Mix_OpenAudio(48000, AUDIO_S16SYS, 2, 1024) != 0 || !(mus = Mix_LoadMUS(music))) {
            fprintf(stderr, "music: %s\n", SDL_GetError());
            return 1;
        }
        Mix_SetPostMix(on_mix, NULL);
        Mix_PlayMusic(mus, -1);
    }

    projectM::Settings s;
    s.meshX = mx, s.meshY = my, s.fps = 60, s.textureSize = tex, s.windowWidth = w, s.windowHeight = h;
    s.presetURL = presets;
    s.titleFontURL = s.menuFontURL = "";
    s.smoothPresetDuration = 0, s.presetDuration = dur * 1000;     // (no blends: hard cuts)
    s.beatSensitivity = 1, s.aspectCorrection = true, s.easterEgg = 0;
    s.shuffleEnabled = false, s.softCutRatingsEnabled = false;
    projectM *pm = new projectM(s);     // (its playlist: the folder's presets)
    unsigned np = pm->getPlaylistSize();
    printf("%u presets in %s, mesh %dx%d, texture %d, %dx%d\n", np, presets, mx, my, tex, w, h);
    if (np == 0)
        return 1;
    pm->setPresetLock(true);
    pm->selectPreset(0, true);
    unsigned cur = 0;

    Uint64 f = SDL_GetPerformanceFrequency(), t0 = SDL_GetPerformanceCounter(), last = t0, sec = t0;
    double c0 = cpu_s(), slow = 0, sum = 0;
    int frames = 0, nshot = 0;
    long beat_t = 0;
    for (;;) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
            if (ev.type == SDL_QUIT)
                secs = 0;
        Uint64 now = SDL_GetPerformanceCounter();
        double el = (double)(now - t0) / f;
        if (el >= secs)
            break;
        // the next preset after dur seconds
        unsigned want = (unsigned)(el / dur) % np;
        if (want != cur) {
            if (shots)
                shot(shots, nshot++, w, h);
            pm->selectPreset(want, true);
            cur = want;
        }
        if (music) {
            std::lock_guard<std::mutex> g(pcm_lock);
            if (pcm_n >= 512)
                pm->pcm()->addPCM16Data(pcm_buf + (pcm_n - 512) * 2, 512);
        } else {
            short b[800 * 2];
            beat(b, 800, beat_t);       // a frame at 60 Hz: 800 samples
            beat_t += 800;
            pm->pcm()->addPCM16Data(b, 800);
        }
        pm->renderFrame();
        SDL_GL_SwapWindow(win);
        Uint64 after = SDL_GetPerformanceCounter();
        double ft = (double)(after - last) / f * 1000;
        last = after;
        sum += ft, slow = ft > slow ? ft : slow, frames++;
        if ((double)(after - sec) / f >= 1) {
            double c1 = cpu_s(), wall = (double)(after - sec) / f;
            unsigned idx = 0;
            std::string name = pm->selectedPresetIndex(idx) ? pm->getPresetName(idx) : "?";
            printf("%5.1f s  %3d fps  frame %5.1f ms (slowest %5.1f)  CPU %3.0f %%  %s\n", el, frames,
                   sum / frames, slow, (c1 - c0) / wall * 100, name.c_str());
            fflush(stdout);
            c0 = c1, sec = after, frames = 0, sum = 0, slow = 0;
        }
    }
    if (shots)
        shot(shots, nshot++, w, h);
    delete pm;
    if (mus) {
        Mix_HaltMusic();
        Mix_FreeMusic(mus);
        Mix_CloseAudio();
    }
    SDL_GL_DeleteContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
