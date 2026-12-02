/* scene.c - The 3D scene behind Pinedra Collection's menus (scene.h), in the logo's linework: a faint
 * grid floor running toward a dim yellow horizon, wireframe polyhedra (Pinedra: Pineda and
 * polyhedra) turning above it, their edges yellow and white lines, the faces left open as the
 * mark's are, and dust. Cheap in pixels: the core fills about a pixel a clock, so the sky is the
 * clear colour and the large layers are kept to bands. */
#include <math.h>
#include <stdlib.h>

#include "scene.h"
#include "splash_mesh.h"
#include "ui.h"

#define PI 3.14159265f

typedef struct { float x, y, z; } v3;
static v3 V(float x, float y, float z) { v3 r = { x, y, z }; return r; }
static v3 add(v3 a, v3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static v3 sub(v3 a, v3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static v3 scl(v3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static v3 cross(v3 a, v3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static v3 norm(v3 a) { float l = sqrtf(dot(a, a)); return l > 0 ? scl(a, 1 / l) : a; }

typedef struct { float m[9]; } m3;
static m3 rot(v3 axis, float ang)
{
    v3 u = norm(axis);
    float c = cosf(ang), s = sinf(ang), t = 1 - c;
    m3 r = { { t * u.x * u.x + c, t * u.x * u.y - s * u.z, t * u.x * u.z + s * u.y,
               t * u.x * u.y + s * u.z, t * u.y * u.y + c, t * u.y * u.z - s * u.x,
               t * u.x * u.z - s * u.y, t * u.y * u.z + s * u.x, t * u.z * u.z + c } };
    return r;
}
static v3 mul(const m3 *m, v3 v)
{
    return V(m->m[0] * v.x + m->m[1] * v.y + m->m[2] * v.z, m->m[3] * v.x + m->m[4] * v.y + m->m[5] * v.z,
             m->m[6] * v.x + m->m[7] * v.y + m->m[8] * v.z);
}

static unsigned rng = 0x9E3779B9u;
static float rnd(void) { rng = rng * 1664525u + 1013904223u; return (rng >> 8) / 16777216.0f; }

/* ---- the polyhedra ------------------------------------------------------------------------- */

#define MAXPV 12
#define MAXPF 20
typedef struct {
    int nv, nf, ne;
    v3 v[MAXPV];
    int f[MAXPF][3];
    int e[30][2];
} solid;
static solid solids[3];

static void solid_finish(solid *s)
{
    /* faces outward and counter-clockwise, the edges once each */
    s->ne = 0;
    for (int i = 0; i < s->nf; i++) {
        v3 a = s->v[s->f[i][0]], b = s->v[s->f[i][1]], c = s->v[s->f[i][2]];
        v3 n = cross(sub(b, a), sub(c, a));
        if (dot(n, add(add(a, b), c)) < 0) {
            int t = s->f[i][1];
            s->f[i][1] = s->f[i][2], s->f[i][2] = t;
        }
        for (int k = 0; k < 3; k++) {
            int p = s->f[i][k], q = s->f[i][(k + 1) % 3], dup = 0;
            for (int j = 0; j < s->ne; j++)
                if ((s->e[j][0] == p && s->e[j][1] == q) || (s->e[j][0] == q && s->e[j][1] == p))
                    dup = 1;
            if (!dup)
                s->e[s->ne][0] = p, s->e[s->ne][1] = q, s->ne++;
        }
    }
}

static void solids_init(void)
{
    solid *t = &solids[0];
    static const float tv[4][3] = { { 1, 1, 1 }, { -1, -1, 1 }, { -1, 1, -1 }, { 1, -1, -1 } };
    static const int tf[4][3] = { { 0, 1, 2 }, { 0, 3, 1 }, { 0, 2, 3 }, { 1, 3, 2 } };
    t->nv = 4, t->nf = 4;
    for (int i = 0; i < 4; i++)
        t->v[i] = scl(V(tv[i][0], tv[i][1], tv[i][2]), 0.62f);
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 3; k++)
            t->f[i][k] = tf[i][k];
    solid_finish(t);

    solid *o = &solids[1];
    o->nv = 6, o->nf = 8;
    o->v[0] = V(1, 0, 0), o->v[1] = V(-1, 0, 0), o->v[2] = V(0, 1, 0);
    o->v[3] = V(0, -1, 0), o->v[4] = V(0, 0, 1), o->v[5] = V(0, 0, -1);
    int n = 0;
    for (int a = 0; a < 2; a++)
        for (int b = 2; b < 4; b++)
            for (int c = 4; c < 6; c++)
                o->f[n][0] = a, o->f[n][1] = b, o->f[n][2] = c, n++;
    solid_finish(o);

    solid *ic = &solids[2];
    const float p = 1.618034f, k = 1 / sqrtf(1 + p * p);
    static const float iv[12][3] = { { -1, 1, 0 }, { 1, 1, 0 }, { -1, -1, 0 }, { 1, -1, 0 }, { 0, -1, 1 }, { 0, 1, 1 },
                                     { 0, -1, -1 }, { 0, 1, -1 }, { 1, 0, -1 }, { 1, 0, 1 }, { -1, 0, -1 }, { -1, 0, 1 } };
    static const int ifc[20][3] = { { 0, 11, 5 }, { 0, 5, 1 }, { 0, 1, 7 }, { 0, 7, 10 }, { 0, 10, 11 },
                                    { 1, 5, 9 }, { 5, 11, 4 }, { 11, 10, 2 }, { 10, 7, 6 }, { 7, 1, 8 },
                                    { 3, 9, 4 }, { 3, 4, 2 }, { 3, 2, 6 }, { 3, 6, 8 }, { 3, 8, 9 },
                                    { 4, 9, 5 }, { 2, 4, 11 }, { 6, 2, 10 }, { 8, 6, 7 }, { 9, 8, 1 } };
    ic->nv = 12, ic->nf = 20;
    for (int i = 0; i < 12; i++) {
        float x = iv[i][0], y = iv[i][1], z = iv[i][2];
        /* (±1, ±p, 0) and its rotations, from the table's unit pattern */
        float vx = x == 0 ? 0 : x, vy = y == 0 ? 0 : y, vz = z == 0 ? 0 : z;
        if (i < 4)
            vy *= p;
        else if (i < 8)
            vz *= p;
        else
            vx *= p;
        ic->v[i] = scl(V(vx, vy, vz), k);
    }
    for (int i = 0; i < 20; i++)
        for (int j = 0; j < 3; j++)
            ic->f[i][j] = ifc[i][j];
    solid_finish(ic);
}

/* The horizon's line halfway between Config's header (the tabs and the logo) and its pages (the
 * games; 0.11.9): scene_draw's off-centre frustum puts it there. The polyhedra, which floated above
 * eye level (the camera 2.1 units up, they 1.4 to 6.9) and so above the horizon, would then be out
 * of the picture: the camera is 6 units up and they float 1 to 4.6 units over the floor, below eye
 * level, over the floor between the horizon and the middle of the screen. (Tried at 640 x 480 and
 * 1280 x 720: the camera at 4.5 kept them closer to the horizon; unchanged, they went into the
 * header.) */
#ifndef CAM_Y
#define CAM_Y 6.0f
#endif
#ifndef OBJ_Y0
#define OBJ_Y0 1.0f
#define OBJ_YR 3.6f
#endif
static const v3 CAM = { 0, CAM_Y, 6 };
static const float PITCH = 7;           /* degrees down */

#define NOBJ 9
static struct {
    int solid;
    v3 pos, axis;                       /* pos: where it starts, x then drifting */
    float size, spin, bob, phase;
    unsigned edge;
    float bright;
    float vx, range, wave;              /* the drift: sideways, within -range..range; the slow wave's rate */
} obj[NOBJ];
#define DRIFT_W 0.9f                    /* half a 16:9 screen's width at a distance of 1 (tan 26 x 16/9 = 0.87), and some */

#define NDUST 60
static struct { v3 p; float s, a, sp; } dust[NDUST];

void scene_init(void)
{
    solids_init();
    for (int i = 0; i < NOBJ; i++) {
        obj[i].solid = i % 3;
        float side = (i % 2) ? 1 : -1;
        obj[i].pos = V(side * (3.5f + rnd() * 11), OBJ_Y0 + rnd() * OBJ_YR, -6 - rnd() * 26);
        obj[i].axis = V(rnd() - 0.5f, 1, rnd() - 0.5f);
        obj[i].size = 0.7f + rnd() * 1.5f;
        obj[i].spin = 0.15f + rnd() * 0.35f;
        obj[i].bob = 0.15f + rnd() * 0.3f;
        obj[i].phase = rnd() * 6.28f;
        obj[i].edge = (i % 3 == 2) ? P_WHITE : P_YELLOW;
        obj[i].bright = 0.6f + rnd() * 0.4f;
    }
    for (int i = 0; i < NDUST; i++) {
        dust[i].p = V((rnd() - 0.5f) * 50, rnd() * 12, -rnd() * 60);
        dust[i].s = 0.03f + rnd() * 0.06f;
        dust[i].a = 0.2f + rnd() * 0.5f;
        dust[i].sp = 0.1f + rnd() * 0.3f;
    }
    /* the drift (0.11.4: the polyhedra move slowly over the screen as they turn): each crosses the
     * screen sideways in 60 to 120 s, either way, out of sight at one side and in again at the
     * other, outside a 16:9 screen with room for its size; up and down a little in a slow wave.
     * Each starts anywhere along its way and goes its own direction: sent toward the middle first,
     * from both sides, they met there in a heap after 20 s */
    for (int i = 0; i < NOBJ; i++) {
        float d = CAM.z - obj[i].pos.z;
        obj[i].range = d * DRIFT_W + 2.5f * obj[i].size;
        obj[i].pos.x = (rnd() * 2 - 1) * obj[i].range;
        obj[i].vx = (rnd() < 0.5f ? -1 : 1) * 2 * 0.65f * d / (60 + rnd() * 60);
        obj[i].wave = 0.03f + rnd() * 0.04f;
    }
}

/* ---- drawing ------------------------------------------------------------------------------- */


static void put3(v3 p, col c) { vb_put(p.x, p.y, p.z, 0, 0, c); }

/* No line thinner on the screen than MIN_PX (the floor's lines coming from the horizon toward the
 * viewer flickered like noise in the middle of the screen). The core takes two samples a pixel: a
 * line thinner than their spacing lies between them or on them depending on where it is, and as it
 * moves it comes and goes, along all its length or in pieces. The floor's lines across, 0.045 units
 * wide, were under half a pixel high from about 10 units away, so the band below the horizon blinked
 * as they scrolled; the far edges of the polyhedra and the dust the same way. Where a line would be
 * thinner it is drawn MIN_PX wide and as much fainter (all three are added light: the same light
 * over more pixels), so it fades into the distance instead of flickering. */
#define MIN_PX 1.5f

/* the screen's pixels per world unit along dir at p (scene_draw's camera and projection), 0 near
 * or behind the camera */
static float px_per(v3 p, v3 dir)
{
    float cp = cosf(PITCH * PI / 180), sp = sinf(PITCH * PI / 180), f = ui_H / 2 / tanf(26 * PI / 180);
    float sx[2], sy[2];
    for (int i = 0; i < 2; i++) {
        v3 e = sub(i ? add(p, scl(dir, 0.01f)) : p, CAM);
        float y = e.y * cp - e.z * sp, z = e.y * sp + e.z * cp;    /* glRotatef(PITCH, 1, 0, 0) */
        if (z > -0.2f)
            return 0;
        sx[i] = f * e.x / -z, sy[i] = f * y / -z;
    }
    return hypotf(sx[1] - sx[0], sy[1] - sy[0]) / 0.01f;
}

/* a width w along dir at p, at least MIN_PX on the screen; *a fainter by as much as it grew */
static float widen(v3 p, v3 dir, float w, float *a)
{
    float k = px_per(p, dir);
    if (k <= 0 || w * k >= MIN_PX)
        return w;
    float w2 = MIN_PX / k;
    *a *= w / w2;
    return w2;
}

static void quad3(v3 a, v3 b, v3 c, v3 d, col ca, col cb, col cc, col cd)
{
    put3(a, ca); put3(b, cb); put3(c, cc);
    put3(a, ca); put3(c, cc); put3(d, cd);
}

/* a line on the floor (y = 0) from a to b, w wide (at least MIN_PX on the screen: widen), its
 * colour fading with distance; in n short pieces: the core walks a triangle's whole bounding box,
 * and a long diagonal line's box is half the screen. A line across (along x) is seen in the middle
 * of the screen: its width there, where its ends far off to the sides would make it less */
static void floor_line(v3 a, v3 b, float w, col c, float fade_far, int n)
{
    v3 d = norm(sub(b, a)), side = V(-d.z, 0, d.x);
    int across = fabsf(d.x) > fabsf(d.z);
    for (int i = 0; i < n; i++) {
        v3 p = add(a, scl(sub(b, a), (float)i / n)), q = add(a, scl(sub(b, a), (float)(i + 1) / n));
        col cp = c, cq = c;
        cp.a *= fmaxf(0, 1 - (-p.z) / fade_far);
        cq.a *= fmaxf(0, 1 - (-q.z) / fade_far);
        float wp = widen(across ? V(CAM.x, p.y, p.z) : p, side, w, &cp.a);
        float wq = widen(across ? V(CAM.x, q.y, q.z) : q, side, w, &cq.a);
        v3 sp = scl(side, wp / 2), sq = scl(side, wq / 2);
        quad3(sub(p, sp), add(p, sp), add(q, sq), sub(q, sq), cp, cp, cq, cq);
    }
}

/* an edge as a strip facing the camera (short enough on the screen to stay whole: pieces cost
 * more in vertices than they save in walked area) */
static void edge_strip(v3 a, v3 b, float w, col c)
{
    v3 mid = scl(add(a, b), 0.5f);
    v3 side = norm(cross(sub(b, a), sub(mid, CAM)));
    col ca = c, cb = c;
    v3 sa = scl(side, widen(a, side, w, &ca.a) / 2), sb = scl(side, widen(b, side, w, &cb.a) / 2);
    quad3(sub(a, sa), add(a, sa), add(b, sb), sub(b, sb), ca, ca, cb, cb);
}

void scene_draw(float t, float pulse, float horizon)
{
    vb_flush();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float n = 0.1f, f = 200, th = n * tanf(26 * PI / 180), s = 0;
    if (horizon > 0) {
        /* the horizon's line straight ahead: where the camera puts it (NDC), moved to where it is
         * wanted by an off-centre frustum, the picture shifted, not turned */
        float cp = cosf(PITCH * PI / 180), sp = sinf(PITCH * PI / 180);
        v3 e = sub(V(CAM.x, 0, -89.8f), CAM);
        float y = e.y * cp - e.z * sp, z = e.y * sp + e.z * cp;
        s = (1 - 2 * horizon) - y / -z / tanf(26 * PI / 180);
    }
    glFrustum(-th * ui_W / ui_H, th * ui_W / ui_H, -th - s * th, th - s * th, n, f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(PITCH, 1, 0, 0);
    glTranslatef(-CAM.x, -CAM.y, -CAM.z);
    glDisable(GL_DEPTH_TEST);
    vb_texture(0);

    /* the horizon: a dim band of yellow light behind everything, and its reflection on the floor */
    blend_add();
    float glow = 0.16f + 0.06f * pulse;
    col hv = C(P_YELLOW, glow), hz = C(P_YELLOW, 0), hm = C(P_WHITE, 0.06f + 0.06f * pulse);
    quad3(V(-160, 0, -90), V(160, 0, -90), V(160, 10, -90), V(-160, 10, -90), hv, hv, hz, hz);
    quad3(V(-160, 0, -89.9f), V(160, 0, -89.9f), V(160, 3, -89.9f), V(-160, 3, -89.9f), hm, hm, hz, hz);
    col fv = C(P_YELLOW, 0.10f + 0.04f * pulse);
    quad3(V(-160, 0, -90), V(160, 0, -90), V(160, 0, -40), V(-160, 0, -40), fv, fv, hz, hz);
    /* the grid: lines toward the horizon, and across, coming closer */
    col gl = C(P_WHITE, 0.20f + 0.08f * pulse);
    /* toward the horizon: short pieces near the camera, where a piece is large on the screen */
    for (int i = -16; i <= 16; i++) {
        static const float zs[] = { 4, 2, 0, -2, -4.5f, -7.5f, -11, -16, -23, -33, -50, -90 };
        for (int k = 0; k + 1 < (int)(sizeof zs / sizeof zs[0]); k++)
            floor_line(V(i * 2.5f, 0, zs[k]), V(i * 2.5f, 0, zs[k + 1]), 0.045f, gl, 90, 1);
    }
    /* across: horizontal on the screen, so their boxes are thin whole */
    float scroll = fmodf(t * 1.1f, 2.5f);
    for (int k = 0; k < 36; k++) {
        float z = 4 - k * 2.5f + scroll;
        floor_line(V(-40, 0, z), V(40, 0, z), 0.045f, gl, 90, 1);
    }
    /* the horizon's line */
    col hl = C(P_YELLOW, 0.50f + 0.25f * pulse);
    quad3(V(-160, 0.0f, -89.8f), V(160, 0.0f, -89.8f), V(160, 0.35f, -89.8f), V(-160, 0.35f, -89.8f), hl, hl, hz, hz);
    vb_flush();

    /* the polyhedra, wireframes: their edges as strips facing the camera, an edge between two
     * faces turned away fainter (the far side, seen through the open faces) */
    static v3 w[MAXPV];
    blend_add();
    for (int i = 0; i < NOBJ; i++) {
        const solid *s = &solids[obj[i].solid];
        m3 r = rot(obj[i].axis, t * obj[i].spin + obj[i].phase);
        float r2 = 2 * obj[i].range, x = fmodf(obj[i].pos.x + obj[i].vx * t + obj[i].range, r2);
        x = (x < 0 ? x + r2 : x) - obj[i].range;
        v3 c = V(x, obj[i].pos.y + sinf(t * obj[i].bob + obj[i].phase) * 0.35f
                    + sinf(t * obj[i].wave + obj[i].phase * 1.7f) * 0.6f, obj[i].pos.z);
        for (int k = 0; k < s->nv; k++)
            w[k] = add(c, scl(mul(&r, s->v[k]), obj[i].size));
        int front[MAXPF];
        for (int fi = 0; fi < s->nf; fi++) {
            v3 a = w[s->f[fi][0]], b = w[s->f[fi][1]], cc = w[s->f[fi][2]];
            front[fi] = dot(cross(sub(b, a), sub(cc, a)), sub(CAM, a)) > 0;
        }
        float al = (0.38f + 0.22f * pulse) * obj[i].bright;
        for (int e = 0; e < s->ne; e++) {
            int p = s->e[e][0], q = s->e[e][1], seen = 0;
            for (int fi = 0; fi < s->nf; fi++) {
                int has = 0;
                for (int k = 0; k < 3; k++)
                    has += s->f[fi][k] == p || s->f[fi][k] == q;
                if (has == 2 && front[fi])
                    seen = 1;
            }
            edge_strip(w[p], w[q], 0.035f * obj[i].size, C(obj[i].edge, (seen ? 1 : 0.35f) * al));
        }
    }

    /* dust, rising */
    blend_add();
    for (int i = 0; i < NDUST; i++) {
        v3 p = dust[i].p;
        p.y = fmodf(p.y + t * dust[i].sp, 12);
        float k = 1, s = widen(p, V(1, 0, 0), 2 * dust[i].s, &k) / 2;
        col dc = C(i % 3 ? P_WHITE : P_YELLOW, dust[i].a * 0.7f * k * k);     /* (a speck: k both ways) */
        put3(V(p.x - s, p.y - s, p.z), dc); put3(V(p.x + s, p.y - s, p.z), dc); put3(V(p.x, p.y + s, p.z), dc);
    }
    vb_flush();
    blend_alpha();
}

/* ---- the logo ------------------------------------------------------------------------------ */

static void shape(int k, float cx, float cy, float s, float yaw, float ox, float oy, col c)
{
    const mesh_shape *m = &mesh_shapes[k];
    float cyw = cosf(yaw), syw = sinf(yaw), D = 4 * (mesh_shapes[0].box[3] - mesh_shapes[0].box[1]);
    for (int i = 0; i < m->ntri * 3; i++) {
        float x = m->tri[2 * i] - ox, y = m->tri[2 * i + 1] - oy;
        float X = x * cyw, Z = x * syw, p = D / (D - Z);
        vb_put(cx + X * p * s, cy - y * p * s, 0, 0, 0, c);
    }
}

/* the mark: its lines (shape 0, stroked and joined in splash_mesh.h), turning about its upright
 * axis; a shine passes over them as light */
void scene_mark_a(float x, float y, float h, float yaw, float shine, float a)
{
    const float *b = mesh_shapes[0].box;
    float ox = (b[0] + b[2]) / 2, oy = (b[1] + b[3]) / 2, s = h / (b[3] - b[1]);
    vb_texture(0);
    blend_alpha();
    shape(0, x, y, s, yaw, ox, oy, C(mesh_shapes[0].rgb, a));
    if (shine > 0) {
        blend_add();
        shape(0, x, y, s, yaw, ox, oy, C(P_WHITE, 0.55f * shine * a));
        blend_alpha();
    }
}

void scene_mark(float x, float y, float h, float yaw, float shine) { scene_mark_a(x, y, h, yaw, shine, 1); }

/* the lockup: the mark's lines and the letters, in the artwork's colours; the mark (shape 0) turns
 * about the upright through its own centre, where it stands in the lockup */
void scene_lockup(float x, float y, float w, float yaw, float shine)
{
    float s = w / MESH_LOCKUP_W;
    const float *b = mesh_shapes[0].box;
    float mx = (b[0] + b[2]) / 2, my = (b[1] + b[3]) / 2;
    int n = (int)(sizeof mesh_shapes / sizeof mesh_shapes[0]);
    vb_texture(0);
    blend_alpha();
    shape(0, x + mx * s, y - my * s, s, yaw, mx, my, C(mesh_shapes[0].rgb, 1));
    for (int k = 1; k < n; k++)
        shape(k, x, y, s, 0, 0, 0, C(mesh_shapes[k].rgb, 1));
    if (shine > 0) {
        blend_add();
        shape(0, x + mx * s, y - my * s, s, yaw, mx, my, C(P_WHITE, 0.5f * shine));
        for (int k = 1; k < n; k++)
            shape(k, x, y, s, 0, 0, 0, C(P_WHITE, 0.5f * shine));
        blend_alpha();
    }
}
