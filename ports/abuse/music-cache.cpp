// MiSTer's FluidSynth and the player's own FluidR3 bank. Render in small blocks,
// once per score, in a low-priority process. No sound device or display is opened.
// This file is licensed under the Mozilla Public License 2.0.
#include <vorbis/vorbisenc.h>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <dlfcn.h>
#include <fcntl.h>
#include <string>
#include <sys/file.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <csignal>

namespace {
constexpr int rate = 48000, block = 2048;
struct Track {
    const char *name, *sha;
    int frames;
    float gain;
};
#include "mix.h"

// Keep the engine independent of the optional system libfluidsynth.so.3.
// All handles below are opaque. No FluidSynth implementation is shipped.
struct Fluid {
    void *(*settings)();
    void (*drop_settings)(void *);
    int (*set_int)(void *, const char *, int);
    int (*set_num)(void *, const char *, double);
    int (*set_str)(void *, const char *, const char *);
    void *(*synth)(void *);
    void (*drop_synth)(void *);
    int (*load)(void *, const char *, int);
    void *(*player)(void *);
    void (*drop_player)(void *);
    int (*add)(void *, const char *);
    int (*play)(void *);
    int (*render)(void *, int, void *, int, int, void *, int, int);
    int (*cc)(void *, int, int, int);
    int (*callback)(void *, int (*)(void *, void *), void *);
    int (*send)(void *, void *);
    int (*type)(const void *);
    int (*channel)(const void *);
    int (*controller)(const void *);
    int (*value)(const void *);
    int (*set_value)(void *, int);

    bool open()
    {
        void *lib = dlopen("libfluidsynth.so.3", RTLD_NOW | RTLD_LOCAL);
        if (!lib) return false;
#define LOAD(fn, symbol) if (!(fn = reinterpret_cast<decltype(fn)>(dlsym(lib, #symbol)))) return false
        LOAD(settings, new_fluid_settings);
        LOAD(drop_settings, delete_fluid_settings);
        LOAD(set_int, fluid_settings_setint);
        LOAD(set_num, fluid_settings_setnum);
        LOAD(set_str, fluid_settings_setstr);
        LOAD(synth, new_fluid_synth);
        LOAD(drop_synth, delete_fluid_synth);
        LOAD(load, fluid_synth_sfload);
        LOAD(player, new_fluid_player);
        LOAD(drop_player, delete_fluid_player);
        LOAD(add, fluid_player_add);
        LOAD(play, fluid_player_play);
        LOAD(render, fluid_synth_write_float);
        LOAD(cc, fluid_synth_cc);
        LOAD(callback, fluid_player_set_playback_callback);
        LOAD(send, fluid_synth_handle_midi_event);
        LOAD(type, fluid_midi_event_get_type);
        LOAD(channel, fluid_midi_event_get_channel);
        LOAD(controller, fluid_midi_event_get_control);
        LOAD(value, fluid_midi_event_get_value);
        LOAD(set_value, fluid_midi_event_set_value);
#undef LOAD
        return true;
    }
} fluid;

struct Playback {
    const Track &track;
    void *settings = nullptr, *synth = nullptr, *player = nullptr;
    ~Playback()
    {
        if (player) fluid.drop_player(player);
        if (synth) fluid.drop_synth(synth);
        if (settings) fluid.drop_settings(settings);
    }
    static int event(void *data, void *msg)
    {
        auto &p = *static_cast<Playback *>(data);
        if (fluid.type(msg) == 0xb0) {
            int v = fluid.value(msg);
            int mapped = balance(p.track.name, fluid.channel(msg)+1, fluid.controller(msg), v);
            if (v != mapped) fluid.set_value(msg, mapped);
        }
        return fluid.send(p.synth, msg);
    }
    bool start(const char *file)
    {
        settings = fluid.settings();
        if (!settings) return false;
        fluid.set_int(settings, "synth.lock-memory", 0);
        fluid.set_int(settings, "synth.threadsafe-api", 0);
        fluid.set_int(settings, "synth.dynamic-sample-loading", 1);
        // Pin the reference mix. Older FluidSynth versions ship with a much
        // wider reverb and louder chorus, which can mask the dry instruments.
        if (fluid.set_num(settings, "synth.gain", .2) ||
            fluid.set_num(settings, "synth.reverb.damp", .3) ||
            fluid.set_num(settings, "synth.reverb.level", .7) ||
            fluid.set_num(settings, "synth.reverb.room-size", .5) ||
            fluid.set_num(settings, "synth.reverb.width", .8) ||
            fluid.set_num(settings, "synth.chorus.depth", 4.25) ||
            fluid.set_num(settings, "synth.chorus.level", .6) ||
            fluid.set_num(settings, "synth.chorus.speed", .2) ||
            fluid.set_num(settings, "synth.sample-rate", rate) ||
            fluid.set_str(settings, "player.timing-source", "sample") ||
            fluid.set_int(settings, "synth.polyphony", 1024)) return false;
        synth = fluid.synth(settings);
        if (!synth || fluid.load(synth, "soundfonts/FluidR3 GM.sf2", 1) < 0) return false;
        player = fluid.player(synth);
        return player && !fluid.callback(player, event, this) && !fluid.add(player, file) && !fluid.play(player);
    }
};

struct Encoder {
    FILE *fp;
    vorbis_info info{};
    vorbis_comment comments{};
    vorbis_dsp_state dsp{};
    vorbis_block vb{};
    ogg_stream_state stream{};
    bool write_pages(bool header)
    {
        ogg_page pg;
        while (header ? ogg_stream_flush(&stream, &pg) : ogg_stream_pageout(&stream, &pg)) {
            if (fwrite(pg.header, 1, pg.header_len, fp) != size_t(pg.header_len) ||
                fwrite(pg.body, 1, pg.body_len, fp) != size_t(pg.body_len)) return false;
        }
        return true;
    }
    bool start(int serial)
    {
        vorbis_info_init(&info);
        vorbis_comment_init(&comments);
        if (vorbis_encode_init_vbr(&info, 2, rate, .78f) || vorbis_analysis_init(&dsp, &info) ||
            vorbis_block_init(&dsp, &vb) || ogg_stream_init(&stream, serial)) return false;
        ogg_packet h, c, b;
        if (vorbis_analysis_headerout(&dsp, &comments, &h, &c, &b)) return false;
        return !ogg_stream_packetin(&stream, &h) && !ogg_stream_packetin(&stream, &c) &&
               !ogg_stream_packetin(&stream, &b) && write_pages(true);
    }
    bool encode(int n)
    {
        if (vorbis_analysis_wrote(&dsp, n)) return false;
        while (vorbis_analysis_blockout(&dsp, &vb) == 1) {
            if (vorbis_analysis(&vb, nullptr) || vorbis_bitrate_addblock(&vb)) return false;
            ogg_packet p;
            while (vorbis_bitrate_flushpacket(&dsp, &p) == 1)
                if (ogg_stream_packetin(&stream, &p) || !write_pages(false)) return false;
        }
        return n || write_pages(true);
    }
    ~Encoder()
    {
        ogg_stream_clear(&stream);
        vorbis_block_clear(&vb);
        vorbis_dsp_clear(&dsp);
        vorbis_comment_clear(&comments);
        vorbis_info_clear(&info);
    }
};

// Only fixed names from tracks[] reach the command. Never synthesize arbitrary
// player files with calibration data meant for a different bank or score.
static bool matches(const std::string &path, const char *digest)
{
    std::string cmd = "sha256sum '" + path + "'";
    FILE *f = popen(cmd.c_str(), "r");
    if (!f) return false;
    char line[512];
    bool ok = fgets(line, sizeof line, f) && !strncmp(line, digest, 64);
    return pclose(f) == 0 && ok;
}

static bool room(long kb)
{
    FILE *f = fopen("/proc/meminfo","r");
    if (!f) return false;
    char line[256];
    long available = 0;
    while (fgets(line, sizeof line, f))
        if (sscanf(line, "MemAvailable: %ld", &available) == 1) break;
    fclose(f);
    struct statvfs fs;
    return available >= kb && !statvfs("music/fluidr3", &fs) &&
        uint64_t(fs.f_bavail) * fs.f_frsize > 12 * 1024 * 1024;
}

static bool render(const Track &t, const char *file, FILE *fp)
{
    Playback p{t};
    Encoder enc{fp};
    if (!p.start(file) || !enc.start(t.frames)) return false;
    float peak = 0;
    struct Change { int second, value; };
    constexpr Change intro[] = {{40,86}, {65,115}, {135,86}};
    int change = strcmp(t.name,"intro") ? 3 : 0;
    for (int pos = 0; pos < t.frames; pos += block) {
        if (!(pos % (64*block)) && !room(12288)) return false;
        if (change < 3 && pos >= intro[change].second * rate)
            if (fluid.cc(p.synth, 2, 7, intro[change++].value)) return false;
        int n = std::min(block, t.frames-pos);
        float **buf = vorbis_analysis_buffer(&enc.dsp, n);
        if (!buf || fluid.render(p.synth, n, buf[0], 0, 1, buf[1], 0, 1)) return false;
        for (int i=0; i<n; i++) {
            int frame = pos+i;
            float gain = t.gain;
            if (frame < 192) gain *= frame / 191.f;
            if (frame >= t.frames-1440) gain *= (t.frames-1-frame) / 1439.f;
            for (int ch=0; ch<2; ch++) {
                float x = buf[ch][i] * gain;
                peak = std::max(peak, std::abs(x));
                buf[ch][i] = std::clamp(x, -.96f, .96f);
            }
        }
        if (!enc.encode(n)) return false;
    }
    fprintf(stderr,"Abuse cache: %s, %d frames, peak %.3f\n",t.name,t.frames,peak);
    return peak > .001f && peak < 2.f && enc.encode(0);
}
} // namespace

int main(int argc, char **argv)
{
    // run.sh execs the engine. Stop when the game closes, even on a core change.
    if (argc == 3 && !strcmp(argv[1], "--parent")) {
        if (prctl(PR_SET_PDEATHSIG, SIGTERM) || getppid() != atoi(argv[2])) return 1;
    } else if (argc > 2) return 2;

    if (mkdir("music/fluidr3",0755) && errno != EEXIST) return 1;
    int lock = open("music/fluidr3/.build.lock", O_CREAT|O_RDWR|O_CLOEXEC|O_NOFOLLOW, 0600);
    if (lock < 0 || flock(lock, LOCK_EX|LOCK_NB)) return 1;
    bool ready = false;
    for (const Track &t : tracks) {
        if (argc == 2 && strcmp(argv[1], t.name)) continue;
        const std::string midi = std::string("music/") + t.name + ".mid";
        const std::string out = std::string("music/fluidr3/") + t.name + ".ogg";
        const std::string tmp = out + ".part";
        struct stat st;
        if (!stat(out.c_str(),&st) && st.st_size > 0) continue;
        if (!ready) {
            if (!fluid.open() || !matches("soundfonts/FluidR3 GM.sf2", bank_sha)) {
                fprintf(stderr,"Abuse cache: missing FluidSynth or different bank, using MIDI\n");
                return 1;
            }
            ready = true;
        }
        if (!matches(midi,t.sha)) continue;
        if (!room(51200)) {
            fprintf(stderr,"Abuse cache: deferring until more memory or disk is available\n");
            return 1;
        }
        // Remove only a previous incomplete render under our exclusive lock.
        unlink(tmp.c_str());
        FILE *fp = fopen(tmp.c_str(),"wbx");
        if (!fp) return 1;
        bool ok = render(t,midi.c_str(),fp);
        if (fflush(fp) || ferror(fp) || fsync(fileno(fp))) ok = false;
        if (fclose(fp)) ok = false;
        if (!ok || rename(tmp.c_str(),out.c_str())) {
            unlink(tmp.c_str());
            fprintf(stderr,"Abuse cache: stopped at %s, using MIDI\n",t.name);
            return 1;
        }
    }
    return 0;
}
