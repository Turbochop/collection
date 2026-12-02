#!/bin/bash
# build.sh - ioquake3 (the commit Debian's 1.36+u20251228 package is built from) for the MiSTer,
# drawing with the Pinedra GPU through the ports' runtime. Builds in the pinedra-arm docker image
# (the build container), on the build server, after the runtime has been built in the same WORKDIR:
#
#     ports/quake3/build.sh WORKDIR
#
# The client only, with the GL1 renderer linked in: no server, no codecs, no VoIP. HTTP downloads
# (a server's maps and mods from its sv_dlURL, cl_allowDownload) through the MiSTer's own libcurl
# (/usr/lib/libcurl.so.4, opened at run time; the headers are ioquake3's own). http_cainfo.patch:
# https with the certificate authorities CURL_CA_BUNDLE names (run.sh: Downloader's), which the
# MiSTer's libcurl has none of. http_fallback.patch: a download site that does not answer within
# 6 s (or stalls 20 s) fails, and the client connects again and downloads through the server (it
# waited 300 s, then dropped to the menu). pad_menu.patch: the pad in the menus (the d-pad and the left stick as
# the arrows, A as Enter, B and Start as Escape), which know none of a game controller's keys. The sound through OpenAL (the runtime's libopenal.so.1, loaded at the start; s_useOpenAL 1):
# OpenAL Soft mixes in SDL's audio thread, where SDL's own mixing (S_Base_Update) took a fifth of
# the game's thread at 640 x 480. The game code is the data's own (the QVMs in pak0.pk3), as native
# code: ioquake3's game libraries for ARM (cgame, qagame, ui of baseq3: the 1.32 code the demo's
# QVMs are too), which run.sh puts beside the data; 5 % faster than the QVMs through the engine's
# ARMv7 compiler at 640 x 480. -fno-math-errno: rounding by the VFP instead of calls to libm's
# lrintf (the renderer's colors). r_ftol_vfp.patch: the renderer's ri.ftol (lrintf through a
# pointer, still a libm call: GCC inlines lrintf only for ARMv8) as one VFP conversion; 5 % more
# frames in a CPU-bound ioquake3 game at 640 x 480, Quake III at the core's pace there.
# r_dlight_neon.patch: the dynamic lights' vertex loop (ProjectDlightTexture) four vertices at a
# time in NEON, the same results (the function 6 -> 5 % of a CPU-bound game's main thread, about
# 1 % more frames at 640 x 480). ui_no_cdkey.patch: no CD key screen before the main menu (the
# native ui's, every start without a q3key file and always with the demo's data). ta_pak0.patch:
# Team Arena with its pak0.pk3 alone (Steam's copy has no pak1-3 of the point release; their game
# code is what native/missionpack/ holds); teamarena.sh starts it. r_portal_scissor.patch: a
# portal's or mirror's view drawn only where its surface is (the scissor of the surface's window
# bounds; id's "OPTIMIZE: restrict the viewport on the mirrored view"), not over the whole screen
# before the main view covers it.
#
# Out: WORKDIR/q3-mister/ with run.sh, teamarena.sh, q3config.cfg (the gamepad), alsoft.conf,
# ioquake3 and native/ (the game libraries; native/missionpack/ Team Arena's). The game data
# (demoq3/pak0.pk3 of the demo, or baseq3/ of the full game) go next to it on the device.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/ioq3" ] || git clone -q https://github.com/ioquake/ioq3.git "$W/ioq3"
(cd "$W/ioq3" && git checkout -q -- . && git checkout -q 3ef30e75 && git apply "$HERE/r_ftol_vfp.patch" "$HERE/r_dlight_neon.patch" "$HERE/ui_no_cdkey.patch" "$HERE/ta_pak0.patch" "$HERE/r_portal_scissor.patch" "$HERE/http_cainfo.patch" "$HERE/http_fallback.patch" "$HERE/pad_menu.patch")

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -w /w pinedra-arm bash -e -c '
rm -rf /w/ioq3-build
cmake -S /w/ioq3 -B /w/ioq3-build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=arm -DCMAKE_C_COMPILER=arm-linux-gnueabihf-gcc \
    -DCMAKE_C_FLAGS="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -fno-math-errno" \
    -DBUILD_SERVER=OFF -DBUILD_RENDERER_GL2=OFF -DUSE_RENDERER_DLOPEN=OFF \
    -DBUILD_GAME_LIBRARIES=ON -DBUILD_GAME_QVMS=OFF \
    -DUSE_OPENAL=ON -DUSE_OPENAL_DLOPEN=ON -DUSE_HTTP=ON -DUSE_CODEC_VORBIS=OFF -DUSE_CODEC_OPUS=OFF -DUSE_VOIP=OFF -DUSE_MUMBLE=OFF \
    -DUSE_INTERNAL_SDL=OFF -DSDL2_DIR=/w/runtime/sdl2/lib/cmake/SDL2
cmake --build /w/ioq3-build -j32
'

rm -rf "$W/q3-mister" && mkdir -p "$W/q3-mister"
cp "$W/ioq3-build/Release/ioquake3"* "$W/q3-mister/" 2>/dev/null || find "$W/ioq3-build" -maxdepth 2 -type f -name "ioquake3*" -perm -u+x -exec cp {} "$W/q3-mister/" \;
cp "$HERE/run.sh" "$HERE/teamarena.sh" "$HERE/q3config.cfg" "$HERE/alsoft.conf" "$W/q3-mister/"
mkdir -p "$W/q3-mister/native/missionpack"
cp "$W/ioq3-build/Release/baseq3/"{cgame,qagame,ui}.so "$W/q3-mister/native/"
cp "$W/ioq3-build/Release/missionpack/"{cgame,qagame,ui}.so "$W/q3-mister/native/missionpack/"
ls -la "$W/q3-mister"
