/* SWARM: one note, and a crowd of voices that sing it. Five to a note, each a little off the others and
 * each wandering on its own. The screen is the crowd: it gathers round what is played.
 *
 *   BEES    five saws                                  GNATS   thin pulses, high up
 *   GEESE   a honk                                     FISH    soft and round, in fifths and octaves
 *   BATS    a squeak that falls into place             LOCUST  a rattle
 *   SQUID   slow and wet                               MOTHS   breath, and hardly any voice
 *   HORNET  two sliding pairs and a swoop: the big rave one (past MOTHS, on the encoder)
 *
 *   K1 SPREAD  how far apart they sing                 how far apart they fly
 *   K2 WANDER  how much each strays                    how much each strays
 *   K3 LIGHT   the filter opens                        brighter, wider wings
 *   K4 STING   the filter snaps shut on every note     they dart
 */
#include "internal.h"
#include "dsp.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { BEES, GNATS, GEESE, FISH, BATS, LOCUST, SQUID, MOTHS, HORNET };
#define NOSC 5
static struct { int algo; f32 spread, wander, light, sting, pwm; } SW;
static f32 pwm_ph;

static void swarm_block(const Blk *b)
{
    SW.algo = b->algo;
    SW.spread = b->k[0] * b->k[0] * 0.62f + b->k[0] * 0.05f;      /* semitones, to the one furthest off */
    SW.wander = b->k[1] * b->k[1] * 0.35f;
    SW.light = b->k[2];
    SW.sting = b->k[3];
    pwm_ph = fractf(pwm_ph + 0.43f * b->step);
    SW.pwm = 0.5f + (0.10f + 0.32f * b->k[0]) * tsin(pwm_ph);
}

static void swarm_note(Voice *v, const Blk *b)
{
    int i;
    (void)b;
    if (!v->u[0])
        v->u[0] = 0x5A3F1u + v->idx * 6151u;
    if (v->env < 0.001f) {
        for (i = 0; i < 6; i++)
            v->ph[i] = rng_f(&v->u[0]);
        for (i = 0; i < 6; i++)
            v->s[i] = 0.0f;
    }
    v->pan = (v->r1 - 0.5f) * 0.9f;
}

static void swarm_render(Voice *v, const Blk *b, f32 *out, int n)
{
    static const f32 OFF[NOSC] = {0.0f, 1.0f, -0.92f, 0.47f, -0.55f};
    /* what each sings against the note, and how loud */
    static const f32 RATIO[9][NOSC] = {
        {1, 1, 1, 1, 0.5f}, {1, 1, 1, 2, 2}, {1, 1, 1, 1, 1}, {1, 1, 0.5f, 1.5f, 2}, {1, 1, 2, 1.5f, 3}, {1, 1, 1, 0.5f, 1}, {1, 1, 1, 0.5f, 1}, {1, 1, 2, 1, 1.5f}, {1, 1, 1, 1, 0.5f},
    };
    static const f32 LEVEL[9][NOSC] = {
        {0.3f, 0.26f, 0.26f, 0.24f, 0.2f}, {0.3f, 0.24f, 0.24f, 0.16f, 0.16f}, {0.34f, 0.25f, 0.25f, 0.2f, 0.2f}, {0.42f, 0.3f, 0.22f, 0.14f, 0.16f}, {0.36f, 0.26f, 0.2f, 0.14f, 0.1f},
        {0.32f, 0.26f, 0.26f, 0.24f, 0.2f}, {0.32f, 0.26f, 0.26f, 0.26f, 0.2f}, {0.4f, 0.32f, 0.14f, 0.32f, 0.08f}, {0, 0, 0, 0, 0},
    };
    int algo = SW.algo > HORNET ? 0 : SW.algo, i, k;
    f32 t = v->age, pitch = v->pitch + b->bend, d[NOSC], g[NOSC], sum[CTRL], lo, bp, q = 0.75f, oct, track = (pitch - 60.0f) * (1.0f / 24.0f), chop = 1.0f, hz;
    Svf f;

    if (n > CTRL)
        n = CTRL;
    if (algo == BATS)
        pitch += 9.0f * exp2fx(-t * 28.0f);
    if (algo == SQUID)
        pitch -= 1.6f * exp2fx(-t * 9.0f);
    if (algo == HORNET)
        pitch -= 7.0f * exp2fx(-t * 14.0f);
    for (k = 0; k < NOSC; k++) {
        f32 off = OFF[k] * SW.spread + SW.wander * tsin(t * (0.31f + 0.13f * (f32)k) + v->r1 * 5.0f + (f32)k * 0.29f) * (k ? 1.0f : 0.25f);
        hz = mtof(pitch + off) * RATIO[algo][k];
        d[k] = minf(hz * b->isr, 0.3f);
        g[k] = LEVEL[algo][k] * sat((0.42f - hz * b->isr) * 10.0f);
    }
    for (i = 0; i < n; i++)
        sum[i] = 0.0f;
    if (algo == HORNET) {
        f32 pa = v->ph[0], pb = v->ph[1], pc = v->ph[4], d2 = d[1];
        for (i = 0; i < n; i++) {
            f32 qa = pa + SW.pwm, qb = pb + 1.0f - SW.pwm;
            if (qa >= 1.0f) qa -= 1.0f;
            if (qb >= 1.0f) qb -= 1.0f;
            sum[i] = (saw_bl(pa, d[0]) + saw_bl(qa, d[0]) + saw_bl(pb, d2) + saw_bl(qb, d2)) * 0.27f + 0.35f * tsin(pc);
            pa += d[0]; if (pa >= 1.0f) pa -= 1.0f;
            pb += d2; if (pb >= 1.0f) pb -= 1.0f;
            pc += d[4]; if (pc >= 1.0f) pc -= 1.0f;
        }
        v->ph[0] = pa; v->ph[1] = pb; v->ph[4] = pc;
    } else
        for (k = 0; k < NOSC; k++) {
            f32 p = v->ph[k], dk = d[k], gk = g[k];
            if (algo == FISH || algo == MOTHS) {
                f32 bend = algo == FISH ? 0.05f + 0.10f * SW.light : 0.02f;
                for (i = 0; i < n; i++) {
                    sum[i] += gk * tsin(p + bend * tsin(p));
                    p += dk; if (p >= 1.0f) p -= 1.0f;
                }
            } else if (algo == GNATS || algo == GEESE) {
                f32 duty = algo == GNATS ? 0.13f + 0.03f * (f32)k : 0.32f;
                for (i = 0; i < n; i++) {
                    sum[i] += gk * pulse_bl(p, dk, duty);
                    p += dk; if (p >= 1.0f) p -= 1.0f;
                }
            } else
                for (i = 0; i < n; i++) {
                    sum[i] += gk * saw_bl(p, dk);
                    p += dk; if (p >= 1.0f) p -= 1.0f;
                }
            v->ph[k] = p;
        }

    oct = 6.2f * SW.light + 4.2f * SW.sting * exp2fx(-t * (5.0f + 6.0f * SW.sting)) - 1.4f * SW.sting + track;
    switch (algo) {
    case GNATS: oct += 1.6f; break;
    case GEESE: q = 3.4f; oct = 2.1f + 1.7f * SW.light + 0.4f * track + (1.2f + 2.0f * SW.sting) * (exp2fx(-t * 7.0f) - exp2fx(-t * 40.0f)); break;
    case BATS: q = 1.6f; oct += 0.8f; break;
    case LOCUST: q = 1.3f; chop = 0.5f + 0.5f * tsin(t * (17.0f + 5.0f * v->r2)); chop = 0.22f + 0.78f * chop * chop; break;
    case SQUID: q = 3.0f; oct += 1.3f * tsin(t * 0.55f + v->r1) - 0.9f; break;
    case MOTHS: oct += 0.8f; chop = 0.8f + 0.2f * tsin(t * 7.0f + v->r1); break;
    default: break;
    }
    svf_set(&f, minf(110.0f * exp2fx(oct), 17000.0f), q + 1.8f * SW.sting, b->isr);
    v->s[5] += (chop - v->s[5]) * 0.12f;
    if (algo == MOTHS) {
        Svf a;
        svf_set(&a, mtof(pitch) * 2.0f, 2.2f, b->isr);
        for (i = 0; i < n; i++) {
            f32 x = noise_s(&v->u[0]) * 0.55f;
            SVF_TICK(a, &v->s[2], x, lo, bp);
            sum[i] += bp * (0.35f + 0.6f * SW.light);
            (void)lo;
        }
    }
    for (i = 0; i < n; i++) {
        SVF_TICK(f, v->s, sum[i], lo, bp);
        out[i] = softclip((algo == GEESE ? 0.4f * lo + 0.9f * bp : lo) * 1.15f) * v->s[5];
    }
}

/* ---- picture ---------------------------------------------------------------------------- */
#define NFLY 13
static struct { f32 x, y, vx, vy, sx, sy; } F[NFLY];
static uint32_t seen;
static f32 dart, flap, lev_s, midx = 120.0f, midy = 120.0f;

/* One creature of a kind, k big, looking along (dx, dy) */
static SMALL void creature(int kind, f32 x, f32 y, f32 k, f32 dx, f32 dy, f32 beat, f32 light, int i)
{
    f32 px = -dy, py = dx, wing = 0.35f + 0.65f * absf(sin_turns(beat)), s = 9.0f * k;
    int j, m, shut = fractf(beat * 0.013f + art_hash((uint32_t)i)) < 0.04f;
    f32 face = dx < 0.0f ? -1.0f : 1.0f;
    if (k < 0.05f)
        return;
#define AT(a, c) x + dx * (a) * s + px * (c) * s, y + dy * (a) * s + py * (c) * s
    if (kind != MOTHS) {                         /* a little dark round each, so a crowd stays legible */
        g_mode(G_PAINT);
        g_glow(x, y, s * 1.9f, 0.85f);
        g_mode(G_MAX);
    }
    switch (kind) {
    case BEES: case HORNET: {                    /* a striped body and two wings */
        f32 len = kind == HORNET ? 1.9f : 1.25f;
        for (j = -1; j <= 1; j += 2)
            g_ellipse(x - dx * s * 0.1f + px * s * 1.15f * (f32)j * wing, y - dy * s * 0.1f + py * s * 1.15f * (f32)j * wing, s * 0.62f, s * 0.62f, 1.4f, 0.45f + 0.5f * light);
        g_line(AT(-len, 0), AT(0.9f, 0), s * (kind == HORNET ? 0.85f : 1.25f), 1.0f);
        g_mode(G_PAINT);
        for (j = 0; j < 3; j++)
            g_line(AT(-0.15f - 0.55f * (f32)j, -0.6f), AT(-0.15f - 0.55f * (f32)j, 0.6f), s * 0.2f, 0.0f);
        g_mode(G_MAX);
        g_line(AT(-len, 0), AT(-len - 0.9f, 0), 1.6f, 1.0f);
        art_eyes(AT(0.85f, 0), s * 0.32f, s * 0.17f, (f32)shut, dx, dy);
        break;
    }
    case GNATS:                                  /* hardly anything, and legs */
        g_disc(x, y, s * 0.5f, 1.0f);
        for (j = -1; j <= 1; j += 2) {
            g_line(x, y, AT(-0.9f, 1.3f * (f32)j * wing), 1.2f, 0.4f + 0.5f * light);
            g_line(x, y, x + 4.0f * (f32)j * k, y + s * 1.3f, 1.0f, 0.6f);
        }
        break;
    case GEESE: {                                /* a neck out in front and two long wings */
        g_line(AT(-1.0f, 0), AT(0.4f, 0), s * 0.85f, 1.0f);
        g_line(AT(0.4f, 0), AT(1.9f, 0), s * 0.36f, 1.0f);
        g_disc(AT(2.0f, 0), s * 0.36f, 1.0f);
        g_line(AT(2.1f, 0), AT(2.75f, 0), 2.0f, 0.8f);
        for (j = -1; j <= 1; j += 2) {
            f32 q[8] = {AT(0.35f, 0.2f * (f32)j), AT(0.1f, 1.3f * (f32)j * wing), AT(-1.0f, 2.3f * (f32)j * wing), AT(-0.6f, 0.2f * (f32)j)};
            g_fill(q, 4, 0.35f + 0.3f * light);
            g_poly(q, 4, 1, 1.4f, 0.85f);
        }
        g_mode(G_PAINT);
        g_disc(AT(2.05f, 0), s * 0.11f, 0.0f);
        g_mode(G_MAX);
        break;
    }
    case FISH: {
        f32 w = 0.35f * sin_turns(beat * 0.25f), q[6];
        g_ellipse(x, y, s * (0.75f + 0.6f * absf(dx)), s * (0.75f + 0.6f * absf(dy)), 0.0f, 0.35f + 0.3f * light);
        g_ellipse(x, y, s * (0.75f + 0.6f * absf(dx)), s * (0.75f + 0.6f * absf(dy)), 1.8f, 1.0f);
        q[0] = x - dx * s * 1.1f; q[1] = y - dy * s * 1.1f;
        q[2] = x - dx * s * 2.2f + px * s * (0.8f + w); q[3] = y - dy * s * 2.2f + py * s * (0.8f + w);
        q[4] = x - dx * s * 2.2f - px * s * (0.8f - w); q[5] = y - dy * s * 2.2f - py * s * (0.8f - w);
        g_fill(q, 3, 0.9f);
        g_mode(G_PAINT);
        g_disc(x + dx * s * 0.65f, y + dy * s * 0.65f - 1.0f, s * 0.3f, 1.0f);
        if (!shut)
            g_disc(x + dx * s * 0.72f, y + dy * s * 0.72f - 1.0f, s * 0.15f, 0.0f);
        g_mode(G_MAX);
        break;
    }
    case BATS: {                                 /* always the right way up, near enough */
        f32 up = s * 1.1f * (wing - 0.5f);
        for (j = -1; j <= 1; j += 2) {
            f32 h = (f32)j, q[10];
            q[0] = x + h * s * 0.4f; q[1] = y - s * 0.2f;
            q[2] = x + h * s * 1.3f; q[3] = y - s * 0.5f - up;
            q[4] = x + h * s * 2.5f; q[5] = y + s * 0.2f - up;
            q[6] = x + h * s * 1.5f; q[7] = y + s * 0.35f - up * 0.4f;
            q[8] = x + h * s * 0.5f; q[9] = y + s * 0.6f;
            g_fill(q, 5, 0.25f + 0.35f * light);
            g_poly(q, 5, 1, 1.4f, 0.85f);
            g_line(x + h * s * 0.2f, y - s * 0.4f, x + h * s * 0.45f, y - s * 1.0f, 2.2f, 1.0f);
        }
        g_ellipse(x, y, s * 0.52f, s * 0.68f, 0.0f, 1.0f);
        art_eyes(x, y - s * 0.15f, s * 0.24f, s * 0.13f, (f32)shut, 0.0f, -1.0f);
        break;
    }
    case LOCUST:                                 /* long, with its knees up */
        g_line(x - face * s * 1.5f, y, x + face * s * 0.8f, y - s * 0.2f, s * 0.6f, 1.0f);
        g_line(x - face * s * 0.2f, y, x - face * s * 0.9f, y - s * (1.0f + 0.5f * wing), 1.8f, 0.9f);
        g_line(x - face * s * 0.9f, y - s * (1.0f + 0.5f * wing), x - face * s * 1.4f, y + s * 0.9f, 1.8f, 0.9f);
        g_line(x + face * s * 0.3f, y, x + face * s * 0.6f, y + s * 0.9f, 1.4f, 0.8f);
        g_line(x + face * s * 0.9f, y - s * 0.4f, x + face * s * 1.7f, y - s * 1.1f, 1.2f, 0.7f);
        g_mode(G_PAINT);
        g_disc(x + face * s * 0.75f, y - s * 0.24f, s * 0.15f, 0.0f);
        g_mode(G_MAX);
        break;
    case SQUID:                                  /* a hood, and arms that trail */
        g_beam(AT(1.5f, 0), AT(-0.1f, 0), s * 0.3f, s * 1.5f, 1.0f, 0.75f + 0.25f * light, 0.0f);
        g_disc(AT(-0.15f, 0), s * 0.76f, 1.0f);
        for (j = -2; j <= 2; j++) {
            f32 w = 0.22f * sin_turns(beat * 0.2f + 0.2f * (f32)j), c = 0.27f * (f32)j;
            g_line(AT(-0.6f, c), AT(-1.4f, c + w), 1.8f, 0.9f);
            g_line(AT(-1.4f, c + w), AT(-2.3f, c - w), 1.4f, 0.6f);
        }
        art_eyes(AT(-0.2f, 0), s * 0.36f, s * 0.19f, (f32)shut, dx, dy);
        break;
    default:                                     /* MOTHS: broad soft wings */
        for (j = -1; j <= 1; j += 2)
            for (m = 0; m < 2; m++) {
                f32 a = m ? -0.55f : 0.35f, c = (m ? 0.75f : 1.0f) * (f32)j * wing, r = s * (m ? 0.55f : 0.85f);
                f32 wx = x + dx * a * s + px * c * s, wy = y + dy * a * s + py * c * s;
                g_disc(wx, wy, r, 0.22f + 0.3f * light);
                g_ring(wx, wy, r, 1.4f, 0.95f);
                g_disc(wx, wy, r * 0.25f, 0.8f);
            }
        g_line(AT(-0.8f, 0), AT(0.7f, 0), s * 0.32f, 1.0f);
        g_line(AT(0.7f, 0), AT(1.3f, 0.45f), 1.2f, 0.9f);
        g_line(AT(0.7f, 0), AT(1.3f, -0.45f), 1.2f, 0.9f);
        break;
    }
#undef AT
}

/* where the i-th of them keeps, against the middle: each kind has its own way of going about together */
static void station(int kind, int i, f32 t, f32 *x, f32 *y)
{
    f32 h = art_hash((uint32_t)i + 3u), u = (f32)i / (f32)NFLY, r;
    switch (kind) {
    case GEESE:                                  /* a wedge */
        r = (f32)((i + 1) / 2);
        *x = 84.0f - r * 27.0f;
        *y = (i & 1 ? -1.0f : 1.0f) * r * 17.0f + 4.0f * sin_turns(t * 0.3f + u);
        break;
    case FISH:                                   /* a shoal, going round */
        r = i & 1 ? 96.0f : 56.0f;
        *x = cos_turns(t * 0.055f + u) * r;
        *y = sin_turns(t * 0.055f + u) * r * 0.8f + 5.0f * sin_turns(t * 0.4f + h);
        break;
    case LOCUST:                                 /* rows, hopping */
        *x = -78.0f + 39.0f * (f32)(i % 5) + (i / 5 == 1 ? 14.0f : 0.0f);
        *y = -52.0f + 48.0f * (f32)(i / 5) - 14.0f * absf(sin_turns(t * 0.7f + h));
        break;
    case SQUID:
        *x = 80.0f * sin_turns(u * 3.0f + t * 0.02f);
        *y = 84.0f * (1.0f - 2.0f * fractf(u + t * 0.045f));
        break;
    case BATS:                                   /* out of a cave: a figure of eight */
        *x = 88.0f * sin_turns(t * 0.10f + u);
        *y = 60.0f * sin_turns(t * 0.20f + u * 2.0f);
        break;
    case MOTHS:                                  /* round a light */
        r = i & 1 ? 92.0f : 54.0f;
        *x = cos_turns(t * (i & 1 ? 0.05f : 0.08f) + u) * r;
        *y = sin_turns(t * (i & 1 ? 0.05f : 0.08f) + u) * r;
        break;
    case HORNET:
        r = 26.0f + 60.0f * u;
        *x = cos_turns(t * 0.22f + u * 2.0f) * r;
        *y = sin_turns(t * 0.22f + u * 2.0f) * r;
        break;
    default:                                     /* a ball of them */
        r = 98.0f * sqrtfx((u * (f32)NFLY + 0.4f) / (f32)NFLY);
        *x = r * cos_turns(t * 0.045f + (f32)i * 0.381966f) + 9.0f * sin_turns(t * (0.5f + 0.4f * h) + h * 9.0f);
        *y = r * sin_turns(t * 0.045f + (f32)i * 0.381966f) + 9.0f * sin_turns(t * (0.6f + 0.3f * h) + h * 5.0f);
        break;
    }
}

/* Three ridges, one behind another, each filled so that it hides the last */
static SMALL void ridges(f32 t, f32 high, f32 rough, f32 a)
{
    int i, j;
    for (j = 0; j < 3; j++) {
        f32 p[2 * 17], base = 214.0f - high * (f32)(2 - j) * 0.5f;
        for (i = 0; i < 17; i++) {
            f32 x = 15.0f * (f32)i, u = x * 0.004f + t * 0.012f * (f32)(j + 1) + 0.37f * (f32)j;
            p[2 * i] = x;
            p[2 * i + 1] = base - high * (0.30f * sin_turns(u) + 0.16f * sin_turns(u * 2.7f)) - rough * 5.0f * sin_turns(u * 9.0f);
        }
        for (i = 0; i < 16; i++) {
            f32 q[8] = {p[2 * i], p[2 * i + 1], p[2 * i + 2] + 0.5f, p[2 * i + 3], p[2 * i + 2] + 0.5f, 246.0f, p[2 * i], 246.0f};
            g_mode(G_PAINT);
            g_fill(q, 4, 0.0f);
            g_mode(G_MAX);
            q[0] -= 1.0f; q[6] -= 1.0f; q[2] += 0.5f; q[4] += 0.5f;              /* (over its neighbours' edges: no seams) */
            g_fillv(q, 4, base - high * 0.45f, (0.10f + 0.06f * (f32)j) * a, 240.0f, 0.0f);
        }
        g_poly(p, 17, 0, 1.2f + 0.3f * (f32)j, (0.26f + 0.13f * (f32)j) * a);
    }
}

static SMALL void swarm_draw(const Vis *vis)
{
    static const f32 SIZE[9] = {1.0f, 0.95f, 0.8f, 1.0f, 0.95f, 1.0f, 0.95f, 1.0f, 0.95f};
    f32 dt = vis->dt, t = vis->t, spread = vis->k[0], wander = vis->k[1], light = vis->k[2], sting = vis->k[3], mt = smooth01(vis->algo_t), tx, ty, a;
    int algo = vis->algo > HORNET ? 0 : vis->algo, prev = vis->algo_prev > HORNET ? 0 : vis->algo_prev, i, on = 0;

    if (vis->fresh) {
        for (i = 0; i < NFLY; i++) {             /* in from outside */
            f32 an = (f32)i / (f32)NFLY;
            F[i].x = 120.0f + 170.0f * cos_turns(an);
            F[i].y = 120.0f + 170.0f * sin_turns(an);
            F[i].vx = F[i].vy = 0.0f;
            F[i].sx = 1.0f; F[i].sy = 0.0f;
        }
        seen = vis->notes;
        dart = 0.0f;
    }
    if (vis->notes != seen) {
        seen = vis->notes;
        dart = 1.0f;
    }
    dart = maxf(0.0f, dart - dt * 2.6f);
    lev_s += (sat(vis->level * 4.0f) - lev_s) * minf(1.0f, dt * 7.0f);
    flap += dt * (2.0f + 5.0f * lev_s + 4.0f * dart);
    for (i = 0; i < NVOICE; i++)
        on += vis->v[i].on && vis->v[i].gate;
    tx = on ? 120.0f + clampf((vis->last_pitch - 66.0f) * 1.7f, -38.0f, 38.0f) : 120.0f;
    ty = on ? 120.0f - clampf((vis->last_pitch - 66.0f) * 1.3f, -30.0f, 30.0f) : 120.0f;
    midx += (tx - midx) * minf(1.0f, dt * 4.0f);
    midy += (ty - midy) * minf(1.0f, dt * 4.0f);

    /* where they are: far things, faint */
    a = art_on(vis, BEES) + art_on(vis, HORNET); /* the comb, its cells lit by turns */
    if (a > 0.01f)
        for (i = 0; i < 42; i++) {
            f32 x = 20.0f + 40.0f * (f32)(i % 7) + ((i / 7) & 1 ? -20.0f : 0.0f), y = 14.0f + 42.0f * (f32)(i / 7), h = art_hash((uint32_t)i + 5u), q[12];
            int k;
            for (k = 0; k < 6; k++) {
                q[2 * k] = x + 23.0f * sin_turns((f32)k / 6.0f);
                q[2 * k + 1] = y + 26.0f * cos_turns((f32)k / 6.0f);
            }
            if (h > 0.55f)
                g_fill(q, 6, (0.05f + 0.13f * sat(sin_turns(t * 0.12f + h * 9.0f)) + 0.16f * lev_s * h) * a);
            g_poly(q, 6, 1, 1.2f, 0.24f * a);
        }
    a = art_on(vis, GEESE) + art_on(vis, BATS) + art_on(vis, LOCUST) + art_on(vis, GNATS);     /* a sky, and land under it */
    if (a > 0.01f) {
        f32 bat = art_on(vis, BATS), sx = 176.0f - 100.0f * bat, sy = 62.0f - 6.0f * bat, r = 24.0f + 10.0f * bat;
        g_glow(sx, sy, r * 2.6f, (0.22f + 0.2f * lev_s) * a);
        g_disc(sx, sy, r, 0.30f * a);
        g_ring(sx, sy, r, 1.4f, 0.6f * a);
        for (i = 0; i < 4; i++) {                /* thin cloud, or on the moon what there is on the moon */
            f32 h = art_hash((uint32_t)i + 21u), x = 300.0f * fractf(h + t * (0.008f + 0.006f * h)) - 40.0f;
            g_line(x, 24.0f + 28.0f * (f32)i, x + 46.0f + 30.0f * h, 24.0f + 28.0f * (f32)i, 1.2f, 0.28f * a);
            g_ring(sx + r * (0.9f * h - 0.5f), sy + r * (0.32f * (f32)i - 0.5f), 2.0f + 4.0f * h, 1.0f, 0.4f * bat);
        }
        ridges(t * (1.0f + 3.0f * art_on(vis, GEESE)), 46.0f + 20.0f * bat, bat, a);
    }
    a = art_on(vis, FISH) + art_on(vis, SQUID);  /* light from above, sand and weed below */
    if (a > 0.01f) {
        for (i = 0; i < 5; i++) {
            f32 x = 30.0f + 50.0f * (f32)i, w = 12.0f * sin_turns(t * 0.06f + 0.21f * (f32)i);
            g_beam(x, -10.0f, x - 60.0f + w, 215.0f, 10.0f, 34.0f, (0.24f + 0.2f * lev_s) * a, 0.0f, 1.0f);
        }
        ridges(0.0f, 22.0f, 0.0f, a);
        for (i = 0; i < 9; i++) {
            f32 h = art_hash((uint32_t)i + 33u), x = 6.0f + 28.0f * (f32)i, q[14];
            for (on = 0; on < 7; on++) {
                q[2 * on] = x + (f32)on * 1.6f * sin_turns(t * 0.16f + h - 0.09f * (f32)on);
                q[2 * on + 1] = 242.0f - (8.0f + 7.0f * h) * (f32)on;
            }
            g_poly(q, 7, 0, 2.6f, 0.4f * a);
        }
    }
    a = art_on(vis, MOTHS);                      /* a lamp: rings of light in the dark */
    if (a > 0.01f)
        for (i = 1; i < 6; i++)
            g_ring(midx, midy, 34.0f * (f32)i + 6.0f * fractf(t * 0.2f) + 8.0f * lev_s, 1.0f, (0.34f - 0.05f * (f32)i) * a);

    a = art_on(vis, MOTHS);                      /* the light they go round */
    if (a > 0.01f) {
        g_glow(midx, midy, 44.0f + 26.0f * lev_s, a * (0.5f + 0.5f * lev_s));
        g_disc(midx, midy, 6.0f + 5.0f * lev_s, a);
    }
    a = art_on(vis, FISH) + art_on(vis, SQUID);  /* bubbles */
    if (a > 0.01f)
        for (i = 0; i < 9; i++) {
            f32 h = art_hash((uint32_t)i + 60u);
            g_ring(16.0f + 26.0f * (f32)i + 5.0f * sin_turns(t * 0.3f + h), 240.0f - 240.0f * fractf(t * (0.05f + 0.06f * h) + h), 2.0f + 3.0f * h, 1.2f, 0.5f * a);
        }
    a = art_on(vis, LOCUST);                     /* grass */
    if (a > 0.01f)
        for (i = 0; i < 30; i++) {
            f32 h = art_hash((uint32_t)i + 90u), x = 4.0f + 8.0f * (f32)i;
            g_line(x, 240.0f, x + 5.0f * sin_turns(t * 0.15f + h) + 6.0f * (h - 0.5f), 222.0f - 20.0f * h, 1.6f, 0.45f * a);
        }

    for (i = 0; i < NFLY; i++) {
        f32 x, y, x0, y0, k = 0.55f + 0.85f * spread, sp, om = 3.0f + 5.0f * dart + 6.0f * sting * dart, z;
        station(algo, i, t, &x, &y);
        if (mt < 1.0f) {
            station(prev, i, t, &x0, &y0);
            x = lerpf(x0, x, mt);
            y = lerpf(y0, y, mt);
        }
        if (algo == GEESE)
            k = 0.7f + 0.4f * spread;
        k *= 1.0f - 0.35f * dart * (0.4f + 0.6f * sting);
        x = midx + x * k + wander * 34.0f * sin_turns(t * 0.41f + 7.0f * art_hash((uint32_t)i + 11u));
        y = midy + y * k + wander * 30.0f * sin_turns(t * 0.37f + 9.0f * art_hash((uint32_t)i + 31u));
        if (egg_t[EGG_HEART] >= 0.0f) {          /* (hidden: five keys down, and they make a heart) */
            f32 u = (f32)i / (f32)NFLY, s1 = sin_turns(u), w = smooth01(egg_t[EGG_HEART] * 1.5f), g = 5.6f + 0.5f * sin_turns(t * 1.2f);
            x = lerpf(x, 120.0f + g * 16.0f * s1 * s1 * s1, w);
            y = lerpf(y, 112.0f - g * (13.0f * cos_turns(u) - 5.0f * cos_turns(2.0f * u) - 2.0f * cos_turns(3.0f * u) - cos_turns(4.0f * u)), w);
            om = 9.0f;
        }
        spring(&F[i].x, &F[i].vx, clampf(x, 14.0f, 226.0f), om, dt);
        spring(&F[i].y, &F[i].vy, clampf(y, 14.0f, 226.0f), om, dt);
        sp = F[i].vx * F[i].vx + F[i].vy * F[i].vy;
        if (algo == GEESE || algo == LOCUST) {
            F[i].sx += (1.0f - F[i].sx) * minf(1.0f, dt * 6.0f);
            F[i].sy += (0.12f * sin_turns(t * 0.4f + (f32)i * 0.2f) - F[i].sy) * minf(1.0f, dt * 6.0f);
        } else if (sp > 30.0f) {
            f32 r = rsqrtf(sp), w = minf(1.0f, dt * 7.0f);
            F[i].sx += (F[i].vx * r - F[i].sx) * w;
            F[i].sy += (F[i].vy * r - F[i].sy) * w;
        }
        sp = rsqrtf(F[i].sx * F[i].sx + F[i].sy * F[i].sy + 1e-6f);
        z = 0.55f + 0.85f * (f32)i / (f32)(NFLY - 1) + 0.22f * lev_s;     /* the far ones small and faint, and drawn first */
        g_dim(0.5f + 0.5f * (f32)i / (f32)(NFLY - 1));
        if (mt < 0.5f && prev != algo)           /* it closes up as one and opens as the other */
            creature(prev, F[i].x, F[i].y, SIZE[prev] * z * (1.0f - 2.0f * mt), F[i].sx * sp, F[i].sy * sp, flap + (f32)i * 0.31f, light, i);
        else
            creature(algo, F[i].x, F[i].y, SIZE[algo] * z * (prev != algo ? 2.0f * mt - 1.0f : 1.0f), F[i].sx * sp, F[i].sy * sp, flap + (f32)i * 0.31f, light, i);
    }
    g_dim(1.0f);
}

const InstDef inst_swarm = {
    "SWARM",
    {255, 200, 60},
    {"SPREAD", "WANDER", "LIGHT", "STING"},
    {"BEES", "GNATS", "GEESE", "FISH", "BATS", "LOCUST", "SQUID", "MOTHS", "HORNET"},
    {{45, 25, 62, 20}, 0, {4, 55, 80, 38}, {0, 55, 0, 0}, {0, 3, 22, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.4f,
    swarm_block, swarm_note, swarm_render, 0, swarm_draw,
};
