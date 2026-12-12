# Abuse for Pinedra Collection

This is a single-player port of [Abuse 1.0.9](https://github.com/metinc/abuse/tree/fc0aa17d940afd6533ca67f74f8739a8865db902)
for the MiSTer. It uses the Collection SDL2 runtime. The engine keeps the game's 65 ms simulation step
and draws interpolated frames at up to 60 fps. The 384 × 240 view fills a 640 × 480 output. With
Collection's 240p mode each game row maps to one output row. The safe area moves the interface in
from the edges. Check brightness on first launch or use X in Display Options to recalibrate.

## Install and play

Use **Get the game**. Collection verifies the [upstream Linux release](https://github.com/metinc/abuse/releases/tag/v1.0.9)
and installs only its `Abuse-1.0.9-Linux/share/abuse` directory. To use an existing installation,
put that directory's contents in the game's data folder. The launcher looks for `abuse.lsp` there
or under `data/`. Keep the folder layout and filename case. Allow extra space during extraction
and for the optional music cache.

Settings and saved games live under `saves/` in the game's data folder. The launcher seeds
`saves/settings.toml` and `effects.txt` once. Back up this folder before changing builds.

| Control | Action |
| --- | --- |
| Left stick or D-pad | Move. In menus use the stick as a pointer or the D-pad to select items. |
| Right stick | Aim. Release to hide the reticle. Travel restores forward aim after a short delay. |
| A / B | Jump or climb / interact. In menus confirm / cancel. |
| RT / LT or X | Fire / special ability |
| LB / RB | Previous / next selection |
| Editor | D-pad pans, left stick points, A or RT clicks, LT right-clicks. Start or Select requests exit. |

In Display Options press **Y** for Enhancements. Right opens a group, A changes a setting,
B goes back and Start applies. The master switch preserves individual choices. Options cover
lights, sprite highlights, light blocking, shadows, reflections, heat, smoke, shafts, particles,
impacts, trails and screen movement. Screen kick starts off. Lower heat from 3× in half steps or
disable a group to compare. Performance recording is opt-in with `recorder=on` in `effects.txt`.

## Music

MIDI playback is available while the device builds its own 48 kHz stereo Vorbis cache.
The low-priority helper uses the system's optional FluidSynth library (libfluidsynth.so.3),
the installed FluidR3 GM bank and matching 1.0.9 MIDI files. It limits work to one process,
checks memory and storage and publishes a file only after a complete encode. Closing the game
stops the job. The next launch skips finished tracks and restarts an interrupted track.
The next load of a cached song uses the new file. See `music-cache.log` in the data folder.

Set `ABUSE_MUSIC_CACHE=0` in the launch environment to skip generation. Existing files under
`music/fluidr3/` are kept. To rebuild a track, move its Ogg file aside with the game closed.
Different source files, missing libraries or insufficient resources leave the MIDI path available.
The cache uses score-specific volume and pan changes. The original files stay intact.

## Build and verify

From the repository root run `./build.sh WORKDIR abuse` with the Collection Docker toolchain.
The recipe fetches the pinned engine and a checksum-verified toml11 header. The seven patches cover
SDL2 and audio, controller input, menus and editor navigation, gameplay and presentation, video
and lighting, atmosphere, and shadows and surface effects. Output goes to `WORKDIR/abuse-mister/`.
The helper uses the same static Vorbis and Ogg libraries as the Collection CD audio encoder.

Before release, run the host tests and the ARM build. On a supported MiSTer core, verify fresh
installation and calibration, opening and demo exit, Training, aiming and pad prompts, save and
reload, enhancement toggles, editor exit and a second launch. Test with and without the cache.
Watch the music log, check that the profile survives updates and record the core and driver versions.
Heavy synthetic scenes can miss the 60 fps cap. The editor still benefits from a keyboard.

## Credits and scope

Crack dot Com created Abuse. Thanks to the Abuse SDL maintainers, Andrej Pancik, Metin Çelik and
the upstream contributors, Bobby Prince for the music, Frank Wen for FluidR3, Toru Niina for
toml11, and the Pinedra and MiSTer contributors. Port and playtesting by Turbochop with Codex assistance.
See the engine's AUTHORS and COPYING files, the installed SoundFont notices and the Collection
NOTICE. Engine patches follow upstream licensing. Collection-specific files follow the repository
licence. This recipe includes no game assets, rendered soundtrack, firmware or prebuilt engine.
