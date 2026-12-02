# GLExcess

GLExcess, Paolo Martella's OpenGL demo of 2001: twelve real-time scenes in a loop, with his own
soundtrack. Built from its 2003 source release with a small GLUT on SDL2.

## Upstream

- GLExcess 1.0, its source release from <http://www.glexcess.com/> (`files/glexcess.tar.gz`, SHA-256
  pinned in `build.sh`). Licence: GPL 2. `glexcess-pinedra.patch` is under the same licence.
- The solid shapes come from freeglut 2.8.1's `freeglut_geometry.c` (Debian's
  `freeglut_2.8.1.orig.tar.gz`, SHA-256 pinned in `build.sh`). Licence: X11.

## Building

```sh
./build.sh work glexcess             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/glexcess/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` downloads both tarballs into `WORKDIR` and checks their SHA-256, applies the patch
and builds in the `pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`), linking
the runtime's SDL2_mixer, SDL2, GLU and GL. Out: `WORKDIR/glexcess-mister/` with `glexcess`, `run.sh`
and `VERSION`, for `/media/fat/pinedra/glexcess/`. The package holds the program alone.

The folder's own files:

| File | What |
|---|---|
| `glut.c`, `include/GL/glut.h` | The GLUT functions the demo calls, on SDL2: one window of the size the program asks for, the timers, the idle and display functions, keys as characters. The gamepad's A is the space bar, Back and Start are Escape. Swaps wait for the vertical sync unless the driver's `PND_VSYNC` says otherwise |
| `compat/` | A stand-in for freeglut's internals, so that `freeglut_geometry.c` compiles against `glut.c`'s header |

## What the patch changes

- **Steps by the clock.** The Linux release takes one step a frame whatever the frame rate, so a slow
  scene took minutes longer. Now a frame at 60 fps or faster is one step, a slower one as many as the
  clock says (`GLXS_REALTIME=0` keeps one a frame).
- **The original soundtrack** through the runtime's SDL2_mixer, where `GLXS_MUSIC` names the folder
  with its MP3s. The original timed its scenes by its music, which the source release lost, so each
  section of scenes is fitted to its track as glexcess.com lists them (intro, ingame, trip into space,
  fall, lasershow, end credits, outro). Scene 4 had a chant that is not among the tracks: it runs
  silent, at its own pace. A skip starts the section's track where that scene begins.
- **Switches for measurements**: `GLXS_SCENE` (the first scene), `GLXS_PERSCENE` (frames of each
  scene), `GLXS_LAST` (the last scene, then the program ends), `GLXS_LOG` (each scene's end, its step
  and the time).

## On the MiSTer

The data folder is `/media/fat/games/pinedra/glexcess/` unless it is on a USB drive or the network
share, or the player moved it in Pinedra Collection (`settings.sh` finds it):

```
data/    the textures, from the source release
music/   the soundtrack: the seven MP3s from glexcess.com
```

Pinedra Collection's Get the game downloads both from glexcess.com and checks each file's SHA-256.
`run.sh` runs the demo in the data folder, where it finds `data/`, and sets `GLXS_MUSIC` when `music/`
is there (without it the demo runs silent, its scenes by the clock). The size is Pinedra Collection's
Resolution (640 x 480 without a setting); vertical sync and the frame rate reach the driver through
`settings.sh`.

Keys: space or the gamepad's A, the next scene; a and z, the step a frame up and down; Escape, Back or
Start, quit.
