# Duke Nukem 3D (EDuke32)

Duke Nukem 3D through EDuke32 and its Polymost renderer, at the last revision whose Polymost is
fixed-function OpenGL 1.x (vertex buffers came the day after it, shaders a few weeks later).

## Upstream

- EDuke32, <https://voidpoint.io/terminx/eduke32>, commit `d4bf1af2`
- Licence: GPL 2, and the Build engine's licence (`BUILDLIC.TXT`, Ken Silverman: copies free of charge
  only, with that file and his notice). `eduke32-pinedra.patch` is under the same terms.

## Building

```sh
./build.sh work duke3d             # from the repository's top: the runtime, Pinedra Collection, this port
bash ports/duke3d/build.sh work    # this port alone, once work/runtime/ is there
```

`build.sh WORKDIR` clones EDuke32 into `WORKDIR`, applies the patch and builds with the engine's own
makefile in the `pinedra-arm` container (the runtime dev bundle's `toolchain/Dockerfile`). Out:
`WORKDIR/duke3d-mister/` with `eduke32`, `run.sh`, `pinedra.cfg`, `pinedra_settings.cfg` and `VERSION`,
for `/media/fat/pinedra/duke3d/`.

- SDL2 and SDL2_mixer from the runtime; `RELEASE=1`, `LTO=0`.
- Without Polymer (OpenGL 2), Lua, libvpx, FLAC, the GTK start window and the x86 assembler.
- libvorbis linked statically (the MiSTer has none).

## What the patch changes

- **The gamepad's defaults** are the MiSTer gamepad's (below) instead of a joystick's, in the engine's
  own table, since the engine fills every button the configuration leaves out from it. The right stick
  turns and looks at 15 % of the engine's scale; the strafing axis uses 1820 (the engine takes that axis
  as the speed itself), and a configuration saved with the whole scale there gets 1820 once. Every
  axis's scale is saved.
- **The menus with a gamepad**: Start opens and leaves the menu; A chooses and B goes back whatever they
  are bound to; the left stick steps through the menus as the d-pad does.
- **The music plays**: the song's size is set before the song is handed to SDL_mixer (the first song
  had no bytes, every later one the size of the one before); `TIMIDITY_CFG` is accepted in place of the
  system's Timidity files; a song that does not load says why. The music's default volume is 128 of 255
  instead of 195, at which Timidity clipped in loud passages.
- **Even movement at 60 frames a second**: the game clock comes from the high-resolution counter and
  keeps the fraction of a tick, and the last frame is shown at the top of the main loop, before input
  is read and the clock sampled. `PND_DUKE_FRAMETIMES=1` prints the time each frame is drawn for.
- **SDL's quit event ends the game** as the menu's Quit does (settings saved, no order screens). On the
  MiSTer only a signal sends it: the driver's when the core goes away, or the daemon's.
- **The size the video mode got**: full screen, the engine snapped to the nearest listed size but kept
  drawing for the size it had asked for; it now draws for the size it got.
- **The parallax sky below 640 pixels wide**: a texture step computed in 64 bits instead of 32 (it
  overflowed and smeared the sky, for example with a CRT visible area under 100 %).
- **A demo played for its times** (`-d FILE:N`) shows every frame instead of one picture per percent.

## On the MiSTer

The game's data folder is `/media/fat/games/pinedra/duke3d/` unless it is on a USB drive or the network
share, or the player moved it in Pinedra Collection (`settings.sh` finds it):

```
DUKE3D.GRP, DUKE.RTS     the full game (the Atomic Edition, version 1.3D or the 20th Anniversary World Tour)
shareware/DUKE3D.GRP     or the shareware episode, which Get the demo downloads
```

`run.sh` runs `eduke32 -usecwd -nosetup` in the data folder, where the engine keeps `eduke32.cfg`,
`settings.cfg`, saved games and its texture cache; with no full game it adds `-j shareware`. At the
first start `pinedra.cfg` becomes `eduke32.cfg` (Polymost, a window) and `pinedra_settings.cfg` becomes
`settings.cfg` (the keys, the gamepad on, always running, mouse aiming, 48 kHz, 32 voices).

- **Resolution** (640 x 480 without a setting): written into `eduke32.cfg` at every start, 32 bits a
  pixel, as a window (`ScreenMode = 0`; full screen the engine takes only the sizes SDL lists, and on
  the Pinedra GPU a window is the screen). The game's own video menu changes it for that session only.
- **Show FPS** and **Vertical sync** (both on by default) go into `autoexec.cfg`, written anew at every
  start, which the engine runs after `settings.cfg` (`r_showfps`, `r_swapinterval`). A fixed **Frame
  rate** adds `r_maxfps 0`, so a limit from the game's menu cannot hold the game under that rate.
- The MIDI music plays through the runtime's Timidity with the instruments `settings.sh` names
  (`TIMIDITY_CFG`): EAWPats once downloaded, else the package's FreePats.

## The gamepad

Changed in the game's own menu (Options, Joystick Setup).

| Button | Does |
|---|---|
| Left stick | move, strafe; the menus |
| Right stick | turn, look up and down |
| D-pad | move and turn; the menus |
| A | jump; choose in a menu |
| B | crouch; back in a menu |
| X, Y | previous, next weapon |
| L | open, use |
| R, R2 | fire |
| L2 | kick |
| Select | use the inventory item |
| L3, R3 | choose the inventory item |
| Start | the menu |

## Known limitations

- The engine plays neither the original `.DMO` recordings nor a recording made on a machine with
  another pointer size (a PC's 64-bit `.edm`). `-r` records `edemo001.edm` on the MiSTer.
