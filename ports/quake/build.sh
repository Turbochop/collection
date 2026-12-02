#!/bin/bash
# build.sh - Quake through QuakeSpasm 0.97.0 for the MiSTer, drawing with the Pinedra GPU through the
# ports' runtime. Builds in the pinedra-arm docker image (the build container), on the build server,
# after the runtime has been built in the same WORKDIR:
#
#     ports/quake/build.sh WORKDIR
#
# SDL2 and libGL.so.1 the runtime's; the music as Ogg Vorbis (music/trackNN.ogg in each game's
# directory), libvorbis linked statically (the MiSTer has none); no MP3 (the ARM image has no
# decoder). The compiler flags go into CC: the Makefile builds its own CFLAGS. DO_USERDIRS=1: the
# engine takes -userdir, the game's data folder, apart from -basedir, the package's (run.sh).
# quakespasm-0.97.0-pinedra.patch: the original water (r_oldwater 1) and the vertical sync (vid_vsync 1) by
# default; pinedra.cfg run after
# default.cfg; PND_QUAKE_CMDS's commands at the start, in the shareware too (run.sh: the frame counter).
#
# Out: WORKDIR/quake-mister/ with run.sh, armagon.sh, dissolution.sh, quakespasm and id1/pinedra.cfg
# (the port's defaults, which the patch runs after default.cfg: the gamepad as in Quake II). The game data (id1/pak0.pak, and pak1.pak of
# the full game) go next to it on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/quakespasm" ] || git clone -q https://github.com/sezero/quakespasm.git "$W/quakespasm"
(cd "$W/quakespasm" && git checkout -q -- . && git checkout -q quakespasm-0.97.0 && git apply "$HERE/quakespasm-0.97.0-pinedra.patch")

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/quakespasm/Quake pinedra-arm bash -e -c '
make -s clean
make -s -j32 CC="arm-linux-gnueabihf-gcc -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard" STRIP=arm-linux-gnueabihf-strip USE_SDL2=1 \
    SDL_CFLAGS="-I/w/runtime/sdl2/include/SDL2 -D_REENTRANT" SDL_LIBS="-L/w/runtime/lib -lSDL2" \
    LDFLAGS="-L/w/runtime/lib" USE_CODEC_MP3=0 USE_CODEC_VORBIS=1 DO_USERDIRS=1 \
    lib_vorbisdec="-Wl,-Bstatic -lvorbisfile -lvorbis -logg -Wl,-Bdynamic"
'

rm -rf "$W/quake-mister" && mkdir -p "$W/quake-mister"
cp "$W/quakespasm/Quake/quakespasm" "$HERE/run.sh" "$HERE/armagon.sh" "$HERE/dissolution.sh" "$W/quake-mister/"
mkdir -p "$W/quake-mister/id1"
cp "$HERE/pinedra.cfg" "$W/quake-mister/id1/"
ls -la "$W/quake-mister"
