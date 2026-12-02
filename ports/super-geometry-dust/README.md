# Super Geometry Dust (Turbochop's port)

wermy's twin-stick shooter for the OpenPandora handheld, ported to the Pinedra GPU by Turbochop: his
shim, the patched Pandora program, and an offline installer with the original PND (which the Pandora
repository marks as free to redistribute). Turbochop maintains the port in his own repository, and
Pinedra Collection offers his release as he publishes it, at his request. Nothing of his is built,
changed or carried here.

## Upstream

- <https://github.com/Turbochop/super-geometry-dust-pinedra>, by Turbochop, porting wermy's game.
  Licence: as stated there.
- The release Pinedra Collection installs: the tag in `VERSION` (his tags are dates), its ZIP
  `Super-Geometry-Dust-Pinedra-VERSION.zip` from the release's assets, pinned by its SHA-256 in
  `build.sh`.

## This folder

| File | What |
|---|---|
| `VERSION` | The tag of his release that the catalogue names |
| `build.sh` | Checks the pinned SHA-256 against his release and writes `source.txt` |
| `run.sh` | Pinedra's start script: runs his own `run.sh` where his setup installed the game |

## Building

`build.sh WORKDIR` (or `./build.sh work super-geometry-dust` from the repository's top) asks GitHub's
API for the release named in `VERSION`: the API names each asset's SHA-256 and size, so nothing is
downloaded at build time, and the build stops when GitHub names another SHA-256. Out:
`WORKDIR/super-geometry-dust-mister/` with `run.sh`, `VERSION` and `source.txt`
(`URL SHA256 SIZE SETUP FATVAR`: the ZIP, his setup script inside it, and the variable that tells the
setup where the SD card's top is), for `/media/fat/pinedra/super-geometry-dust/` on the MiSTer.

## How Pinedra Collection installs and starts it

- **Get the game** downloads his ZIP from his GitHub (so his release's downloads count), checks its
  SHA-256, unpacks it into `/tmp` and runs his `Scripts/install_super_geometry_dust.sh` with `SGD_FAT`
  set to the SD card's top.
- **His setup** installs the game into `/media/fat/games/pinedra/super-geometry-dust` (keeping settings
  and high scores; the previous install goes to `games/pinedra/backups`), an entry in `pinedra/cores.d`
  and his shortcut under `_Other`. Pinedra Collection then notes the release in the game's folder
  (`.pinedra-version`). A newer `VERSION` here makes the game's page offer Update, which runs the same
  steps. His paths are fixed: the game's folder has no Move or Delete.
- **Launch.** The core is loaded as "p_Super Geometry Dust" (his setname). `cores.txt` names it with
  this folder's `run.sh`, and the daemon looks there before `cores.d`, so his shortcut and Pinedra
  Collection's launch both get Pinedra's handling: the display settings and the OSD's Quit to Pinedra
  Collection.
- **`run.sh`** sets `PND_AUDIO_MS=96` (a longer audio queue than the runtime's default, as his release
  wants) unless already set, and starts his `run.sh`, which reads `settings.sh` itself.
- **Settings.** Analog video, Vertical sync (on by default) and Frame rate; no Resolution row, since
  his game picks its own window.

## The game data

None of the player's: the game comes with his release.

## Credits

The game is wermy's; the Pinedra port and its installer are Turbochop's work. Report problems with the
game itself in his repository.
