# Quake II (Yamagi Quake II)

Quake II and its mission packs The Reckoning and Ground Zero through Yamagi Quake II and its `gl1`
renderer. `ref_gl1.so` links the Pinedra driver's `libGL.so.1`; the window, the context, the keyboard,
the mouse and the gamepad come from the runtime's SDL2.

## Upstream

- Yamagi Quake II, <https://github.com/yquake2/yquake2>, tag `QUAKE2_8_60`
- The Reckoning's game code, <https://github.com/yquake2/xatrix>, tag `XATRIX_2_17`
- Ground Zero's game code, <https://github.com/yquake2/rogue>, tag `ROGUE_2_16`
- Licence: GPL 2. `yquake2-8.60-pinedra.patch` is under the same licence.

## Building

```sh
./build.sh work quake2             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/quake2/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones the three repositories into `WORKDIR`, applies the patch to Yamagi Quake II
and builds in the `pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`). Out:
`WORKDIR/q2-mister/` with `quake2`, `ref_gl1.so`, `run.sh`, `reckoning.sh`, `groundzero.sh`,
`baseq2/game.so`, `baseq2/yq2.cfg`, `xatrix/game.so` and `rogue/game.so`, for `/media/fat/pinedra/q2/`
on the MiSTer.

- Targets `client`, `ref_gl1` and `game`, with `-DPINEDRA` and Cortex-A9 NEON hard-float flags.
- `WITH_CURL=no`, `WITH_OPENAL=no` (SDL's sound), `WITH_RPATH=no`.
- The mission packs' `game.so` with the same compiler flags.

## What the patch changes

All under `PINEDRA`:

- `src/backends/unix/main.c`: no refusal to run as root. Everything runs as root on the MiSTer, and
  the driver needs `/dev/mem`.
- `src/client/refresh/gl1/header/local.h`: gamma through Yamagi's own lookup table (`GL1_GAMMATABLE`):
  the core has no gamma ramp.

`yq2.cfg` holds the port's defaults. Yamagi Quake II runs it after `default.cfg` and before
`config.cfg`, so what the player changes in the menus wins, and "Reset defaults" comes back to it:
WASD and the mouse, the original's arrows, the gamepad below, sound at 48 kHz (`s_khz 48`, the core's
rate), vertical sync off (`r_vsync 0`; Pinedra Collection's Vertical sync or the video menu turns it
on) and multisampling (`r_msaa_samples 2`: the renderer turns `GL_MULTISAMPLE` off at its start unless
asked for it).

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/q2/` unless it is on a USB drive or the network
share, or the player moved it in Pinedra Collection (`settings.sh` finds it):

```
baseq2/   pak0.pak to pak2.pak, video/, maps/, players/ (the full game; gamex86.dll is not needed)
music/    the full game's music as GOG ships it, Track02.ogg to Track21.ogg
xatrix/   The Reckoning: pak0.pak, video/
rogue/    Ground Zero: pak0.pak, video/
```

Pinedra Collection's Install game files takes them from GOG's setup file or a copied installation.
Quake II's demo comes with Pinedra GPU in the package folder (`q2demo/`); without the full game's
`baseq2/pak0.pak`, `run.sh` plays the demo (`+set game q2demo`).

`run.sh` sets `HOME` to the data folder's parent and passes `-cfgdir` with its name, so the data
folder is Yamagi's home (`config.cfg`, saved games, screenshots, the console's history); `-datadir`
adds it to the search path after the engine's own folder, where the game libraries and the demo stay.
`reckoning.sh` and `groundzero.sh` call it with `+set game xatrix` and `+set game rogue`, each with its
own entry and settings in Pinedra Collection. From those settings:

- **Resolution**: `+set r_mode -1` with `r_customwidth`/`r_customheight` (Collection's, else 640 x 480)
  while the game's `config.cfg` holds no `r_mode`; otherwise the size the game keeps, which Pinedra
  Collection writes there.
- **Show FPS** (on by default): `+set cl_showfps`, at every start.
- **Multisampling**: once per game directory, a saved `config.cfg` with the engine's old default
  `r_msaa_samples "0"` is switched to 2 (a marker file `.pinedra-msaa` records it).
- Vertical sync, textures, the frame rate and the processor clock reach the driver through `settings.sh`.

The benchmark: `run.sh +set game q2demo +set ogg_enable 0 +set timedemo 1 +demomap q2demo1.dm2`.

## The gamepad

| Button | Does |
|---|---|
| Left stick | move |
| Right stick | look |
| D-pad | forward, back, turn |
| A | jump |
| B | crouch |
| X, Y | previous, next weapon |
| R, R2 | fire |
| L, L2 | walk (the game always runs) |
| Select | inventory |
| Start | menu (Escape) |

## Known limitations

- `yq2.cfg` sets defaults only: an installation that already has a `config.cfg` keeps its own keys
  until that file is removed or "Reset defaults" is chosen.
