#!/bin/bash
# build.sh - Yamagi Quake II 8.60 for the MiSTer, drawing with the Pinedra GPU through the ports'
# runtime (libGL.so.1 is the Pinedra driver, SDL2 has the "pinedra" video and joystick drivers).
# Builds in the pinedra-arm docker image (the build container), on the build server, after the
# runtime has been built in the same WORKDIR:
#
#     ports/quake2/build.sh WORKDIR
#
# The mission packs' game code too: The Reckoning (yquake2/xatrix) and Ground Zero (yquake2/rogue).
#
# Out: WORKDIR/q2-mister/ with run.sh, reckoning.sh, groundzero.sh, quake2, ref_gl1.so,
# baseq2/{game.so,yq2.cfg}, xatrix/game.so and rogue/game.so. The game data (pak0.pak, and the
# packs' pak0.pak) go next to them on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/yquake2" ] || git clone -q --depth 1 --branch QUAKE2_8_60 https://github.com/yquake2/yquake2.git "$W/yquake2"
(cd "$W/yquake2" && git checkout -q -- . && git apply "$HERE/yquake2-8.60-pinedra.patch")
[ -d "$W/xatrix" ] || git clone -q --depth 1 --branch XATRIX_2_17 https://github.com/yquake2/xatrix.git "$W/xatrix"
[ -d "$W/rogue" ] || git clone -q --depth 1 --branch ROGUE_2_16 https://github.com/yquake2/rogue.git "$W/rogue"

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -v "$REPO:/repo:ro" -w /w/yquake2 pinedra-arm bash -e -c '
export PATH=/w/runtime/sdl2/bin:$PATH
make -s clean
make -s -j32 CC=arm-linux-gnueabihf-gcc YQ2_ARCH=arm \
    CFLAGS="-O2 -pipe -fomit-frame-pointer -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -DPINEDRA" \
    LDFLAGS="-L/w/runtime/lib" WITH_CURL=no WITH_OPENAL=no WITH_RPATH=no client ref_gl1 game
for pack in xatrix rogue; do
    make -s -C /w/$pack clean
    make -s -C /w/$pack -j32 CC=arm-linux-gnueabihf-gcc YQ2_ARCH=arm \
        CFLAGS="-O2 -pipe -fomit-frame-pointer -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard"
done
'

rm -rf "$W/q2-mister" && mkdir -p "$W/q2-mister/baseq2"
cp "$W/yquake2/release/quake2" "$W/yquake2/release/ref_gl1.so" "$HERE/run.sh" "$HERE/reckoning.sh" \
    "$HERE/groundzero.sh" "$W/q2-mister/"
cp "$W/yquake2/release/baseq2/game.so" "$HERE/yq2.cfg" "$W/q2-mister/baseq2/"
for pack in xatrix rogue; do
    mkdir -p "$W/q2-mister/$pack"
    cp "$W/$pack/release/game.so" "$W/q2-mister/$pack/"
done
ls -la "$W/q2-mister" "$W/q2-mister/baseq2" "$W/q2-mister/xatrix" "$W/q2-mister/rogue"
