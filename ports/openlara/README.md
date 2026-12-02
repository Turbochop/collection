# Tomb Raider (OpenLara)

Tomb Raider (1996) through XProger's OpenLara: its SDL2 platform with desktop OpenGL and its
fixed-function path (`FFP`: matrices, client arrays, GL lighting), which is what a GL ES 1.1 class GPU
draws; its shaders need more.

## Upstream

- OpenLara, <https://github.com/XProger/OpenLara>, commit `3b268ca4bf986c380f44a26ffd9218bf6d376249`
- Licence: BSD 2-Clause. `openlara-pinedra.patch` is under the same licence.

## Building

```sh
./build.sh work openlara             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/openlara/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones OpenLara into `WORKDIR`, applies the patch and compiles the SDL2 platform
(`src/platform/sdl2/main.cpp` with stb_vorbis, minimp3 and tinf) in one step in the `pinedra-arm`
container (the runtime dev bundle's `toolchain/Dockerfile`). Out: `WORKDIR/openlara-mister/` with
`OpenLara`, `run.sh` and `VERSION`, for `/media/fat/pinedra/openlara/`.

- `-D__SDL2__ -D_SDL2_OPENGL -DFFP`, `-O2 -std=c++11 -fno-exceptions -fno-rtti`, unused sections dropped.
- SDL2 and `libGL.so.1` from the runtime; sound and the gamepad through SDL.

## What the patch changes

The fixed-function path is what OpenLara's software and PSP renderers share; the patch holds what it
lacked or did wrong on a GL 1.x driver. Its comments say what and why.

- **No render targets**: the ambient light's, the water's and the shadows' caches render into
  textures, which a GL 1.x driver cannot (no framebuffer objects); the fixed-function path now goes
  without them, as the software and PSP renderers do. No volume textures either.
- **Textures**: the texture pages filtered (the path made them nearest), mipmap filters only with
  `glGenerateMipmap`, and one white page more for the faces that take a palette colour and no texture.
- **Lighting**: the lights moved into eye space as the meshes are; an untextured face's palette colour
  times the light; the inventory and the GUI drawn without GL lighting, as the shaders' GUI pass is.
- **The MP3 decoder** decodes into a buffer of its own: it wrote up to 4608 bytes past the caller's
  buffer and corrupted the heap.
- **Gamepads** are kept by SDL's instance ID (a wireless pad going idle crashed the game), and Start
  opens and closes the inventory as Select does (the engine had Start add a second player).
- **`-s WxH`** for the window's size, and **an FPS counter** at the top right (`PND_SHOW_FPS=1`).

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/openlara/` unless it is on a USB drive or the
network share, or the player moved it in Pinedra Collection (`settings.sh` finds it). The names are in
capitals, as OpenLara opens them:

```
DATA/      the CD's DATA folder: LEVEL1.PHD and the other levels, the cut scenes, TITLE.PHD, the .PCX pictures
FMV/       the CD's films (.RPL)
audio/1/   the music: the PC CD's tracks 002.mp3 to 010.mp3 (or .ogg), or a full pack as track_02.ogg and up
home/      .openlara/: the game's settings and saves
```

Pinedra Collection's Install game files takes GOG's setup file as it is: it unpacks the CD image
(`GAME.GOG` with its cue sheet `GAME.DAT`) and the music, reads `DATA` and `FMV` out of the image and
names the tracks `audio/1/0NN.mp3`. `GAME.GOG` with `GAME.DAT`, or the CD's `DATA` and `FMV` folders,
do as well.

`run.sh` starts `OpenLara -d <data folder> -s WxH` with `HOME` the data folder's `home/`. Music an
older Pinedra Collection installed as `track_02.mp3` to `track_10.mp3` (OpenLara reads those as the
PlayStation's track numbers) is renamed to `002.mp3` to `010.mp3` once, unless a full pack lies beside it.

- **Resolution**: any size, 640 x 480 without a setting; OpenLara draws 16:9 as such.
- **Show FPS**: on by default (`PND_SHOW_FPS`).
- **Mipmaps**: Fast by default for this game (the driver's `PND_MIPMAPS=1`). The game draws from
  256 x 256 texture pages, and in wide rooms far surfaces sampled from full-size pages miss the core's
  texture cache at nearly every pixel; with mipmaps the frame rate holds, the distance looks softer.
- Vertical sync, multisampling, the frame rate and the processor clock reach the driver through
  `settings.sh`.

## The gamepad

The engine's own layout, plus Start and the stick presses. `run.sh` has the runtime's SDL press the
keys 5 and 9 for the stick presses (`PND_PAD_KEYS=l3=5,r3=9`): the engine's save on the spot and its
load, one such save per level.

| Button | In the game | In the inventory |
|---|---|---|
| D-pad, left stick | move | turn the ring, choose |
| A | action: grab, pull, use, shoot | select, use |
| X | jump | back |
| B | roll | back |
| Y | draw and holster the guns | |
| L | look (with the d-pad or the stick) | |
| R, held | walk: no falling off ledges; with left or right a side step | |
| Select, Start | open the inventory, skip a film | close it |
| Right stick | turn the camera round Lara | |
| L3, R3 | save on the spot, load it | |

## Known limitations

- L2 and R2 do not reach the game: the runtime gives them as triggers, which the engine's SDL code does
  not read.
- With mipmaps on, faint lines can show on far walls where two pictures of a texture page meet.
