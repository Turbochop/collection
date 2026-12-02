/* gamecfg.h - a game's window size in the game's own configuration file: Pinedra Collection shows the
 * size the game keeps (changed in its own menu too) and writes a change there. Without a file, or
 * a size in it, the game's start script passes Pinedra's (settings/GAME.cfg's res=, 640 x 480
 * without), and the game saves it; the script checks the same line (ports/launcher/settings.sh). */
#ifndef GAMECFG_H
#define GAMECFG_H

/* the configuration file of Config's entry id below the game's directory, by the game's data
 * alternative (Quake III: the full game's or the demo's); NULL none known */
const char *gamecfg_file(const char *id, int data);
/* the size the game keeps: 1 read into w, h; -1 kept in a way Config cannot tell (a mode it has
 * no size for); 0 none (no file, or no size in it). dir: the game's directory. */
int gamecfg_read(const char *dir, const char *id, int data, int *w, int *h);
/* the size into the game's file: 1 written, 0 no file or no size in it (the start script passes
 * Pinedra's), -1 failed */
int gamecfg_write(const char *dir, const char *id, int data, int w, int h);

#endif
