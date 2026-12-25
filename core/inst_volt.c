/* VOLT: a digital synth with something wrong with it. A plain wave, and eight ways of bending it out of
 * shape. The screen is the wave itself gone round in a ring, plugged in at the bottom.
 *
 *   PINCH  the wave hurries through its first half      FEED   it listens to itself
 *   CROSS  multiplied by another that does not fit      SYNC   started over before it is done
 *   DICE   another wave of steps for every note         STALL  chopped up in time, some of it an octave off
 *   SPARK  a crackle that rings                         MELT   it will not hold still
 *
 *   K1 BEND    how far out of shape                     how far the ring is
 *   K2 SHOCK   further still as a note begins           it jumps
 *   K3 TEAR    it slips and drops out                   slices of the picture slip
 *   K4 CLOCK   run too slowly: fewer samples            the ring in corners
 */
#include "internal.h"
#include "dsp.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { PINCH, FEED, CROSS, SYNC, DICE, STALL, SPARK, MELT };
static struct { int algo; f32 bend, shock, tear, clock, six; } VT;

static void volt_block(const Blk *b)
{
    VT.algo = b->algo & 7;
    VT.bend = b->k[0];
    VT.shock = b->k[1];
    VT.tear = b->k[2];
    VT.clock = b->k[3];
    VT.six = b->bpm * (4.0f / 60.0f);             /* sixteenths a second */
}

static void volt_note(Voice *v, const Blk *b)
{
    int i;
    (void)b;
    if (!v->u[0])
        v->u[0] = 0x7E51Au + v->idx * 4409u;
    v->u[1] = v->note * 2654435761u + 77u;       /* DICE: the same note is the same wave */
    if (v->env < 0.001f) {
        v->ph[0] = v->ph[1] = v->ph[2] = 0.0f;
        for (i = 0; i < 14; i++)
            v->s[i] = 0.0f;
    }
    v->q[0] = 0;
    v->pan = (v->r1 - 0.5f) * 0.5f;
}

static void volt_render(Voice *v, const Blk *b, f32 *out, int n)
{
    int algo = VT.algo, i, step;
    f32 t = v->age, pitch = v->pitch + b->bend, f, d = sat(VT.bend + VT.shock * exp2fx(-t * 6.0f)), pa = v->ph[0], pb = v->ph[1], level = 1.0f, lo, bp;
    f32 soft = clampf(exp2fx((72.0f - pitch) * (1.0f / 24.0f)), 0.3f, 1.0f);       /* (high up, bend it less: it only fizzes) */
    Svf q;

    if (algo == MELT)
        pitch += d * (0.9f * tsin(t * 0.9f) * minf(1.0f, t * 0.7f) + 0.25f * tsin(t * 5.3f) * minf(1.0f, t));
    if (VT.tear > 0.01f) {                        /* TEAR: every so often it slips, or is not there */
        if (v->q[0])
            v->q[0]--;
        else if (rng_f(&v->u[0]) < VT.tear * VT.tear * 0.05f) {
            v->q[0] = 4u + (rng_next(&v->u[0]) >> 8) % 40u;
            v->q[1] = (rng_next(&v->u[0]) >> 8) % 4u;
        }
        if (v->q[0]) {
            if (v->q[1] == 0) level = 0.0f;
            else if (v->q[1] == 1) pitch += 12.0f;
            else if (v->q[1] == 2) pitch += 19.0f;
            else pitch -= 12.0f;
        }
    }
    if (algo == STALL) {                         /* a sixteenth at a time */
        static const uint8_t GATE[8] = {15, 9, 14, 5, 15, 11, 6, 13};
        f32 s16 = t * VT.six;
        step = (int)s16 & 15;
        if (d > 0.08f) {
            f32 u = fractf(s16);
            if (!((GATE[step >> 1] >> ((step & 1) * 2 + (u > 0.5f))) & 1u)) level *= 1.0f - minf(1.0f, d * 1.5f);
            if (d > 0.35f && (step == 3 || step == 6 || step == 11 || step == 14)) pitch += 12.0f;
            if (d > 0.7f && step == 13) pitch += 7.0f;
        }
    }
    f = minf(mtof(pitch) * b->isr, 0.3f);

    switch (algo) {
    case PINCH: {
        f32 a = 0.5f - 0.47f * d * soft, ia = 0.5f / a, ib = 0.5f / (1.0f - a);
        for (i = 0; i < n; i++) {
            out[i] = -tsin((pa < a ? pa * ia : 0.5f + (pa - a) * ib) + 0.25f) * 0.75f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    }
    case FEED: {
        f32 y1 = v->s[0], y2 = v->s[1], fb = 0.23f * d * soft;
        for (i = 0; i < n; i++) {
            f32 y = tsin(pa + fb * (y1 + y2) * 0.7f);
            y2 = y1;
            y1 = y;
            out[i] = y * 0.75f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
        }
        v->s[0] = y1; v->s[1] = y2;
        break;
    }
    case CROSS: {
        f32 g = minf(f * (1.0f + 1.26f * (f32)(1 + (int)(VT.bend * 3.99f))), 0.4f), m = 0.85f * d;
        for (i = 0; i < n; i++) {
            f32 y = tsin(pa);
            out[i] = (y * (1.0f - 0.45f * m) + m * (y + 0.3f) * tsin(pb)) * 0.75f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
            pb += g; if (pb >= 1.0f) pb -= 1.0f;
        }
        break;
    }
    case SYNC: {
        f32 r = 1.0f + 6.0f * d * soft;
        for (i = 0; i < n; i++) {
            f32 w = 1.0f - pa, s = fractf(pa * r);
            out[i] = ((1.0f - 2.0f * s) * w * minf(1.0f, pa * 24.0f) * 0.7f + 0.4f * tsin(pa)) * 0.8f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    }
    case DICE: {
        f32 w[17], dr = 0.95f * d;
        uint32_t r = v->u[1] | 1u;
        for (i = 0; i < 16; i++)
            w[i] = lerpf(tsin(((f32)i + 0.5f) * 0.0625f), rng_s(&r) * 0.9f + 0.45f * tsin(((f32)i + 0.5f) * 0.0625f), dr);
        w[16] = w[0];
        for (i = 0; i < n; i++) {
            f32 x = pa * 16.0f, u;
            int k = (int)x & 15;
            u = x - (f32)k;
            u = sat((u - 0.5f) * (1.0f + 9.0f * d * soft) + 0.5f);       /* from joined up to steps */
            out[i] = (w[k] + (w[k + 1] - w[k]) * u) * 0.7f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    }
    case STALL:
        svf_set(&q, minf(mtof(pitch) * (3.0f + 14.0f * d), 15000.0f), 1.3f, b->isr);
        for (i = 0; i < n; i++) {
            f32 x = saw_bl(pa, f) * 0.6f + pulse_bl(pa, f, 0.25f) * 0.3f;
            SVF_TICK(q, &v->s[2], x, lo, bp);
            out[i] = lo * 0.85f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    case SPARK: {                                /* each time round, a ring that dies away */
        f32 r = 2.0f + 15.0f * d * soft;
        for (i = 0; i < n; i++) {
            f32 w = 1.0f - pa, w2 = w * w;
            out[i] = (tsin(pa * r) * w2 * w2 * 0.95f + 0.38f * tsin(pa) + noise_s(&v->u[0]) * 0.10f * d * w2 * w2) * 0.8f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    }
    default: {                                   /* MELT */
        f32 ix = 0.05f + 0.32f * d * soft * (0.6f + 0.4f * tsin(t * 0.37f)), g = f * 1.004f;
        for (i = 0; i < n; i++) {
            out[i] = (tsin(pa + ix * tsin(pb * 2.0f)) + 0.5f * tsin(pb)) * 0.55f;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
            pb += g; if (pb >= 1.0f) pb -= 1.0f;
        }
        break;
    }
    }
    v->ph[0] = pa; v->ph[1] = pb;
    {                                            /* the gaps, without clicks, and CLOCK */
        f32 g = v->s[5], held = v->s[6], hold = v->s[7], rate = VT.clock < 0.02f ? 1.0f : lerpf(0.7f, 0.05f, sqrtfx(VT.clock));
        if (t < 0.002f)
            g = level;
        for (i = 0; i < n; i++) {
            g += (level - g) * 0.02f;
            if (rate < 1.0f) {
                hold += rate;
                if (hold >= 1.0f) {
                    hold -= 1.0f;
                    held = out[i];
                }
                out[i] = held;
            }
            out[i] *= g;
        }
        v->s[5] = g; v->s[6] = held; v->s[7] = hold;
    }
}

/* ---- picture ---------------------------------------------------------------------------- */
#define NPT 96
#define NZAP 7
static f32 jolt, joltv, lev_s, spin, rip, pulse_t;
static uint32_t seen;
static struct { f32 an, life, seed; } Z[NZAP];
static int next_z;

/* how far out each one's ring is at u, 0..1 round it (0 to the right, a quarter is down) */
static f32 ring_at(int algo, f32 u, f32 d, f32 t, uint32_t roll)
{
    f32 x;
    switch (algo) {
    case PINCH: x = 0.5f + 0.5f * cos_turns(u - 0.75f); return 56.0f + 38.0f * d * x * x * x * x - 22.0f * d * (1.0f - x);
    case FEED: return 60.0f + (8.0f + 22.0f * d) * sin_turns(u * 5.0f + 0.22f * d * sin_turns(u * 5.0f + t * 0.4f) * 2.0f + t * 0.12f);
    case CROSS: x = sin_turns(u * 2.0f); return 66.0f + 26.0f * d - (18.0f + 44.0f * d) * x * x + 7.0f * d * sin_turns(u * 7.0f + t * 0.3f);
    case SYNC: return 48.0f + (12.0f + 32.0f * d) * (1.0f - fractf(u * 9.0f + t * 0.1f));
    case DICE: return 58.0f + (10.0f + 34.0f * d) * (art_hash((uint32_t)(u * 15.999f) + roll * 16u) * 2.0f - 1.0f);
    case STALL: return (int)(u * 14.0f + t * 0.5f) & 1 ? 62.0f + 24.0f * d : 62.0f - 26.0f * d;
    case SPARK: x = 1.0f - absf(2.0f * fractf(u * 8.0f + t * 0.06f) - 1.0f); return 42.0f + (14.0f + 46.0f * d) * x * x * x;
    default: x = maxf(0.0f, sin_turns(u)); return 54.0f + 10.0f * d * sin_turns(u * 3.0f + t * 0.17f) + 46.0f * d * x * x * (0.5f + 0.5f * sin_turns(u * 7.0f + 0.1f * sin_turns(t * 0.2f)));
    }
}

static SMALL void volt_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, bend = vis->k[0], shock = vis->k[1], tear = vis->k[2], clock = vis->k[3], mt = smooth01(vis->algo_t), d, p[2 * NPT], e;
    int algo = vis->algo & 7, prev = vis->algo_prev & 7, i, k, shut, rot;
    uint32_t tick = (uint32_t)(t * 14.0f), roll = vis->notes;

    if (vis->fresh) {
        jolt = 0.6f;
        joltv = 0.0f;
        seen = vis->notes;
        for (i = 0; i < NZAP; i++) Z[i].life = 0.0f;
    }
    if (vis->notes != seen) {
        seen = vis->notes;
        joltv += 9.0f + 9.0f * shock;
        rip = 1.0f;
        pulse_t = 0.0f;
        for (i = 0; i < 2; i++) {
            Z[next_z].an = rng_f(vis->rng);
            Z[next_z].life = 1.0f;
            Z[next_z].seed = rng_f(vis->rng) * 1000.0f;
            next_z = (next_z + 1) % NZAP;
        }
    }
    spring_z(&jolt, &joltv, 0.0f, 13.0f, 0.3f, dt);
    lev_s += (sat(vis->level * 4.0f) - lev_s) * minf(1.0f, dt * 10.0f);
    rip = maxf(0.0f, rip - dt * 2.5f);
    pulse_t += dt * 1.8f;
    spin = fractf(spin + dt * (0.012f + 0.04f * lev_s));
    d = sat(0.18f + 0.82f * bend + 0.5f * shock * maxf(jolt, 0.0f));
    e = sat(jolt);

    /* the board it is on: a grid of points that it pushes away, and a wave that goes out through them */
    for (i = 0; i < 100; i++) {
        f32 gx = 12.0f + 24.0f * (f32)(i % 10), gy = 12.0f + 24.0f * (f32)(i / 10), dx = gx - 120.0f, dy = gy - 106.0f;
        f32 dist = sqrtfx(dx * dx + dy * dy) + 1.0f, near = sat(1.0f - absf(dist - 170.0f * pulse_t) * (1.0f / 26.0f)) * sat(1.6f - pulse_t);
        f32 push = (9.0f * lev_s + 12.0f * near) / dist;
        if ((i & 15) == 0)
            G_POLL();
        g_disc(gx + dx * push, gy + dy * push, 1.0f + 1.0f * near, 0.24f + 0.5f * near);
        if (art_hash((uint32_t)i) < 0.22f)       /* and a few tracks between them */
            g_line(gx + dx * push, gy + dy * push, gx + dx * push + (i & 1 ? 24.0f : 0.0f), gy + dy * push + (i & 1 ? 0.0f : 24.0f), 1.0f, 0.18f + 0.3f * near);
    }

    /* what it is plugged in with */
    {
        f32 u0 = fractf(1.25f - (algo != MELT && algo != PINCH ? spin * mt : 0.0f)), x0 = 120.0f, top, y0, x1, y1;
        top = 106.0f + lerpf(ring_at(prev, u0, d, t, roll), ring_at(algo, u0, d, t, roll), mt) * (1.0f + 0.16f * jolt);
        y0 = top;
        for (i = 1; i <= 12; i++) {
            f32 u = (f32)i / 12.0f, near = sat(1.0f - 6.0f * absf(1.0f - u - pulse_t));
            x1 = 120.0f + 58.0f * u * u + 14.0f * sin_turns(u * 1.2f + t * 0.05f) * u;
            y1 = top + (244.0f - top) * u;
            g_line(x0, y0, x1, y1, 3.0f + 4.0f * near, 0.5f + 0.5f * near);
            x0 = x1;
            y0 = y1;
        }
    }

    g_glow(120.0f, 106.0f, 40.0f + 16.0f * lev_s, 0.12f + 0.26f * lev_s);          /* it glows from inside */

    rot = algo != MELT && algo != PINCH;
    for (k = 2; k >= 0; k--) {                   /* the ring, and what is left of it a moment ago */
        f32 lag = (f32)k * 0.07f, amp = 1.0f + 0.16f * jolt * (1.0f - 0.3f * (f32)k) - 0.10f * (f32)k, turn = rot ? spin * mt : 0.0f, a = k ? 0.42f / (f32)k : 1.0f;
        if (k && lev_s < 0.02f && bend < 0.01f)
            continue;
        G_POLL();
        for (i = 0; i < NPT; i++) {
            f32 u = (f32)i / (f32)NPT, r, x, y;
            if (clock > 0.03f) {                 /* CLOCK: only so many corners */
                f32 m = (f32)ifloor(lerpf(40.0f, 5.0f, sqrtfx(clock)));
                u = (f32)ifloor(u * m + 0.5f) / m;
                u -= u >= 1.0f ? 1.0f : 0.0f;
            }
            r = ring_at(algo, u, d, t - lag, roll);
            if (mt < 1.0f)
                r = lerpf(ring_at(prev, u, d, t - lag, roll), r, mt);
            r += 15.0f * vis->scope[(vis->scope_pos + (int)(u * (f32)(SCOPE_N - 1))) & (SCOPE_N - 1)] * minf(1.0f, 8.0f * minf(u, 1.0f - u));
            x = 120.0f + cos_turns(u + turn) * r * amp;
            y = 106.0f + sin_turns(u + turn) * r * amp;
            if (tear > 0.02f) {                  /* TEAR: slices of it slip */
                uint32_t band = (uint32_t)(maxf(y, 0.0f) * (1.0f / 17.0f)) + tick * 31u;
                if (art_hash(band) < tear * (0.35f + 0.5f * rip))
                    x += (art_hash(band + 7u) - 0.5f) * 80.0f * tear;
            }
            p[2 * i] = x;
            p[2 * i + 1] = y;
        }
        g_poly(p, NPT, 1, k ? 1.4f : 3.0f + 1.4f * lev_s, a);
    }

    for (i = 0; i < NZAP; i++)                   /* it gives off sparks */
        if (Z[i].life > 0.0f) {
            f32 r = 74.0f + 26.0f * d, x0 = 120.0f + cos_turns(Z[i].an) * r, y0 = 106.0f + sin_turns(Z[i].an) * r;
            for (k = 1; k <= 5; k++) {
                f32 h = art_hash((uint32_t)Z[i].seed + (uint32_t)k + tick * 13u) - 0.5f, an = Z[i].an + h * 0.07f, rr = r + 11.0f * (f32)k;
                f32 x1 = 120.0f + cos_turns(an) * rr, y1 = 106.0f + sin_turns(an) * rr;
                g_line(x0, y0, x1, y1, 3.0f - 0.45f * (f32)k, Z[i].life);
                x0 = x1;
                y0 = y1;
            }
            Z[i].life -= dt * 4.0f;
        }

    /* its face: each fault does something else to it */
    shut = fractf(t * 0.16f) < 0.02f || e > 0.97f;
    g_mode(G_PAINT);
    g_glow(120.0f, 108.0f, 40.0f, 0.95f);        /* (dark behind it, so it is read) */
    g_mode(G_MAX);
    for (i = -1; i <= 1; i += 2) {
        f32 x = 120.0f + 15.0f * (f32)i, y = 100.0f + (algo == MELT ? 5.0f * (f32)i * bend * sin_turns(t * 0.2f) : 0.0f), r = 5.0f + 2.0f * e;
        if (algo == STALL && (tick & 7u) < 2u && lev_s > 0.05f)
            continue;
        if (shut) {
            g_line(x - r, y, x + r, y, 2.4f, 1.0f);
        } else if (algo == CROSS) {
            g_line(x - 4.0f, y - 4.0f, x + 4.0f, y + 4.0f, 2.4f, 1.0f);
            g_line(x - 4.0f, y + 4.0f, x + 4.0f, y - 4.0f, 2.4f, 1.0f);
        } else if (algo == DICE)
            g_rect(x - r, y - r, 2.0f * r, 2.0f * r, 1.0f);
        else if (algo == FEED) {
            g_ring(x, y, r + 1.0f, 1.8f, 1.0f);
            g_disc(x + 2.5f * cos_turns(t * 0.7f), y + 2.5f * sin_turns(t * 0.7f), 2.0f, 1.0f);
        } else
            g_disc(x, y, i < 0 && algo == SYNC ? r * 0.6f : r, 1.0f);
    }
    if (egg_t[EGG_SAD] < 0.0f)
        g_ellipse(120.0f, 119.0f, 5.0f + 5.0f * lev_s, 1.6f + 7.0f * lev_s, 2.0f, 0.95f);
    else {                                       /* (hidden: everything right up, and it has had enough) */
        f32 u = fractf(egg_t[EGG_SAD] * 0.7f);
        g_arc(120.0f, 128.0f, 11.0f, 0.57f, 0.93f, 2.6f, 1.0f);
        g_disc(135.0f, 108.0f + 40.0f * u * u, 3.2f, sat(4.0f * (1.0f - u)));
        g_line(135.0f, 102.0f + 40.0f * u * u, 135.0f, 107.0f + 40.0f * u * u, 2.0f, sat(4.0f * (1.0f - u)));
    }
}

const InstDef inst_volt = {
    "VOLT",
    {176, 132, 255},
    {"BEND", "SHOCK", "TEAR", "CLOCK"},
    {"PINCH", "FEED", "CROSS", "SYNC", "DICE", "STALL", "SPARK", "MELT"},
    {{42, 35, 0, 0}, 0, {0, 60, 72, 34}, {0, 55, 0, 0}, {0, 3, 16, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.4f,
    volt_block, volt_note, volt_render, 0, volt_draw,
};
