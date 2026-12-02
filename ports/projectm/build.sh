#!/bin/bash
# build.sh - projectM 2.2.1's library and pmtest (pmtest.cpp) for the MiSTer, drawing with the
# Pinedra GPU through the ports' runtime. Builds in the pinedra-arm docker image (the build
# container), on the build server, after the runtime has been built in the same WORKDIR:
#
#     ports/projectm/build.sh WORKDIR
#
# projectM (github.com/projectM-visualizer/projectm, tag v2.2.1, 2018-04-05; LGPL 2.1) is the
# Milkdrop-compatible music visualizer; 2.2.1 is the last version that draws with OpenGL's fixed
# functions (from 3.0 on it needs GLSL). Its library (src/libprojectM: the renderer, the Milkdrop
# preset factory, the native one) is compiled here file by file, without its autotools: config.h
# below, GLEW replaced by pnd_gl.h (the render targets of GL_EXT_framebuffer_object, which the
# driver has), no FTGL (no text on the picture), no Cg (Milkdrop 2's pixel shaders: left out, as
# the library does without it).
#
# libprojectM.so.2 is the library with a C entry (pmvis.cpp: pmv_create, pmv_pcm, pmv_render, ...)
# for Pinedra Collection's visualizer, which opens it with dlopen.
#
# Out: WORKDIR/projectm-mister/ with pmtest, libprojectM.so.2, presets.tar and LICENSE-projectM.txt
# (the release's package takes the library into lib/, presets.tar into pinedra/projectm/).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
[ -f "$W/runtime/lib/libGL.so.1" ] || { echo "no runtime in $W: the top-level build.sh puts it there (./build.sh WORKDIR TITLE)"; exit 1; }

[ -d "$W/projectm" ] || git clone -q --filter=blob:none https://github.com/projectM-visualizer/projectm.git "$W/projectm"
(cd "$W/projectm" && git checkout -q -- . && git checkout -q v2.2.1)

docker run --rm -u "$(id -u):$(id -g)" -v "$W:/w" -v "$HERE:/port:ro" -w /w pinedra-arm bash -e -c '
P=/w/projectm/src/libprojectM
O=/w/projectm-build
rm -rf $O && mkdir -p $O/obj
printf "#define USE_FBO 1\n#define HAVE_DLOPEN 1\n" > $O/config.h
A="-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -O2 -fPIC"
DEF="-include $O/config.h -include /port/pnd_gl.h -DLINUX -DDATADIR_PATH=\"/media/fat/pinedra/projectm\" -DSYSCONFDIR=\"/etc\""
INC="-I$O -I$P -I$P/Renderer -I$P/MilkdropPresetFactory -I$P/NativePresetFactory -I$P/Renderer/SOIL2"
objs=()
for f in $P/*.cpp $P/Renderer/*.cpp $P/MilkdropPresetFactory/*.cpp $P/NativePresetFactory/*.cpp; do
    case $f in *win32-dirent.cpp) continue ;; esac
    o=$O/obj/$(echo ${f#$P/} | tr / _).o
    arm-linux-gnueabihf-g++ $A -w -std=gnu++11 $DEF $INC -c $f -o $o &
    objs+=($o)
done
for f in $P/Renderer/SOIL2/*.c; do
    o=$O/obj/$(echo ${f#$P/} | tr / _).o
    arm-linux-gnueabihf-gcc $A -w $DEF $INC -c $f -o $o &
    objs+=($o)
done
wait
arm-linux-gnueabihf-ar rcs $O/libprojectM.a "${objs[@]}"
# the library for Pinedra Collection: projectM with the C entry of pmvis.cpp
arm-linux-gnueabihf-g++ $A -w -std=gnu++11 $DEF $INC -c /port/pmvis.cpp -o $O/pmvis.o
arm-linux-gnueabihf-g++ $A -shared -Wl,-soname,libprojectM.so.2 -Wl,--no-undefined -o $O/libprojectM.so.2 $O/pmvis.o \
    "${objs[@]}" -L/w/runtime/lib -lGL -lpthread -ldl -lm
arm-linux-gnueabihf-strip $O/libprojectM.so.2
arm-linux-gnueabihf-g++ $A -w -std=gnu++11 $INC -I/w/runtime/sdl2/include -I/w/runtime/sdl2/include/SDL2 -D_REENTRANT \
    -o $O/pmtest /port/pmtest.cpp $O/libprojectM.a -L/w/runtime/lib -Wl,-rpath-link,/w/runtime/lib \
    -lSDL2_mixer -lSDL2 -lGL -lpthread -ldl -lm
arm-linux-gnueabihf-strip $O/pmtest
'

rm -rf "$W/projectm-mister" && mkdir -p "$W/projectm-mister"
cp "$W/projectm-build/pmtest" "$W/projectm-build/libprojectM.so.2" "$W/projectm-mister/"
# the visualizer's presets: those of all eight folders of projectM's that draw whole without Cg (no
# Milkdrop 2 warp or composite shader: no line warp_1= or comp_1=), each name once (the folders
# share many; the first folder of the list counts), 1328, as one file in GNU's tar format (names up
# to 141 bytes), which the library unpacks into /tmp (pmvis.cpp: one file on the card, not 1328 of
# a cluster each)
python3 - "$W/projectm/presets" "$W/projectm-mister/presets.tar" << 'EOF'
import io, os, re, sys, tarfile
src, out = sys.argv[1], sys.argv[2]
order = ["presets_milkdrop", "presets_milkdrop_104", "presets_projectM", "presets_stock", "presets_bltc201",
         "presets_yin", "presets_tryptonaut", "presets_milkdrop_200"]
seen, n = set(), 0
with tarfile.open(out, "w", format=tarfile.GNU_FORMAT) as t:
    for d in order:
        for f in sorted(os.listdir(os.path.join(src, d))):
            if not f.endswith(".milk") or f.lower() in seen:
                continue
            data = open(os.path.join(src, d, f), "rb").read()
            if re.search(rb"^(warp_1|comp_1)=", data, re.M):
                continue
            seen.add(f.lower())
            ti = tarfile.TarInfo(f)
            ti.size, ti.mtime, ti.mode = len(data), 0, 0o644
            t.addfile(ti, io.BytesIO(data))
            n += 1
print(n, "presets in", out)
EOF
cp "$W/projectm/src/libprojectM/COPYING" "$W/projectm-mister/LICENSE-projectM.txt"
ls -la "$W/projectm-mister"
