/* What the pictures of KEYS, BARS, BREATH and KIT share: each is one set of parts with a layout an
 * algorithm, and an algorithm change slides every part from its place in one to its place in the next. */
#pragma once
#include "internal.h"

/* A repeatable random number, 0..1 */
static inline f32 art_hash(uint32_t i)
{
    i = i * 747796405u + 2891336453u;
    i = ((i >> ((i >> 28) + 4u)) ^ i) * 277803737u;
    return (f32)((i ^ (i >> 22)) >> 8) * (1.0f / 16777216.0f);
}

static inline int art_pc(f32 pitch) { return ((int)(pitch + 0.5f) % 12 + 12) % 12; }

/* How much of an algorithm's own ornament shows: 1 on it, crossing over as it is left or arrived at */
static inline f32 art_on(const Vis *v, int algo)
{
    f32 mt = smooth01(v->algo_t);
    return (v->algo == algo ? mt : 0.0f) + (mt < 1.0f && v->algo_prev == algo ? 1.0f - mt : 0.0f);
}

/* An outline of n points on its way from one shape to another (coordinates 0..240) */
static inline void art_outline(const uint8_t (*from)[2], const uint8_t (*to)[2], f32 t, int n, f32 *xy)
{
    int i;
    for (i = 0; i < n; i++) {
        xy[2 * i] = lerpf((f32)from[i][0], (f32)to[i][0], t);
        xy[2 * i + 1] = lerpf((f32)from[i][1], (f32)to[i][1], t);
    }
}

/* The same, drawn with its corners rounded off (each cut twice): at most 16 points */
static inline void art_round(const f32 *xy, int n, f32 w, f32 a)
{
    f32 p[2 * 64], q[2 * 64];
    int i, k, pass, m = imin(n, 16);
    for (i = 0; i < 2 * m; i++)
        p[i] = xy[i];
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < m; i++)
            for (k = 0; k < 2; k++) {
                f32 a0 = p[2 * i + k], a1 = p[2 * ((i + 1) % m) + k];
                q[4 * i + k] = lerpf(a0, a1, 0.25f);
                q[4 * i + 2 + k] = lerpf(a0, a1, 0.75f);
            }
        m *= 2;
        for (i = 0; i < 2 * m; i++)
            p[i] = q[i];
    }
    g_poly(p, m, 1, w, a);
}

/* Two eyes, cut out of what is lit. shut 0..1 closes them to a line. (hx, hy): which way is up. */
static inline void art_eyes(f32 x, f32 y, f32 gap, f32 r, f32 shut, f32 hx, f32 hy)
{
    int s;
    g_mode(G_PAINT);
    for (s = -1; s <= 1; s += 2) {
        f32 ex = x - hy * gap * (f32)s, ey = y + hx * gap * (f32)s;
        if (shut > 0.5f)
            g_line(ex + hy * r, ey - hx * r, ex - hy * r, ey + hx * r, 1.6f, 0.0f);
        else
            g_disc(ex, ey, r, 0.0f);
    }
    g_mode(G_MAX);
}

/* The blur of a string's swing: a curve from one end to the other that reaches (px, py) on the way */
static inline void art_bow(f32 x0, f32 y0, f32 px, f32 py, f32 x1, f32 y1, f32 w, f32 a)
{
    f32 p[2 * 11];
    int i;
    f32 cx = 2.0f * px - 0.5f * (x0 + x1), cy = 2.0f * py - 0.5f * (y0 + y1);
    for (i = 0; i <= 10; i++) {
        f32 u = (f32)i * 0.1f, v = 1.0f - u;
        p[2 * i] = v * v * x0 + 2.0f * u * v * cx + u * u * x1;
        p[2 * i + 1] = v * v * y0 + 2.0f * u * v * cy + u * u * y1;
    }
    g_poly(p, 11, 0, w, a);
}

/* The outline of a big oval, as a line of 40 pieces: g_ellipse looks at every pixel of the box round it */
static __attribute__((unused)) SMALL void art_oval(f32 x, f32 y, f32 rx, f32 ry, f32 w, f32 a)
{
    f32 p[2 * 40];
    int i;
    for (i = 0; i < 40; i++) {
        p[2 * i] = x + rx * cos_turns((f32)i * 0.025f);
        p[2 * i + 1] = y + ry * sin_turns((f32)i * 0.025f);
    }
    g_poly(p, 40, 1, w, a);
}
