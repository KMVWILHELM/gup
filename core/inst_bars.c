/* BARS: things struck with a mallet, from recordings of each, a steel drum that is made as it plays, and a
 * rubbed wine glass. The screen is the
 * twelve bars, tubes, tines or glasses of an octave, and the two mallets that take turns at them.
 *
 *   K1 RING     how long a bar rings                  how far its ripples go
 *   K2 MALLET   yarn .. brass                         fat fluffy heads .. small hard ones
 *   K3 MOTOR    the fans under a vibraphone's bars    the fans turn, and the light with them
 *   K4 ROLL     held notes are struck over and over   the mallets flutter
 */
#include "internal.h"
#include "dsp.h"
#include "smp.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { VIBES, MARIMBA, GLOCK, XYLO, TUBES, STEEL, THUMB, GLASS };

static const struct { uint8_t bank; f32 ring, transpose, level; } BA[NALGO] = {
    /* VIBES   */ {SMP_VIBES, 1.3f, 0.0f, 2.4f},
    /* MARIMBA */ {SMP_MARIMBA, 1.0f, 0.0f, 2.6f},
    /* GLOCK   */ {SMP_GLOCK, 0.5f, 12.0f, 1.6f},
    /* XYLO    */ {SMP_XYLO, 1.0f, 12.0f, 2.2f},
    /* TUBES   */ {SMP_TUBES, 1.6f, 0.0f, 2.2f},
    /* STEEL   */ {SMP_VIBES, 1.0f, 0.0f, 1.0f},
    /* THUMB   */ {SMP_THUMB, 1.2f, 0.0f, 2.4f},
    /* GLASS   */ {SMP_GLASS, 1.0f, 0.0f, 1.9f},
};

#define NSTEEL 6                                 /* a steel drum note's partials */
static struct { int algo; f32 ring, mallet, motor, roll, ph; } B;

static void bars_block(const Blk *b)
{
    B.algo = b->algo & 7;
    B.ring = exp2fx((b->k[0] - 0.5f) * 4.0f) * BA[B.algo].ring;
    B.mallet = b->k[1];
    B.motor = b->k[2];
    B.roll = b->k[3];
    B.ph = fractf(B.ph + b->step * lerpf(1.5f, 8.0f, B.motor));
}

/* s[0], s[1]: how loud each of the two blows still is; s[2]: seconds to the next blow of a roll; s[3]: what
 * a blow cut off, dying away; s[4], s[5]: MALLET's filter and the ring's; u[1]: whose turn it is */
static void bars_note(Voice *v, const Blk *b)
{
    f32 pitch = v->target + b->bend + BA[B.algo].transpose;
    v->q[1] = (uint32_t)smp_pick(BA[B.algo].bank, pitch);
    smp_start(&v->r[0]);
    smp_start(&v->r[1]);
    v->s[0] = 1.0f;
    v->s[1] = v->s[3] = v->s[4] = v->s[5] = 0.0f;
    v->s[2] = 0.12f;
    v->u[1] = 0;
    if (B.algo == STEEL) {
        int k;
        for (k = 0; k < NSTEEL; k++)
            v->s[6 + k] = v->ph[k] = 0.0f;
        v->s[12] = v->s[13] = 0.0f;
        v->u[2] = 0x2545F491u + v->serial * 7919u;
    }
}

/* STEEL: a note hammered into a drum's skin. The stick sets its first partial going, and the skin, bending,
 * hands that on to the octave and the ones above, which swell a moment after: the "pwang" of it. Each partial
 * is fed from what the stick left and dies in its own time, so a roll piles up as a real one does. The octave
 * is a hair sharp, and beats. s[6..11]: the partials; s[12]: what the stick left; s[13]: its tick */
static const struct { f32 mult, level, tau; } SP[NSTEEL] = {
    {1.0f, 0.25f, 0.62f}, {2.004f, 0.95f, 0.50f}, {3.004f, 0.40f, 0.26f},
    {4.01f, 0.34f, 0.22f}, {5.02f, 0.12f, 0.11f}, {6.03f, 0.14f, 0.09f},
};

static void steel_hit(Voice *v, f32 hard)
{
    v->s[12] = minf(v->s[12] + hard, 1.6f);
    v->s[13] = hard;
    v->s[6] = minf(v->s[6] + 0.8f * hard, 1.5f);
}

static void steel_render(Voice *v, const Blk *b, f32 *out, int n)
{
    f32 pitch = v->pitch + b->bend, hz = mtof(pitch), m = clampf(B.mallet + 0.45f * ((f32)v->vel * (1.0f / 127.0f) - 1.0f), 0.0f, 1.0f);
    f32 inc[NSTEEL], da[NSTEEL], a[NSTEEL], ph[NSTEEL], tick = v->s[13], lp = v->s[4], tb = (f32)n * b->isr, kt = 1.0f - onepole_k(0.0035f, b->sr);
    f32 low = exp2fx((67.0f - pitch) * (1.0f / 30.0f)), bend = 0.10f * v->s[12];      /* (struck, it starts a little sharp) */
    uint32_t rng = v->u[2];
    int i, k;
    if (v->u[1] == 0u || (B.roll > 0.03f && v->gate)) {          /* the first blow, and ROLL's */
        v->s[2] -= tb;
        if (v->u[1] == 0u || v->s[2] <= 0.0f) {
            steel_hit(v, v->u[1] ? 0.55f + 0.2f * v->r2 : 1.0f);
            v->s[2] = v->u[1] ? maxf(v->s[2] + 1.0f / lerpf(5.0f, 22.0f, B.roll), 0.0f) : 0.12f;
            v->u[1]++;
        }
    }
    for (k = 0; k < NSTEEL; k++) {
        f32 tone = k == 0 ? 1.0f : (k == 1 ? lerpf(0.55f, 1.2f, m) : lerpf(0.12f, 1.9f, m)), f = hz * SP[k].mult * (1.0f + bend * 0.0578f);
        f32 want = v->s[6 + k] * exp2fx(-1.4427f * tb / (SP[k].tau * low * B.ring)) + v->s[12] * SP[k].level * tone * tb / 0.026f;
        if (f > 0.42f * b->sr)
            want = 0.0f;
        inc[k] = f * b->isr;
        a[k] = v->s[6 + k];
        ph[k] = v->ph[k];
        da[k] = (want - a[k]) / (f32)n;
        v->s[6 + k] = want;
    }
    v->s[12] *= exp2fx(-1.4427f * tb / 0.026f);
    for (i = 0; i < n; i++) {
        f32 x = 0.0f, w;
        for (k = 0; k < NSTEEL; k++) {
            x += a[k] * tsin(ph[k]);
            a[k] += da[k];
            ph[k] += inc[k];
            if (ph[k] >= 1.0f) ph[k] -= 1.0f;
        }
        rng = rng * 1664525u + 1013904223u;
        w = (f32)(int32_t)rng * (1.0f / 2147483648.0f);
        lp += 0.3f * (w - lp);
        x += (lp * 0.5f + (w - lp) * 0.35f * m) * tick * (0.25f + 0.75f * m);
        tick *= kt;
        out[i] = softclip(x * 0.45f) * 0.62f;
    }
    for (k = 0; k < NSTEEL; k++)
        v->ph[k] = ph[k];
    v->s[13] = tick;
    v->s[4] = lp;
    v->u[2] = rng;
}

static void bars_render(Voice *v, const Blk *b, f32 *out, int n)
{
    int bank = BA[B.algo].bank, glass = B.algo == GLASS, i, j;
    f32 pitch = v->pitch + b->bend + BA[B.algo].transpose, tmp[CTRL], fix = v->s[3], lp = v->s[4], dull = v->s[5];
    const SmpZone *z = smp_zone(bank, v->q[1], pitch);
    f32 m = clampf(B.mallet + 0.45f * ((f32)v->vel * (1.0f / 127.0f) - 1.0f), 0.0f, 1.0f), hz = mtof(pitch);
    f32 top = m < 0.5f ? lerpf(0.06f, 1.0f, m * 2.0f) : 1.0f + (m - 0.5f) * 3.0f;
    f32 k = onepole_k(1.0f / (H1_TAU * (300.0f + 1.6f * hz)), b->sr), kl, kd = 1.0f, tau = 1.0f, swell = 1.0f;
    uint32_t inc = smp_inc(z, pitch, b->isr);
    if (n > CTRL) n = CTRL;
    if (B.algo == STEEL) {
        steel_render(v, b, out, n);
        return;
    }
    if (!glass) {
        tau = clampf(z->t60 * B.ring * exp2fx((z->key - 2.0f - pitch) * (1.0f / 24.0f)), 0.03f, 12.0f);
        kd = 1.0f - onepole_k(tau, b->sr);
        kl = 900.0f + 2.0f * hz + 13000.0f * exp2fx(-v->age * 2.0f / tau);
    } else {
        kl = 14000.0f;
        swell = 1.0f - 0.7f * B.roll * (0.5f - 0.5f * tsin(v->age * lerpf(2.0f, 7.0f, B.roll) + 0.25f));
    }
    kl = onepole_k(1.0f / (H1_TAU * kl), b->sr);
    if (!glass && B.roll > 0.03f && v->gate) {   /* ROLL: the other mallet comes down */
        v->s[2] -= (f32)n * b->isr;
        if (v->s[2] <= 0.0f) {
            f32 was = 0.0f;
            v->s[2] = maxf(v->s[2] + 1.0f / lerpf(5.0f, 22.0f, B.roll), 0.0f);
            v->u[1] ^= 1u;
            j = (int)(v->u[1] & 1u);
            if (v->s[j] > 0.0005f) {             /* (what it still sounded is let down gently) */
                SmpR r = v->r[j];
                smp_read(z, &r, inc, z->gain, &was, 1, 0);
                fix += was * v->s[j];
            }
            smp_start(&v->r[j]);
            v->s[j] = 0.8f + 0.2f * v->r2;
        }
    }
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    for (j = 0; j < 2; j++) {
        f32 g = v->s[j];
        if (g < 0.0005f)
            continue;
        smp_read(z, &v->r[j], inc, z->gain, tmp, n, 0);
        for (i = 0; i < n; i++) {
            out[i] += tmp[i] * g;
            g *= kd;
        }
        v->s[j] = g;
    }
    for (i = 0; i < n; i++) {
        f32 x = out[i] + fix;
        fix *= 0.985f;
        lp += k * (x - lp);
        x = lp + top * (x - lp);
        dull += kl * (x - dull);
        out[i] = softclip(dull) * BA[B.algo].level * swell;
    }
    v->s[3] = absf(fix) < 1.0e-6f ? 0.0f : fix;
    v->s[4] = lp;
    v->s[5] = dull;
}

static void bars_post(const Blk *b, f32 *l, f32 *r, int n)
{
    static f32 g0 = 1.0f, g1 = 1.0f;
    f32 a = 1.0f - 0.7f * B.motor * (0.5f + 0.5f * tsin(B.ph)), c = 1.0f - 0.7f * B.motor * (0.5f + 0.5f * tsin(B.ph + 0.2f));
    f32 da = (a - g0) / (f32)n, dc = (c - g1) / (f32)n;
    int i;
    (void)b;
    for (i = 0; i < n; i++) {
        g0 += da;
        g1 += dc;
        l[i] *= g0;
        r[i] *= g1;
    }
}

/* ---- picture ---------------------------------------------------------------------------- */
#define NBAR 12
#define NWAVE 8
static struct { f32 amp, kick, kv, e[5]; } P[NBAR];
static struct { f32 x, y, t; } W[NWAVE];
static struct { f32 x, y, vx, vy, lift, lv; int at; } M[2];
static uint32_t seen[NVOICE];
static int turn, next_wave, shown;               /* shown: whose picture is up, which may be the last one's yet */
static f32 grow, size, msize;                    /* how far in are what stands behind, the bars, and the mallets */

/* a bar: its two ends and its width */
static APART void layout(int algo, int i, f32 *e)
{
    f32 f = (f32)i, u = f / 11.0f;
    switch (algo) {
    default: {                                   /* VIBES: long to short, side by side, on a slant */
        f32 h = 74.0f - 40.0f * u;
        e[0] = 10.0f + 20.4f * f; e[2] = 2.0f + 21.6f * f; e[1] = 84.0f - h; e[3] = 84.0f + h; e[4] = 16.5f;
        break;
    }
    case MARIMBA: {                              /* round the player */
        f32 an = 0.5f + 0.082f + 0.336f * u, c = cos_turns(an), s = sin_turns(an), r0 = 104.0f + 8.0f * u, r1 = 208.0f - 38.0f * u;
        e[0] = 120.0f + r1 * c; e[1] = 222.0f + r1 * s; e[2] = 120.0f + r0 * c; e[3] = 222.0f + r0 * s; e[4] = 21.0f - 1.0f * u;
        break;
    }
    case GLOCK: {                                /* two rows, as on a keyboard */
        static const uint8_t X[12] = {0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12};
        int black = i == 1 || i == 3 || i == 6 || i == 8 || i == 10;
        f32 h = (black ? 42.0f : 54.0f) - 18.0f * u, y = black ? 52.0f : 152.0f;
        e[0] = e[2] = 13.0f + 17.8f * (f32)X[i]; e[1] = y - h; e[3] = y + h; e[4] = black ? 20.0f : 29.0f;
        break;
    }
    case XYLO: {                                 /* a ladder */
        f32 w = 1.0f - u, h = 40.0f + 92.0f * w * (0.55f + 0.45f * w);
        e[0] = 120.0f - h; e[2] = 120.0f + h; e[1] = e[3] = 14.0f + 212.0f * w * (0.62f + 0.38f * w); e[4] = 10.0f + 12.0f * w;
        break;
    }
    case TUBES:                                  /* hung from a rail */
        e[0] = e[2] = 12.0f + 19.6f * f; e[1] = 30.0f; e[3] = 262.0f - 118.0f * u; e[4] = 12.0f;
        break;
    case STEEL: {                                /* round the drum in fifths, the low ones biggest: seven outside, five in */
        int k = i * 7 % 12, in = k > 6;
        f32 an = (in ? ((f32)(k - 7) + 0.5f) / 5.0f : (f32)k / 7.0f) - 0.25f, r = in ? 41.0f : 91.0f, w = (in ? 17.0f : 30.0f) - 6.0f * u * (in ? 0.5f : 1.0f);
        f32 x = 120.0f + r * cos_turns(an), y = 120.0f + r * sin_turns(an);
        e[0] = x - w; e[2] = x + w; e[1] = e[3] = y; e[4] = 1.5f * w;
        break;
    }
    case THUMB: {                                /* the longest in the middle */
        f32 side = (f32)((i + 1) / 2) * (i & 1 ? -1.0f : 1.0f);
        e[0] = e[2] = 129.0f + 19.4f * side; e[1] = 62.0f; e[3] = 218.0f - 17.0f * absf(side); e[4] = 13.0f;
        break;
    }
    case GLASS: {                                /* their rims, three rows of four */
        static const uint8_t Y[3] = {146, 74, 22}, R[3] = {29, 22, 16};      /* (the near ones bigger) */
        int k = i >> 2;
        f32 x = 120.0f + ((f32)(i & 3) - 1.5f) * (f32)R[k] * 2.2f;
        e[0] = x - (f32)R[k]; e[2] = x + (f32)R[k]; e[1] = e[3] = (f32)Y[k]; e[4] = 9.0f;
        break;
    }
    }
}

/* which are bars (and turn into one another), which the drum's notes, which glasses (and cannot) */
static int kind(int algo)
{
    return algo == STEEL ? 1 : (algo == GLASS ? 2 : 0);
}

static f32 toward(f32 x, f32 to, f32 d)
{
    return x < to ? minf(x + d, to) : maxf(x - d, to);
}

static SMALL void bars_draw(const Vis *vis)
{
    f32 dt = vis->dt, ring = vis->k[0], hard = vis->k[1], motor = vis->k[2], roll = vis->k[3], want[NBAR] = {0}, a, glass, steel, hang;
    int algo = vis->algo & 7, same, i, j;
    f32 dim = 1.0f - 0.45f * motor * (0.5f + 0.5f * sin_turns(vis->t * lerpf(0.8f, 3.0f, motor)));

    if (vis->fresh) {
        for (i = 0; i < NBAR; i++) P[i].amp = P[i].kick = P[i].kv = 0.0f;
        for (i = 0; i < NWAVE; i++) W[i].t = 1.0f;
        for (i = 0; i < NVOICE; i++) seen[i] = vis->v[i].serial;
        for (i = 0; i < 2; i++) { M[i].x = 60.0f + 120.0f * (f32)i; M[i].y = 270.0f; M[i].at = i ? 8 : 3; M[i].lift = 1.0f; }
        shown = algo;
        grow = size = msize = 1.0f;
    }
    /* another variation: what is up goes first, and only then does the next one come, however fast they are
     * gone through. Bars turn into bars; to or from the drum and the glasses, they shrink away and grow */
    same = kind(algo) == kind(shown);
    grow = toward(grow, algo == shown ? 1.0f : 0.0f, dt * 7.0f);
    size = toward(size, same ? 1.0f : 0.0f, dt * (same ? 5.0f : 7.0f));
    msize = toward(msize, algo == GLASS || shown == GLASS ? 0.0f : 1.0f, dt * 7.0f);
    j = vis->fresh;
    if (algo != shown && grow <= 0.0f && (same || size <= 0.0f)) {
        shown = algo;
        j |= !same;
    }
    a = j ? 1.0f : 1.0f - exp2fx(-dt * 17.0f);
    glass = shown == GLASS ? grow : 0.0f;
    steel = shown == STEEL ? grow : 0.0f;
    hang = shown == TUBES ? grow : 0.0f;
    for (i = 0; i < NBAR; i++) {
        f32 e[5];
        layout(kind(algo) == kind(shown) ? algo : shown, i, e);
        for (j = 0; j < 5; j++)
            P[i].e[j] += (e[j] - P[i].e[j]) * a;
    }
    for (i = 0; i < NVOICE; i++) {
        const VVoice *v = &vis->v[i];
        int s = art_pc(v->pitch);
        if (v->on)
            want[s] = maxf(want[s], v->env * (algo == GLASS ? 0.9f : exp2fx(-v->age * lerpf(6.0f, 0.7f, ring))));
        if (v->serial != seen[i]) {              /* struck */
            seen[i] = v->serial;
            turn ^= 1;
            M[turn].at = s;
            M[turn].lift = 0.0f;
            M[turn].lv = 14.0f;
            P[s].kv += 60.0f;
            W[next_wave].x = (P[s].e[0] + P[s].e[2]) * 0.5f;
            W[next_wave].y = (P[s].e[1] + P[s].e[3]) * 0.5f;
            W[next_wave].t = 0.0f;
            next_wave = (next_wave + 1) % NWAVE;
        }
    }

    if (egg_t[EGG_WAVE] >= 0.0f)                 /* (hidden: a run up them, and they do a wave, there and back) */
        for (i = 0; i < NBAR; i++)
            for (j = 0; j < 2; j++) {
                f32 at = egg_t[EGG_WAVE] - 0.06f * (f32)(j ? 27 - i : i);
                if (at < 0.0f || at > 0.3f)
                    continue;
                want[i] = maxf(want[i], 1.0f - 3.0f * at);
                if (at < dt)
                    P[i].kv += 90.0f;
            }

    /* behind them all: the rings a blow sends out, one after another, and far off, the room */
    for (i = 0; i < NWAVE; i++)
        if (W[i].t < 1.0f) {
            f32 u = W[i].t, r = (40.0f + 170.0f * ring) * ease_out(u);
            for (j = 0; j < 2; j++)
                if (r > 13.0f * (f32)j)
                    g_ring(W[i].x, W[i].y, r - 13.0f * (f32)j, 1.2f, (0.5f - 0.2f * (f32)j) * (1.0f - u) * (1.0f - u));
            W[i].t = u + dt / (0.5f + 1.1f * ring);
        }

    /* what each stands in */
    a = shown == VIBES ? grow : 0.0f;                      /* tubes under the bars, off the bottom of the screen, and the fans in them */
    if (a > 0.01f) {
        f32 c = cos_turns(vis->t * lerpf(0.4f, 1.5f, motor) * (motor > 0.02f ? 1.0f : 0.0f));
        for (i = 0; i < NBAR; i++) {
            f32 x = 6.0f + 21.2f * (f32)i, top = 178.0f - 26.0f * (f32)i / 11.0f, q[8] = {x - 7.0f, top, x + 7.0f, top, x + 7.0f, 250.0f, x - 7.0f, 250.0f};
            g_fillv(q, 4, top, (0.24f + 0.4f * P[i].amp) * a, 240.0f, 0.0f);
            g_line(x - 7.0f, top, x - 7.0f, 245.0f, 1.1f, 0.36f * a);
            g_line(x + 7.0f, top, x + 7.0f, 245.0f, 1.1f, 0.36f * a);
            g_ellipse(x, top, 7.0f, 0.8f + 4.5f * absf(c), 0.0f, (0.4f + 0.6f * P[i].amp) * a);
        }
        g_line(-6.0f, 186.0f, 246.0f, 158.0f, 2.6f, 0.75f * a);
        g_line(-6.0f, 191.0f, 246.0f, 163.0f, 1.1f, 0.35f * a);
    }
    a = shown == MARIMBA ? grow : 0.0f;                    /* two rails, and the tubes that hang inside the bow */
    if (a > 0.01f) {
        g_arc(120.0f, 222.0f, 126.0f, 0.5f, 1.0f, 2.2f, 0.5f * a);
        g_arc(120.0f, 222.0f, 164.0f, 0.5f, 1.0f, 2.2f, 0.5f * a);
        for (i = 0; i < NBAR; i++) {
            f32 an = 0.582f + 0.336f * (f32)i / 11.0f, c = cos_turns(an), n = sin_turns(an), r0 = 60.0f + 24.0f * (f32)i / 11.0f;
            g_line(120.0f + 101.0f * c, 222.0f + 101.0f * n, 120.0f + r0 * c, 222.0f + r0 * n, 9.5f, (0.18f + 0.4f * P[i].amp) * a);
        }
        g_arc(120.0f, 222.0f, 30.0f, 0.5f, 1.0f, 1.2f, 0.4f * a);
        g_arc(120.0f, 222.0f, 22.0f, 0.5f, 1.0f, 1.2f, 0.25f * a);
    }
    a = shown == GLOCK ? grow : 0.0f;                      /* its case: rails, the screws in them, and the lid's edge */
    if (a > 0.01f)
        for (j = 0; j < 4; j++) {
            f32 y = (j < 2 ? 34.0f : 126.0f) + ((j & 1) ? (j < 2 ? 36.0f : 52.0f) : 0.0f);
            g_line(-6.0f, y, 246.0f, y, 5.0f, 0.18f * a);
            for (i = 0; i < 13; i++)
                g_disc(4.0f + 19.4f * (f32)i, y, 1.4f, 0.6f * a);
        }
    a = hang;                                    /* the rail, its hooks and the damper bar */
    if (a > 0.01f) {
        g_line(-6.0f, 14.0f, 246.0f, 14.0f, 7.0f, 0.95f * a);
        g_line(-6.0f, 21.0f, 246.0f, 21.0f, 1.1f, 0.4f * a);
        for (i = 0; i < NBAR; i++) {
            g_line(P[i].e[0] - 3.0f, 14.0f, P[i].e[0], 30.0f, 1.0f, 0.6f * a);
            g_line(P[i].e[0] + 3.0f, 14.0f, P[i].e[0], 30.0f, 1.0f, 0.6f * a);
        }
    }
    a = shown == XYLO ? grow : 0.0f;                       /* its two rails, running away */
    if (a > 0.01f)
        for (j = -1; j <= 1; j += 2) {
            g_beam(120.0f + 78.0f * (f32)j, 246.0f, 120.0f + 21.0f * (f32)j, -6.0f, 9.0f, 4.0f, 0.4f * a, 0.25f * a, 0.0f);
            g_line(120.0f + 128.0f * (f32)j, 246.0f, 120.0f + 34.0f * (f32)j, -6.0f, 1.2f, 0.3f * a);
        }
    if (steel > 0.01f) {                         /* the drum, wider than the screen: its rim, its bowl in rings, the hooks */
        for (i = 0; i < 6; i++)
            g_ring(120.0f, 120.0f, 126.0f - 14.0f * (f32)i - (f32)(i * i) + 1.5f * sat(vis->level * 3.0f) * (f32)(i & 1), i ? 1.0f : 5.0f, (i ? 0.30f - 0.03f * (f32)i : 0.9f) * steel);
        g_glow(120.0f, 120.0f, 84.0f, 0.12f * steel + 0.25f * steel * sat(vis->level * 2.0f));
    }
    a = shown == THUMB ? grow : 0.0f;                      /* its board, off the screen all round, the hole, and the bar that holds the tines */
    if (a > 0.01f) {
        for (i = 0; i < 9; i++) {                /* the grain of the wood */
            f32 y = 30.0f * (f32)i + 5.0f, w = 13.0f * art_hash((uint32_t)i + 5u);
            art_bow(-10.0f, y, 60.0f + 14.0f * (f32)i, y + 12.0f + w, 250.0f, y + 4.0f, 1.0f, 0.22f * a);
        }
        for (i = 0; i < 3; i++)
            g_ring(120.0f, 22.0f, 15.0f + (5.0f + 3.0f * sat(vis->level * 3.0f)) * (f32)i, i ? 1.0f : 2.4f, (i ? 0.35f : 0.9f) * a);
        g_mode(G_PAINT);
        g_disc(120.0f, 22.0f, 13.0f, 0.0f);
        g_mode(G_MAX);
        g_line(-6.0f, 72.0f, 246.0f, 72.0f, 8.0f, 0.8f * a);
        g_line(-6.0f, 80.0f, 246.0f, 80.0f, 1.2f, 0.4f * a);
    }
    if (glass > 0.01f)                           /* the table, and what shines on it */
        for (i = 0; i < 3; i++) {
            static const uint8_t Y[3] = {60, 126, 226};
            g_line(-6.0f, (f32)Y[i], 246.0f, (f32)Y[i], 1.2f, (0.2f + 0.12f * (f32)i) * glass);
        }

    for (i = 0; i < NBAR; i++) {                 /* the bars */
        f32 e[5], z = ease_out(sat(size * 1.5f - 0.5f * (f32)i / 11.0f)), dx, dy, len, ox, oy, hw, nx, ny, b[8], lit;
        for (j = 0; j < 4; j++) {                /* (as big as it has grown) */
            f32 mid = (P[i].e[j & 1] + P[i].e[(j & 1) + 2]) * 0.5f;
            e[j] = mid + (P[i].e[j] - mid) * z;
        }
        e[4] = P[i].e[4] * z;
        dx = e[2] - e[0]; dy = e[3] - e[1]; len = sqrtfx(dx * dx + dy * dy) + 0.01f; hw = e[4] * 0.5f; nx = -dy / len; ny = dx / len;
        P[i].amp += (want[i] - P[i].amp) * minf(1.0f, dt * (want[i] > P[i].amp ? 60.0f : 10.0f));
        spring_z(&P[i].kick, &P[i].kv, 0.0f, 24.0f, 0.18f, dt);
        lit = P[i].amp * dim;
        if (z < 0.03f)
            continue;
        ox = hang > 0.5f ? 0.0f : nx * P[i].kick * 1.2f;
        oy = hang > 0.5f ? 0.0f : ny * P[i].kick * 1.2f;
        b[0] = e[0] - nx * hw + ox; b[1] = e[1] - ny * hw + oy;
        b[2] = e[2] - nx * hw + ox; b[3] = e[3] - ny * hw + oy;
        b[4] = e[2] + nx * hw + ox; b[5] = e[3] + ny * hw + oy;
        b[6] = e[0] + nx * hw + ox; b[7] = e[1] + ny * hw + oy;
        if (hang > 0.5f) {                       /* a tube swings from its top */
            b[2] += P[i].kick * 3.0f;
            b[4] += P[i].kick * 3.0f;
        }
        if (shown == STEEL) {                    /* a note beaten into the skin: a bump, and the light on it slides as it shakes */
            f32 x = (e[0] + e[2]) * 0.5f, y = e[1], w = len * 0.5f, k = P[i].kick * 0.35f;
            g_mode(G_PAINT);
            g_ellipse(x, y, w, w * 0.86f, 0.0f, 0.10f + 0.9f * lit);
            g_mode(G_MAX);
            art_oval(x, y, w + k, w * 0.86f - k, 2.2f, 0.65f + 0.35f * lit);
            g_arc(x, y, w * 0.6f + k, 0.56f, 0.76f, 1.8f, 0.5f * (1.0f - lit));
        }
        if (kind(shown) == 0) {
            g_mode(G_PAINT);
            g_fill(b, 4, 0.0f);
            g_mode(G_MAX);
            {
                f32 ya = minf(minf(b[1], b[3]), minf(b[5], b[7])), yb = maxf(maxf(b[1], b[3]), maxf(b[5], b[7]));
                g_fillv(b, 4, ya, 0.34f + 0.66f * lit, yb, 0.10f + 0.62f * lit);
            }
            g_poly(b, 4, 1, 1.6f, 0.62f + 0.38f * lit);
            g_line(lerpf(b[0], b[6], 0.2f), lerpf(b[1], b[7], 0.2f), lerpf(b[2], b[4], 0.2f), lerpf(b[3], b[5], 0.2f), 1.0f, 0.5f);
            if (e[4] > 10.0f) {                  /* the cord's two holes */
                g_mode(G_PAINT);
                g_disc(e[0] + dx * 0.2f + ox, e[1] + dy * 0.2f + oy, 1.6f, lit > 0.4f ? 0.0f : 0.7f);
                g_disc(e[0] + dx * 0.8f + ox, e[1] + dy * 0.8f + oy, 1.6f, lit > 0.4f ? 0.0f : 0.7f);
                g_mode(G_MAX);
            }
        }
        if (shown == GLASS) {                    /* a glass, as full as its note is low, and what the finger does to the water */
            f32 x = (e[0] + e[2]) * 0.5f, y = e[1], w = len * 0.5f, k = w * (1.0f / 21.0f), fill = (24.0f - 18.0f * (f32)(i & 3) / 3.0f) * k, wob = P[i].amp * sin_turns(vis->t * 3.0f + (f32)i) * 3.0f, q[8];
            g_mode(G_PAINT);                     /* (what is behind it is behind it) */
            g_ellipse(x, y, w, 5.5f * k, 0.0f, 0.0f);
            q[0] = x - w; q[1] = y; q[2] = x + w; q[3] = y; q[4] = x + w * 0.55f; q[5] = y + 28.0f * k; q[6] = x - w * 0.55f; q[7] = q[5];
            g_fill(q, 4, 0.0f);
            g_mode(G_MAX);
            q[0] = x - w * 0.72f; q[1] = q[3] = y + 32.0f * k - fill; q[2] = x + w * 0.72f;
            g_fillv(q, 4, q[1], 0.30f + 0.5f * lit, q[5], 0.12f + 0.3f * lit);       /* the water */
            g_line(x - w * 0.72f, y + 8.0f * k, x - w * 0.46f, y + 24.0f * k, 1.2f, 0.5f);
            g_ellipse(x, y, w, 5.5f * k, 1.6f + 1.4f * lit, 0.6f + 0.4f * lit);
            g_line(x - w, y, x - w * 0.55f, y + 28.0f * k, 1.5f, 0.6f);
            g_line(x + w, y, x + w * 0.55f, y + 28.0f * k, 1.5f, 0.6f);
            g_arc(x, y + 24.0f * k, w * 0.62f, 0.04f, 0.46f, 1.5f, 0.6f);
            g_line(x, y + 37.0f * k, x, y + 48.0f * k, 1.8f, 0.6f);
            g_ellipse(x, y + 49.0f * k, 11.0f * k, 2.6f * k, 1.5f, 0.7f);
            g_line(x - w * 0.72f, y + 32.0f * k - fill + wob, x + w * 0.72f, y + 32.0f * k - fill - wob, 1.6f, 0.45f + 0.5f * lit);
            if (lit > 0.02f) {
                f32 an = vis->t * (0.8f + roll);
                g_glow(x, y + 16.0f * k, 34.0f * k, 0.55f * lit);
                g_disc(x + cos_turns(an) * w, y + sin_turns(an) * 5.5f * k, 4.0f * k, 1.0f);
            }
        }
    }

    if (msize > 0.05f)                           /* the mallets: a face on each, and they take turns */
        for (i = 0; i < 2; i++) {
            const f32 *e = P[M[i].at].e;
            f32 r = lerpf(15.0f, 7.5f, hard) * msize, s = i ? 1.0f : -1.0f, tx, ty, hx, hy, busy = P[M[i].at].amp;
            f32 at = hang > 0.5f ? 0.12f : 0.5f, up;
            spring_z(&M[i].lift, &M[i].lv, 1.0f, 15.0f, 0.5f, dt);
            up = M[i].lift;
            if (roll > 0.03f && busy > 0.1f && vis->v[0].serial)
                up = absf(sin_turns(vis->t * lerpf(2.5f, 9.0f, roll) + 0.25f * (f32)i));
            tx = e[0] + (e[2] - e[0]) * at + s * (r * 0.6f + 7.0f * up);
            ty = e[1] + (e[3] - e[1]) * at - 4.0f - 20.0f * up;
            spring(&M[i].x, &M[i].vx, tx, 30.0f, dt);
            spring(&M[i].y, &M[i].vy, ty, 30.0f, dt);
            hx = s * 0.55f; hy = 0.835f;
            g_mode(G_PAINT);
            g_disc(M[i].x, M[i].y, r + 3.0f, 0.0f);
            g_mode(G_MAX);
            g_line(M[i].x + hx * r * 0.8f, M[i].y + hy * r * 0.8f, M[i].x + hx * 74.0f * msize, M[i].y + hy * 74.0f * msize, 2.8f, 0.85f);
            g_disc(M[i].x, M[i].y, r, 1.0f);
            if (hard < 0.6f) {                   /* yarn, wound round */
                f32 y = (0.6f - hard) * 1.6f;
                g_mode(G_PAINT);
                for (j = 0; j < 3; j++)
                    g_arc(M[i].x + r * (0.7f - 0.25f * (f32)j), M[i].y + r * (1.0f - 0.1f * (f32)j), r * (0.55f + 0.3f * (f32)j), 0.52f, 0.86f, 1.3f, 1.0f - 0.55f * sat(y));
                g_mode(G_MAX);
            }
            art_eyes(M[i].x, M[i].y - r * 0.3f, r * 0.36f, r * 0.16f + 0.5f, up < 0.35f || fractf(vis->t * 0.21f + 0.4f * (f32)i) < 0.03f ? 1.0f : 0.0f, 0.0f, -1.0f);
        }
}

const InstDef inst_bars = {
    "BARS",
    {255, 132, 92},
    {"RING", "MALLET", "MOTOR", "ROLL"},
    {"VIBES", "MARIMBA", "GLOCK", "XYLO", "TUBES", "STEEL", "THUMB", "GLASS"},
    {{50, 45, 0, 0}, 0, {0, 50, 100, 52}, {0, 55, 0, 0}, {12, 3, 26, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.3f,
    bars_block, bars_note, bars_render, bars_post, bars_draw,
};
