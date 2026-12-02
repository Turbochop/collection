# projectM (the music player's visualizer)

projectM, the Milkdrop-compatible music visualizer, behind the Visualizer button of Pinedra
Collection's music player. Version 2.2.1 is the last that draws with OpenGL's fixed functions: from
3.0 on projectM needs GLSL. Milkdrop 1 presets draw whole; presets with Milkdrop 2 shaders are left out.

## Upstream

- projectM, <https://github.com/projectM-visualizer/projectm>, tag `v2.2.1`
- Licence: LGPL 2.1. The presets come with projectM; their individual authors' terms are not all stated.

## Building

```sh
./build.sh work projectm             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/projectm/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones projectM into `WORKDIR` and compiles its library (`src/libprojectM`: the
renderer, the Milkdrop preset factory, the native one) file by file in the `pinedra-arm` container (the
runtime dev bundle's `toolchain/Dockerfile`), without its autotools. There is no patch: the folder's
own files stand in for what the build leaves out. Out: `WORKDIR/projectm-mister/` with
`libprojectM.so.2`, `pmtest`, `presets.tar` and `LICENSE-projectM.txt`. A release puts the library into
`/media/fat/pinedra/lib/` and `presets.tar` into `/media/fat/pinedra/projectm/`.

- A `config.h` of two lines (`USE_FBO`, `HAVE_DLOPEN`); the render targets through
  `GL_EXT_framebuffer_object`, which the Pinedra driver has.
- No FTGL (no text on the picture), no Cg (Milkdrop 2's pixel shaders), no threads.
- `presets.tar`: the presets of projectM's eight folders that draw whole without Cg (no `warp_1=` or
  `comp_1=` line), each name once, as one GNU tar file.

| File | What |
|---|---|
| `pnd_gl.h` | Force-included in place of GLEW: `glewInit`, and `glewIsSupported` by a look in `GL_EXTENSIONS`; the extension's functions as the GL library exports them |
| `pmvis.cpp` | A C entry built into `libprojectM.so.2`: `pmv_create`, `pmv_pcm`, `pmv_render`, `pmv_step`, `pmv_preset`, `pmv_resize`, `pmv_destroy`. `pmv_create` unpacks `presets.tar` into `/tmp/pinedra-projectm` (the MiSTer's RAM; one file on the SD card instead of over a thousand small ones) and blends 5 s between presets |
| `pmtest.cpp` | A test program: a folder of presets to a music file played by SDL2_mixer, or to a made-up beat, printing the frame rate, the average and slowest frame and the CPU every second; `-o DIR` writes a picture of each preset |

`pmtest [-s WxH] [-t SECONDS] [-p PRESETS] [-m MESHXxMESHY] [-x TEXSIZE] [-d SECONDS] [-o SHOTDIR] [MUSIC]`

## In Pinedra Collection

Settings, Music Player: the Visualizer button beside the track that plays. Pinedra Collection opens
`libprojectM.so.2` with `dlopen` the first time, so it starts and runs without the library.

## Known limitations

- Presets with Milkdrop 2 warp or composite shaders are not included.
- Some presets draw slowly; they are still in the set.
