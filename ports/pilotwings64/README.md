# Pilotwings 64

Turbochop's [native MiSTer port](https://github.com/Turbochop/pilotwings64-pinedra) uses the
[US decompilation](https://github.com/n64decomp/pw64/tree/4104217140bf8d51d9d5075f97e527a69367261f).
The ARM build needs the matching US image. Collection verifies the separate release package at build
time and fetches it on installation, following the pinned program convention.

## Installation

1. Put an uncompressed dump of your own US cartridge in `/media/fat/pinedra/install/`.
   The 8 MiB dump may have any filename ending in `.z64`, `.v64` or `.n64`.
2. Select **Pilotwings 64** in Pinedra Collection and install it. An internet connection is needed
   to fetch the program. Collection checks the cartridge locally before moving it.
3. Launch the game. The port uses Pinedra GPU at 640 by 480 interlaced with stereo sound.

The default data folder is `/media/fat/games/pinedra/pilotwings64/`. Collection stores the original
dump as `pilotwings64.rom` and the extractor creates `pilotwings64.dat` there. Scores are saved in
`pilot-full.eep`. Keep a backup of the cartridge dump and save. The test launcher has a separate folder.

The left stick steers and the right stick controls the camera. On standard XInput pads the south
and east buttons are A and B, the left and right bumpers are Z and R, and Start pauses.
The player's cartridge supplies the graphics, levels, sound and music. There is no separate
configuration file or external music folder. See the port repository for build and licence details.
