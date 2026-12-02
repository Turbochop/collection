/* scene.h - The 3D scene behind Pinedra Collection's menus, and the logo drawn from the start
 * animation's geometry (assets/branding/splash_mesh.h). */
#ifndef SCENE_H
#define SCENE_H

void scene_init(void);
/* the background at time t (seconds); pulse: 0..1, a short brightening (a page change); horizon:
 * where the horizon's line lies on the screen, a fraction of its height from the top (0: where the
 * camera puts it) */
void scene_draw(float t, float pulse, float horizon);
/* the mark (its lines) in the 2D layer: centre x, y, height h (units), turned by yaw
 * (radians, about the vertical), shine 0..1 brightens it */
void scene_mark(float x, float y, float h, float yaw, float shine);
/* the same at alpha a (a game's picture before it is there, or without one) */
void scene_mark_a(float x, float y, float h, float yaw, float shine, float a);
/* the lockup (the mark and "Pinedra GPU") centred at x, y, width w; the mark turned by yaw (radians,
 * about its own upright axis), the letters standing */
void scene_lockup(float x, float y, float w, float yaw, float shine);

#endif
