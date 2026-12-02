#!/bin/bash
# build.sh - Doom through PrBoom+ for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime. Builds in the pinedra-arm docker image (the build container), on the build server, after
# the runtime has been built in the same WORKDIR:
#
#     ports/doom/build.sh WORKDIR
#
# The engine is PrBoom+ 2.6.66 (github.com/coelckers/prboom-plus, tag v2.6.66): its OpenGL renderer
# is fixed-function OpenGL 1.x. The tool that packs the engine's own prboom-plus.wad is built for
# the build machine first, then the engine for the ARM. With SDL2, SDL2_image and SDL2_mixer of the
# runtime (the music: MIDI through SDL2_mixer's Timidity); without SDL2_net, PCRE, zlib, libmad,
# FluidSynth, DUMB, vorbisfile, PortMidi and ALSA, and without the network server. GLU is the
# runtime's: the engine cuts the floors and ceilings into triangles with its tessellator.
#
# Out: WORKDIR/doom-mister/ with run.sh, prboom-plus and prboom-plus.wad. The game data (doom1.wad,
# the shareware's, or the full game's doom.wad, doom2.wad) go next to it on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/prboom-plus" ] || git clone -q --filter=blob:none https://github.com/coelckers/prboom-plus.git "$W/prboom-plus"
(cd "$W/prboom-plus" && git checkout -q -- . && git checkout -q v2.6.66)
[ ! -f "$HERE/prboom-plus-pinedra.patch" ] || (cd "$W/prboom-plus" && git apply "$HERE/prboom-plus-pinedra.patch")

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w/prboom-plus/prboom2 pinedra-arm bash -e -c '
OFF="-DWITH_NET=OFF -DWITH_PCRE=OFF -DWITH_ZLIB=OFF -DWITH_MAD=OFF -DWITH_FLUIDSYNTH=OFF -DWITH_DUMB=OFF
     -DWITH_VORBISFILE=OFF -DWITH_PORTMIDI=OFF -DWITH_ALSA=OFF -DBUILD_SERVER=OFF"
# the build machine: the tool that packs prboom-plus.wad, compiled by hand (a native build by
# CMake asks for SDL2 on the build machine as well) and handed to the ARM build as the file of
# imported programs
rm -rf build-native build-arm
mkdir -p build-native
: > build-native/config.h
gcc -O1 -Ibuild-native -Idata -o build-native/rdatawad data/rd_main.c data/rd_util.c data/rd_output.c data/rd_sound.c \
    data/rd_palette.c data/rd_graphic.c
printf "add_executable(rdatawad IMPORTED)\nset_property(TARGET rdatawad PROPERTY IMPORTED_LOCATION /w/prboom-plus/prboom2/build-native/rdatawad)\n" \
    > build-native/ImportExecutables.cmake
# the ARM
A="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard"
S=/w/runtime/sdl2
cmake -S . -B build-arm -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=arm \
    -DCMAKE_C_COMPILER=arm-linux-gnueabihf-gcc -DCMAKE_CXX_COMPILER=arm-linux-gnueabihf-g++ \
    -DCMAKE_C_FLAGS="$A" -DCMAKE_CXX_FLAGS="$A" -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
    -DIMPORT_EXECUTABLES=/w/prboom-plus/prboom2/build-native/ImportExecutables.cmake \
    -DSDL2_INCLUDE_DIR=$S/include/SDL2 -DSDL2_LIBRARY=/w/runtime/lib/libSDL2.so -DSDL2_MAIN_LIBRARY=$S/lib/libSDL2main.a \
    -DSDL2_IMAGE_INCLUDE_DIR=$S/include/SDL2 -DSDL2_IMAGE_LIBRARY=/w/runtime/lib/libSDL2_image.so \
    -DSDL2_MIXER_INCLUDE_DIR=$S/include/SDL2 -DSDL2_MIXER_LIBRARY=/w/runtime/lib/libSDL2_mixer.so \
    -DOPENGL_INCLUDE_DIR=/usr/include -DOPENGL_gl_LIBRARY=/w/runtime/lib/libGL.so \
    -DOPENGL_opengl_LIBRARY=/w/runtime/lib/libGL.so -DOPENGL_glx_LIBRARY=/w/runtime/lib/libGL.so \
    -DOPENGL_glu_LIBRARY=/w/runtime/lib/libGLU.so \
    -DCMAKE_EXE_LINKER_FLAGS="-Wl,-rpath-link,/w/runtime/lib" $OFF > build-arm.cmake.log 2>&1 || { tail -30 build-arm.cmake.log; exit 1; }
cmake --build build-arm -j32 > build-arm.make.log 2>&1 || { grep -E "error|undefined" build-arm.make.log | head -30; exit 1; }
arm-linux-gnueabihf-strip -o build-arm/prboom-plus.stripped build-arm/prboom-plus
'

rm -rf "$W/doom-mister" && mkdir -p "$W/doom-mister"
cp "$W/prboom-plus/prboom2/build-arm/prboom-plus.stripped" "$W/doom-mister/prboom-plus"
cp "$W/prboom-plus/prboom2/build-arm/prboom-plus.wad" "$HERE/run.sh" "$HERE/doom2.sh" "$HERE/plutonia.sh" "$HERE/tnt.sh" \
    "$HERE/VERSION" "$W/doom-mister/"
cp "$W/prboom-plus/prboom2/COPYING" "$W/doom-mister/LICENSE-prboom-plus.txt"
ls -la "$W/doom-mister"
