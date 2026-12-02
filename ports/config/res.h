/* res.h - the places of Pinedra Collection's Resolution menu (config.c, pk_open_game; the host check
 * tests/restest.c). The menu lists the games' sizes by their pixels (config.c, RES) and, before the
 * first of them, "640 x 240": 640 x 480 with the driver's PND_240P (driver 0.5.15), which
 * draws the game's 640 x 480 in 240 lines for a 15 kHz CRT. That entry is no size of its own: the
 * game runs at 640 x 480 (RES[def]) and its settings file holds crt_240p=1 beside it.
 * The place is there in every game's menu since 0.18.0 (until then only while the Settings page's
 * "Enable 240p mode" was on, crt_240p=1 in settings/all.cfg). (Until Config 0.11.1 left and right
 * stepped through the places: res_step, gone with them.) */
#ifndef PND_CONFIG_RES_H
#define PND_CONFIG_RES_H

/* the row's place of the size RES[k] (k from 0) with the 240p switch on or off: 0 is 640 x 240,
 * 1 + k the size itself. The switch counts at 640 x 480 (RES[def]) only: the driver halves no
 * other size */
static inline int res_place(int k, int p240, int def) { return p240 && k == def ? 0 : k + 1; }

/* a place's size and switch */
static inline void res_of_place(int place, int def, int *k, int *p240)
{
    *p240 = place == 0;
    *k = place == 0 ? def : place - 1;
}

#endif
