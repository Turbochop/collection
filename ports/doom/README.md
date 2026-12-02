# Doom, Doom II and Final Doom (PrBoom+)

Doom, Doom II, The Plutonia Experiment and TNT: Evilution through PrBoom+ and its OpenGL renderer,
which is fixed-function OpenGL 1.x (immediate mode and plain vertex arrays). PrBoom+ plays the
original games and the map packs made for them; GZDoom's own mods need shaders and are not for it.

## Upstream

- PrBoom+ 2.6.66, <https://github.com/coelckers/prboom-plus>, tag `v2.6.66`
- Licence: GPL 2 or later. `prboom-plus-pinedra.patch` is under the same licence.

## Building

```sh
./build.sh work doom               # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/doom/build.sh work      # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones PrBoom+ into `WORKDIR`, applies the patch and builds with CMake in the
`pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`). Out: `WORKDIR/doom-mister/`
with `prboom-plus`, `prboom-plus.wad`, `run.sh`, `doom2.sh`, `plutonia.sh`, `tnt.sh`, `VERSION` and
`LICENSE-prboom-plus.txt`, for `/media/fat/pinedra/doom/`.

- `rdatawad`, the tool that packs `prboom-plus.wad`, is compiled for the build machine by hand and
  handed to CMake as an imported program (CMake would want SDL2 on the build machine for it).
- SDL2, SDL2_image, SDL2_mixer and GLU from the runtime (the engine cuts floors and ceilings into
  triangles with GLU's tessellator). The music is the games' MIDI through SDL2_mixer's Timidity.
- Without SDL2_net, PCRE, zlib, libmad, FluidSynth, DUMB, vorbisfile, PortMidi, ALSA and the server.

## What the patch changes

- **The original movement keys** (the arrows up and down, comma and period) move beside the bound ones
  (W A S D) while none of them is bound to something else. The gamepad presses these: letters would
  jump to the menus' entries of that letter.
- **An FPS counter** at the top right when `PND_DOOM_FPS=1` (Pinedra Collection's Show FPS); the
  engine's own (the IDRATE cheat) writes over the message line.
- **The engine's questions** (quit, end the game, quick save and load, Nightmare) take Enter as yes and
  Backspace as no; space and the use key leave the question up. The gamepad's A presses use and then
  Enter, B presses Backspace.
- **Defaults**: the music's volume 2 of 15 (at 8 the MIDI music stood far above the effects), the menu's
  video mode OpenGL (the renderer `run.sh` starts), the 320 x 200 pictures (title, menus, status bar)
  stretched over 4:3, and the fog-based light mode, which darkens the picture with distance as the
  original renderer did.

## On the MiSTer

The data folder `/media/fat/games/pinedra/doom/` (unless it is on a USB drive or the network share, or
the player moved it in Pinedra Collection) is shared by the four games:

```
doom.wad                Doom (1.9 or The Ultimate Doom); or shareware/doom1.wad, which Get the demo downloads
doom2/doom2.wad         Doom II
plutonia/plutonia.wad   Final Doom: The Plutonia Experiment
tnt/tnt.wad             Final Doom: TNT: Evilution
addons/                 map packs and mods for the Selected Add-on row
home/                   prboom-plus.cfg and the saved games
```

Pinedra Collection's Install game files takes the WADs from GOG's setup files or the player's folders;
from the current DOOM + DOOM II setup file it also puts `sigil.wad`, `sigil2.wad`, `nerve.wad` and
`masterlevels.wad` into `addons/`.

`run.sh` runs the engine in the data folder with `HOME` its `home/` and `DOOMWADDIR` the package folder
(for `prboom-plus.wad`), as a window (`-vidmode gl -width W -height H -nofullscreen`); screenshots land
in the data folder. `doom2.sh`, `plutonia.sh` and `tnt.sh` set `PND_IWAD` and their own settings
(`PND_GAME`). Saved games go to `home/save-GAME/`, an add-on's to `home/save-GAME-addons/NAME/`.

- **Resolution** (640 x 480 without a setting) at every start; `run.sh` writes it and the video mode
  OpenGL into `prboom-plus.cfg` too, so the engine's menu shows what runs.
- **Vertical sync** on by default, **Show FPS** on by default (`PND_DOOM_FPS`).
- **Selected Add-on** (`PND_ADDON` names one for a test): an entry of `addons/`. A WAD loads with
  `-file`, a DeHackEd patch of its name beside it (`.deh`, `.bex`, any case) with `-deh`; a folder's
  WADs and patches load in their names' order; a patch alone loads with `-deh`. The engine reads a
  WAD's `DEHACKED` and `UMAPINFO` itself. No add-on over the shareware episode.
- Once, a configuration saved with the old light mode or the 8-bit video mode is switched to the new
  defaults (a marker file `home/.pinedra-lightmode` records it).

## The gamepad

The engine knows little of a gamepad, so the runtime's SDL presses keys and moves the mouse for it
(`PND_PAD_KEYS`, `PND_PAD_MOUSE`). `run.sh` reads the keys bound in `prboom-plus.cfg` at every start, so
a key bound anew in the engine's menu takes its button along from the next start on.

| Button | Does |
|---|---|
| Left stick | forward, back, strafe; up and down in a menu |
| Right stick | turn (`PND_DOOM_TURN` degrees a second at full tilt, 150); look up and down with mouse look on |
| D-pad | forward, back, turn; the menus |
| A | use; Enter in a menu |
| B, L2 | run; B is back in a menu |
| X, Y | previous, next weapon |
| L | use |
| R, R2 | fire |
| Select | the map |
| Start | the menu |

## Known limitations

- No UDMF maps; Pinedra Collection does not offer such add-ons.
- The 2024 edition's Legacy of Rust (`id1.wad`, `id24res.wad`) needs the ID24 extensions, which PrBoom+
  does not have; neither are its deathmatch maps (`iddm1.wad`) and `extras.wad` offered.
