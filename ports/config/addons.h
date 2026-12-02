/* addons.h - Pinedra Collection's add-ons for the games on the Doom engine (0.19.0): map packs and
 * mods a player puts into addons/ of the game's data folder, one of them chosen per game in its
 * Selected Add-on row, which settings.sh hands the game's run.sh (ports/doom, ports/hexen). An
 * add-on is one of
 *   - a WAD (NAME.wad), with a DeHackEd patch of its name beside it (NAME.deh or NAME.bex) if any
 *   - a folder: the WADs and patches in it, in their names' order (a map pack of several files)
 *   - a patch alone (NAME.deh, NAME.bex): the Doom engine's games only
 * What a WAD's directory holds tells which game it is for: maps named ExMy (Doom, Heretic) or MAPxx
 * (Doom II and Final Doom, Hexen), in Doom's format or Hexen's (a map with a BEHAVIOR lump). A WAD
 * without maps (graphics, sounds, music, a patch inside) fits each game of the folder. Not offered:
 * IWADs (a game's own file), WADs whose maps are all another format (UDMF, which these engines do
 * not read; Hexen's beside Doom's), and the 2024 edition's files PrBoom+ does not play (Legacy of
 * Rust's id1*.wad and id24res.wad, the deathmatch maps iddm1.wad, extras.wad). */
#ifndef ADDONS_H
#define ADDONS_H

#include <stddef.h>

#define ADDON_MAX 64            /* add-ons a list holds */
#define ADDON_NAME 256          /* an entry's name in addons/ */

/* the maps a game plays: the classes of addon_class */
enum {
    AM_DOOM_E = 1,              /* ExMy in Doom's format: Doom, Heretic */
    AM_DOOM_M = 2,              /* MAPxx in Doom's format: Doom II, Plutonia, TNT */
    AM_HEXEN_M = 4,             /* MAPxx in Hexen's format: Hexen, Deathkings */
    AM_OTHER = 8,               /* any other map (UDMF, ExMy in Hexen's format) */
    AM_IWAD = 16,               /* a game's own file */
    AM_BAD = 32,                /* not a WAD, or not readable */
};

typedef struct {
    char name[ADDON_NAME];      /* its entry in addons/ */
    char label[64];             /* as shown: a known add-on's title, else its name without the ending */
} addon;

/* the classes of the WAD at path (AM_* bits; 0: a WAD without maps) */
unsigned addon_class(const char *path);
/* the add-ons in dir (a game's data folder's addons/) for a game whose maps are want (AM_*); deh:
 * patches alone too. Sorted by label; their number, at most max */
int addons_list(const char *dir, unsigned want, int deh, addon *out, int max);
/* the label of an entry's name */
void addon_label(const char *name, char *out, size_t n);

#endif
