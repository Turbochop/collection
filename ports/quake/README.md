# Quake (QuakeSpasm)

Quake and its two mission packs, Scourge of Armagon and Dissolution of Eternity, through QuakeSpasm's
OpenGL 1.x renderer on SDL2. The mission packs need nothing of their own but their data: their game
logic is QuakeC in their `pak0.pak`, and the engine knows their status bars.

## Upstream

- QuakeSpasm, <https://github.com/sezero/quakespasm>, tag `quakespasm-0.97.0`
- Licence: GPL 2. `quakespasm-0.97.0-pinedra.patch` is under the same licence.

## Building

```sh
./build.sh work quake              # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/quake/build.sh work     # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones QuakeSpasm into `WORKDIR`, applies the patch and builds in the `pinedra-arm`
container (the runtime dev bundle's `toolchain/Dockerfile`). Out: `WORKDIR/quake-mister/` with
`quakespasm`, `run.sh`, `armagon.sh`, `dissolution.sh` and `id1/pinedra.cfg`, for
`/media/fat/pinedra/quake/` on the MiSTer.

- SDL2 and `libGL.so.1` from the runtime (`USE_SDL2=1`), code for the Cortex-A9 with NEON and hard float.
- Music as Ogg Vorbis only, libvorbis linked statically (the MiSTer has no libvorbis); no MP3 codec.
- `DO_USERDIRS=1`: the engine takes `-userdir` (the game's data folder) apart from `-basedir` (the
  package's folder).

## What the patch changes

- **The original water by default** (`r_oldwater 1`). QuakeSpasm's own water renders every visible
  water texture into the framebuffer and copies it back with `glCopyTexSubImage2D` each frame, which
  on the Pinedra GPU waits for the core and reads the framebuffer back. The original warps the water's
  vertices instead. `r_oldwater 0` in the console brings the other water back.
- **Vertical sync on by default** (`vid_vsync 1`): QuakeSpasm reads its video settings before the
  window opens, so a config file cannot set it.
- **`pinedra.cfg`**, the port's defaults (the gamepad), runs right after `default.cfg` and before
  `config.cfg`, as Yamagi Quake II runs `yq2.cfg`: what the player changes is saved in `config.cfg` and
  wins, and "Reset defaults" in the options menu returns to the port's layout.
- **`PND_QUAKE_CMDS`**: commands run at the start, in the shareware too, which ignores `+` commands on
  the command line (as id's original did). `run.sh` sets the FPS counter this way.

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/quake/` unless it is on a USB drive or the network
share, or the player moved it in Pinedra Collection (`settings.sh` finds it):

```
id1/        pak0.pak and pak1.pak (the full game; pak0.pak alone is the shareware episode), music/
hipnotic/   pak0.pak, music/ (Scourge of Armagon)
rogue/      pak0.pak, music/ (Dissolution of Eternity)
```

The music is `music/trackNN.ogg` in each game's directory. Pinedra Collection's Install game files
takes the paks from GOG's or Steam's copy and cuts the CD audio out of GOG's CD images into Ogg Vorbis;
Get the demo downloads the shareware episode. On a PC, `riptracks.py CUE OUTDIR` does the same cut
(it needs ffmpeg). The engine writes `config.cfg` (in `id1/` or the pack's directory), saved games,
screenshots and `history.txt` into the data folder.

`run.sh` starts `quakespasm -basedir <package folder> -userdir <data folder> -window -mixspeed 48000`;
`armagon.sh` and `dissolution.sh` call it with `-hipnotic` and `-rogue`, each with its own entry and
settings in Pinedra Collection. From Pinedra Collection's settings:

- **Resolution**: Pinedra Collection writes it into the game's `config.cfg`; `run.sh` passes
  `-width`/`-height` (Collection's, else 640 x 480) only while that file holds no size.
- **Show FPS** (on by default): `scr_showfps` through `PND_QUAKE_CMDS`, at every start.
- **Frame rate**: at most 70 on HDMI. The engine steps at 72 frames a second at most (`host_maxfps`),
  and a faster screen would show its frames unevenly.
- Vertical sync, textures and the processor clock reach the driver through `settings.sh`.

Sound mixes at 48 kHz, the core's rate, so SDL has nothing to resample.

## The gamepad

| Button | Does |
|---|---|
| Left stick | move |
| Right stick | look |
| D-pad | forward, back, turn |
| A | jump |
| B | swim down |
| X, Y | previous, next weapon |
| R, R2 | fire |
| L, L2 | walk (the game always runs) |
| Select | scores |
| Start | menu |

## Known limitations

- Music in Ogg Vorbis only (no MP3).
- `+` commands on the command line count in the registered game only; for the shareware use
  `id1/autoexec.cfg` or `PND_QUAKE_CMDS`.
