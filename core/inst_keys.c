/* KEYS: keyboards, and nothing that is plucked (TWANG has those). The pianos are recorded strikes fed to a
 * pair of modelled strings; the electric piano, the church organ and the reeds are the recordings themselves.
 * WHEELS is an electric organ, its drawbars added up as it plays, and TAPES a keyboard with a strip of tape
 * under every key: strings on it, and flutes. SLIDE (past REEDS, on the encoder) is a plucked lead made here:
 * a key pressed while another is down slides up or down to its note, as a finger does along a string. The
 * screen is an octave of keys, and behind it what they play: twelve strings, tines, drawbars, tapes, pipes
 * or reeds, and the hammer that hops between them.
 *
 *   K1 DAMP    how soon a note dies, and how dull    felt creeps along every string
 *   K2 TOUCH   a soft hammer .. a hard one           a big round hammer .. a small sharp one
 *   K3 TREM    it moves from side to side            the whole case sways
 *   K4 AGE     its strings drift apart               they go crooked and see double
 */
#include "internal.h"
#include "dsp.h"
#include "smp.h"
#include "str.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { K_STRING, K_RING, K_LEAD, K_HELD, K_WHEEL, K_TAPE };
enum { GRAND, UPRIGHT, FELT, TINES, WHEELS, TAPES, PIPES, REEDS, SLIDE };
#define KALGO(a) ((a) > SLIDE ? 0 : (a))

typedef struct KAlgo {
    uint8_t bank, kind;
    f32 ring, bright;            /* decay and loop filter, against the recording's */
    f32 second, apart, beside;   /* the second string or reader: semitones away, cents off, how loud */
    f32 level;
} KAlgo;

static const KAlgo KA[NALGO] = {
    /* GRAND   */ {SMP_GRAND, K_STRING, 0.8f, 1.0f, 0.0f, 0.8f, 0.6f, 2.6f},
    /* UPRIGHT */ {SMP_UPRIGHT, K_STRING, 0.55f, 0.97f, 0.0f, 4.0f, 0.8f, 2.4f},
    /* FELT    */ {SMP_FELT, K_STRING, 0.45f, 0.8f, 0.0f, 2.0f, 0.6f, 3.2f},
    /* TINES   */ {SMP_TINES, K_RING, 1.0f, 1.0f, 0.0f, 3.0f, 0.5f, 2.4f},
    /* WHEELS  */ {SMP_PIPES, K_WHEEL, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    /* TAPES   */ {SMP_CELLO, K_TAPE, 1.0f, 1.0f, 0.0f, 4.0f, 0.0f, 1.7f},
    /* PIPES   */ {SMP_PIPES, K_HELD, 1.0f, 1.0f, 12.0f, 2.0f, 0.4f, 1.9f},
    /* REEDS   */ {SMP_REEDS, K_HELD, 1.0f, 1.0f, 0.0f, 9.0f, 0.8f, 1.7f},
    /* SLIDE   */ {SMP_GRAND, K_LEAD, 1.0f, 1.0f, 0.0f, 6.0f, 0.0f, 1.0f},
};

static struct {
    int algo;
    f32 ts, gs, damp, touch, trem, age, ph;
} K;
static Voice *lead;                              /* SLIDE: the note played last */

static void keys_block(const Blk *b)
{
    const KAlgo *a = &KA[KALGO(b->algo)];
    f32 d = b->k[0];
    K.algo = KALGO(b->algo);
    K.damp = d;
    K.ts = exp2fx((0.25f - d) * 5.0f) * a->ring;
    K.gs = lerpf(1.08f, 0.4f, d * sqrtfx(d)) * a->bright;
    K.touch = b->k[1];
    K.trem = b->k[2];
    K.age = b->k[3];
    K.ph = fractf(K.ph + b->step * lerpf(2.5f, 6.5f, K.trem));
}

static void keys_note(Voice *v, const Blk *b)
{
    const KAlgo *a = &KA[K.algo];
    f32 pitch = v->target + b->bend;
    const SmpZone *z;
    Str s;
    v->q[1] = (uint32_t)smp_pick(a->bank, pitch);
    z = smp_zone(a->bank, v->q[1], pitch);
    smp_start(&v->r[0]);
    smp_start(&v->r[1]);
    v->s[4] = v->s[5] = v->s[12] = 0.0f;
    v->ph[0] = v->ph[1] = 0.0f;
    v->s[6] = 1.0f;
    if (a->kind == K_TAPE)
        v->q[2] = (uint32_t)smp_pick(SMP_FLUTE, pitch);
    if (a->kind == K_LEAD) {
        int over = lead && lead != v && lead->stage && lead->gate && lead->part == v->part && lead->lay == v->lay;
        v->s[10] = 0.0f;
        if (over && lead->age > 0.045f) {        /* one key after another, not a chord: it takes over, from there */
            v->s[10] = lead->target - v->target;
            lead->s[11] = 1.0f;
        }
        v->s[11] = v->s[0] = v->s[1] = v->s[2] = v->s[3] = 0.0f;
        v->s[7] = v->s[8] = 1.0f;
        v->ph[0] = 0.0f; v->ph[1] = 0.37f; v->ph[2] = 0.71f;
        lead = v;
    }
    if (a->kind != K_STRING)
        return;
    smp_fit(z, pitch, &v->s[8], &v->s[9]);
    str_set(&s, mtof(pitch), 0.5f, 1.0f, b->sr);
    v->q[3] = smp_inc(z, pitch, b->isr);
    v->q[2] = (uint32_t)s.len + 4u;              /* for one trip round, what the strings held is let go */
    v->s[13] = (f32)v->q[2];
}

/* WHEELS: nine drawbars' worth of sines off one phase, half the note's (so every bar is a whole number of
 * them), a knock on the third harmonic as the key goes down, and the horn going round. TOUCH pulls the upper
 * bars out, DAMP pushes them in. */
static void wheel_render(Voice *v, const Blk *b, f32 *out, int n)
{
    static const uint8_t MULT[7] = {1, 2, 3, 4, 6, 8, 12};
    static const f32 PULL[7] = {0.75f, 1.0f, 0.62f, 0.5f, 0.34f, 0.26f, 0.12f};
    f32 lev[7], pitch = v->pitch + b->bend + (v->r1 - 0.5f) * 0.35f * K.age * K.age + 0.22f * K.trem * tsin(K.ph + 0.25f);
    f32 inc = mtof(pitch) * 0.5f * b->isr, ph = v->ph[0], knock = v->s[6], kk = 1.0f - onepole_k(0.11f, b->sr), key = v->s[5];
    f32 up = K.touch < 0.5f ? K.touch * 2.0f : 1.0f + (K.touch - 0.5f) * 2.4f, drive = 0.55f + 2.6f * K.age, norm = 0.30f / (0.6f + 0.4f * drive);
    int i, k;
    for (k = 0; k < 7; k++) {
        lev[k] = PULL[k] * (k < 2 ? 1.0f : up * (1.0f - 0.85f * K.damp * (f32)k * (1.0f / 6.0f)));
        if (inc * (f32)MULT[k] > 0.42f)
            lev[k] = 0.0f;
    }
    for (i = 0; i < n; i++) {
        f32 x = 0.0f;
        for (k = 0; k < 7; k++)
            x += lev[k] * tsin(fractf(ph * (f32)MULT[k]));
        x += knock * 0.8f * up * tsin(fractf(ph * 6.0f));
        knock *= kk;
        ph += inc;
        if (ph >= 1.0f) ph -= 1.0f;
        key += (1.0f - key) * 0.012f;            /* (the contacts close one after another: a click, not a crack) */
        out[i] = softclip(x * drive) * norm * key * (2.6f + 1.2f * (1.0f - drive * 0.3f));
    }
    v->ph[0] = ph;
    v->s[6] = knock;
    v->s[5] = key;
}

/* TAPES: TOUCH goes from the flutes' tape to the strings'. It comes up to speed as the key goes down, and
 * the motor is never quite steady (AGE: less and less). */
static void tape_render(Voice *v, const Blk *b, f32 *out, int n)
{
    f32 wow = (0.05f + 0.35f * K.age) * tsin(b->time * 0.9f + v->r1) + (0.02f + 0.13f * K.age) * tsin(b->time * 6.3f + v->r2);
    f32 pitch = v->pitch + b->bend + wow - 1.4f * exp2fx(-v->age * 40.0f), mix = smooth01(K.touch), lp = v->s[12], lp2 = v->s[4], fl[CTRL];
    f32 kl = onepole_k(1.0f / (H1_TAU * lerpf(6500.0f, 700.0f, sqrtfx(K.damp))), b->sr), drive = 1.2f + 1.8f * K.age;
    const SmpZone *z = smp_zone(SMP_CELLO, v->q[1], pitch), *y = smp_zone(SMP_FLUTE, v->q[2], pitch);
    int i;
    smp_read(z, &v->r[0], smp_inc(z, pitch, b->isr), z->gain * sqrtfx(0.12f + 0.88f * mix), out, n, 0);
    smp_read(y, &v->r[1], smp_inc(y, pitch + 0.05f, b->isr), y->gain * sqrtfx(1.0f - 0.88f * mix), fl, n, 0);
    for (i = 0; i < n; i++) {
        lp += kl * (out[i] + fl[i] - lp);
        lp2 += kl * (lp - lp2);
        out[i] = softclip((0.35f * lp + 0.65f * lp2) * drive) * KA[TAPES].level / (0.5f + 0.5f * drive);
    }
    v->s[12] = lp;
    v->s[4] = lp2;
}

/* SLIDE: two saws and a narrow pulse under a filter that shuts as a string's does, a pick at the front, and
 * the finger's way along the string. TOUCH is the pick, DAMP the palm, AGE how far apart the saws are. */
static void lead_render(Voice *v, const Blk *b, f32 *out, int n)
{
    f32 go = sat(v->age * (1.0f / (0.07f + 0.0045f * minf(absf(v->s[10]), 12.0f)))), left = 1.0f - smooth01(go);
    f32 pitch = v->pitch + b->bend + v->s[10] * left + 0.10f * sat(v->age * 2.0f - 0.6f) * tsin(b->time * 5.2f + v->r1);
    f32 vel = (f32)v->vel * (1.0f / 127.0f), top = K.touch * (0.4f + 0.6f * vel), cents = 0.06f + 0.24f * K.age * K.age;
    f32 f0 = mtof(pitch) * b->isr, i0 = f0 * exp2fx(cents * (1.0f / 12.0f)), i1 = f0 * exp2fx(-cents * (1.0f / 12.0f));
    f32 tau = 1.1f * K.ts * exp2fx((60.0f - pitch) * (1.0f / 30.0f)), kd = 1.0f - onepole_k(maxf(tau, 0.03f), b->sr);
    f32 ks = v->s[11] > 0.5f ? 1.0f - onepole_k(0.012f, b->sr) : 1.0f, kp = 1.0f - onepole_k(0.004f, b->sr);
    f32 env = v->s[8], hush = v->s[7], pick = v->age < 0.02f ? exp2fx(-v->age * 360.0f) * (0.25f + 0.9f * top) : 0.0f, rub = 0.10f * absf(v->s[10] * left) * (1.0f / 12.0f) * (go < 1.0f ? 1.0f : 0.0f);
    Svf f;
    int i;
    svf_set(&f, mtof(pitch) * (1.3f + (1.5f + 9.0f * top) * env * env) + 260.0f + 5200.0f * top * exp2fx(-v->age * 26.0f), 1.5f, b->isr);
    for (i = 0; i < n; i++) {
        f32 x, lp, bp;
        x = 0.42f * saw_bl(v->ph[0], i0) + 0.42f * saw_bl(v->ph[1], i1) + 0.34f * pulse_bl(v->ph[2], f0, 0.22f);
        x += (pick + rub) * noise_s(&v->u[2]);
        pick *= kp;
        v->ph[0] += i0; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
        v->ph[1] += i1; if (v->ph[1] >= 1.0f) v->ph[1] -= 1.0f;
        v->ph[2] += f0; if (v->ph[2] >= 1.0f) v->ph[2] -= 1.0f;
        SVF_TICK(f, v->s, x, lp, bp);
        env *= kd;
        hush *= ks;
        out[i] = softclip((lp + 0.35f * bp) * 1.5f * (0.12f + 0.88f * env)) * env * hush;
    }
    v->s[8] = maxf(env, 1.0e-20f);
    v->s[7] = maxf(hush, 1.0e-20f);
}

#define K_FADE 48                                /* samples that letting go takes */

static void keys_render(Voice *v, const Blk *b, f32 *out, int n)
{
    const KAlgo *a = &KA[K.algo];
    f32 pitch = v->pitch + b->bend + (v->r1 - 0.5f) * 0.5f * K.age * K.age, lp = v->s[12];
    f32 cents = a->apart + 34.0f * K.age * K.age, drive = 1.0f + 1.6f * K.age;
    f32 touch = clampf(K.touch + 0.5f * ((f32)v->vel * (1.0f / 127.0f) - 1.0f), 0.0f, 1.0f);
    f32 top = touch < 0.5f ? lerpf(0.15f, 1.0f, touch * 2.0f) : 1.0f + (touch - 0.5f) * 2.6f;
    f32 lev = a->level / (1.0f + 0.5f * K.age);
    const SmpZone *z = smp_zone(a->bank, v->q[1], pitch);
    int i;

    if (n > CTRL) n = CTRL;
    if (a->kind == K_WHEEL) {
        wheel_render(v, b, out, n);
        return;
    }
    if (a->kind == K_LEAD) {
        lead_render(v, b, out, n);
        return;
    }
    if (a->kind == K_TAPE) {
        tape_render(v, b, out, n);
        return;
    }
    if (a->kind == K_STRING) {
        f32 *line = ks_line[v->idx][0], *line2 = ks_line[v->idx][1], e[CTRL];
        uint32_t w = v->u[0] & STR_MASK, w2 = v->u[1] & STR_MASK, kill = v->q[2];
        Str s1, s2;
        str_set(&s1, mtof(pitch), clampf(v->s[8] * K.gs, 0.05f, 0.985f), maxf(v->s[9], 0.05f) * K.ts, b->sr);
        str_set(&s2, mtof(pitch + a->second + cents * 0.01f), clampf(v->s[8] * K.gs, 0.05f, 0.985f), maxf(v->s[9], 0.05f) * K.ts * 1.3f, b->sr);
        if (!smp_done(z, &v->r[0]))
            smp_read(z, &v->r[0], v->q[3], z->gain, e, n, 0);
        else
            for (i = 0; i < n; i++)
                e[i] = 0.0f;
        for (i = 0; i < n; i++) {
            f32 x, fb = str_back(line, w, &s1, &v->s[0]), fb2 = str_back(line2, w2, &s2, &v->s[2]);
            lp += 0.16f * (e[i] - lp);           /* TOUCH: how much top the strike has */
            x = lp + top * (e[i] - lp);
            if (kill) {
                f32 g = maxf(0.0f, 1.0f - (v->s[13] - (f32)kill) * (1.0f / (f32)K_FADE));
                fb *= g;
                fb2 *= g;
                kill--;
            }
            line[w] = x + fb;
            line2[w2] = x + fb2;
            out[i] = softclip((line[w] + a->beside * line2[w2]) * drive) * lev;
            w = (w + 1u) & STR_MASK;
            w2 = (w2 + 1u) & STR_MASK;
        }
        v->u[0] = w;
        v->u[1] = w2;
        v->q[2] = kill;
    } else {
        f32 k = onepole_k(1.0f / (H1_TAU * 1100.0f), b->sr), g = z->gain, kd = 1.0f, env = 1.0f, dull = v->s[4], kl;
        if (a->kind == K_RING) {                 /* its dying away, which was taken out of what is stored */
            f32 tau = maxf(z->t60 * K.ts * exp2fx((z->key - 1.0f - pitch) * (1.0f / 24.0f)), 0.02f);
            kd = 1.0f - onepole_k(tau, b->sr);
            env = v->s[5] > 0.0f ? v->s[5] : 1.0f;
            kl = 700.0f + mtof(pitch) + 14000.0f * exp2fx(-v->age * 1.5f / tau);     /* the top goes first */
        } else
            kl = lerpf(15000.0f, 500.0f, sqrtfx(K.damp));
        kl = onepole_k(1.0f / (H1_TAU * kl), b->sr);
        smp_read(z, &v->r[0], smp_inc(z, pitch, b->isr), g, out, n, 0);
        smp_read(z, &v->r[1], smp_inc(z, pitch + a->second + cents * 0.01f, b->isr), g * a->beside, out, n, 1);
        for (i = 0; i < n; i++) {
            f32 x = out[i] * env;
            env *= kd;
            lp += k * (x - lp);
            x = lp + top * (x - lp);
            dull += kl * (x - dull);
            out[i] = softclip(dull * drive) * lev;
        }
        v->s[4] = dull;
        v->s[5] = maxf(env, 1.0e-20f);
    }
    v->s[12] = lp;
}

static void keys_post(const Blk *b, f32 *l, f32 *r, int n)
{
    f32 s = tsin(K.ph) * K.trem, gl = 1.0f - 0.45f * (K.trem + s), gr = 1.0f - 0.45f * (K.trem - s);
    static f32 l0 = 1.0f, r0 = 1.0f;
    f32 dl = (gl - l0) / (f32)n, dr = (gr - r0) / (f32)n;
    int i;
    (void)b;
    for (i = 0; i < n; i++) {
        l0 += dl;
        r0 += dr;
        l[i] *= l0;
        r[i] *= r0;
    }
}

/* ---- picture ---------------------------------------------------------------------------- */
#define NKEY 12
#define NCURVE 9
/* The one heavy curve of each: it comes in at one side of the screen and leaves at the other */
static const int16_t CURVE[NALGO][NCURVE][2] = {
    /* GRAND: its rim, from where you sit */  {{-24, 150}, {8, 74}, {26, 14}, {64, -4}, {104, 14}, {128, 58}, {172, 92}, {222, 106}, {264, 146}},
    /* UPRIGHT: its long bridge */            {{-24, 116}, {10, 114}, {44, 108}, {78, 96}, {112, 78}, {146, 58}, {180, 44}, {214, 36}, {264, 32}},
    /* FELT: the hem of the felt */           {{-24, 82}, {12, 94}, {44, 80}, {80, 94}, {116, 80}, {152, 94}, {188, 80}, {222, 94}, {264, 82}},
    /* TINES: the rail over the pickups */    {{-24, 2}, {12, 10}, {46, 18}, {82, 26}, {118, 34}, {154, 42}, {190, 50}, {226, 58}, {264, 66}},
    /* WHEELS: the lip of the horn's box */   {{-24, 106}, {8, 122}, {44, 133}, {82, 139}, {120, 141}, {158, 139}, {196, 133}, {232, 122}, {264, 106}},
    /* TAPES: the bar of heads */             {{-24, 88}, {12, 88}, {48, 88}, {84, 88}, {120, 88}, {156, 88}, {192, 88}, {228, 88}, {264, 88}},
    /* PIPES: the belt round them */          {{-24, 134}, {14, 126}, {50, 112}, {86, 98}, {120, 88}, {154, 98}, {190, 112}, {226, 126}, {264, 134}},
    /* REEDS: the last fold of the bellows */ {{-24, 88}, {8, 58}, {42, 36}, {80, 22}, {120, 17}, {160, 22}, {198, 36}, {232, 58}, {264, 88}},
    /* SLIDE: the skyline, after dark */      {{-24, 58}, {16, 60}, {40, 46}, {66, 60}, {120, 63}, {150, 58}, {186, 42}, {216, 56}, {264, 52}},
};
/* The octave in front: how wide a key is at its back and at its front, where each of those is, how far
 * the row bows, and its tilt */
enum { B_WB, B_WF, B_YB, B_YF, B_BOW, B_TILT, NBOARD };
static const f32 BOARD[NALGO][NBOARD] = {
    {29.0f, 40.0f, 158.0f, 266.0f, 0.0f, 0.0f},    {33.0f, 38.0f, 172.0f, 262.0f, 0.0f, 0.0f},
    {34.0f, 37.0f, 160.0f, 256.0f, 9.0f, 0.0f},    {32.0f, 42.0f, 164.0f, 268.0f, 0.0f, 0.022f},
    {32.0f, 34.0f, 176.0f, 262.0f, 0.0f, 0.0f},    {31.0f, 36.0f, 166.0f, 266.0f, -5.0f, 0.0f},
    {31.0f, 45.0f, 168.0f, 262.0f, -14.0f, 0.0f},  {40.0f, 25.0f, 146.0f, 262.0f, 34.0f, -0.018f},
    {33.0f, 46.0f, 170.0f, 268.0f, 4.0f, 0.0f},
};
static const uint8_t SPOT[NKEY] = {1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13};      /* where a note is along the octave, in half keys */
static const uint8_t GRANDY[NKEY] = {30, 16, 10, 14, 24, 42, 66, 84, 96, 104, 110, 118};

static struct { f32 amp, ph, run, e[5]; uint32_t serial; } P[NKEY];
static f32 horn, kb[NBOARD];
static struct { f32 x, y, vx, vy, off, offv, side, hit; int at; uint32_t seen; } H;

/* A place on the octave: x keys along it (0..7), v from its back (0) to its front (1) */
static APART void board(f32 x, f32 v, f32 *p)
{
    f32 u = (x - 3.5f) * (1.0f / 3.5f), px = (x - 3.5f) * lerpf(kb[B_WB], kb[B_WF], v), py = lerpf(kb[B_YB], kb[B_YF], v) + kb[B_BOW] * u * u - 170.0f;
    f32 c = cos_turns(kb[B_TILT]), s = sin_turns(kb[B_TILT]);
    p[0] = 120.0f + px * c - py * s;
    p[1] = 170.0f + px * s + py * c;
}

/* one part: from where it is held (0, 1) to its other end (2, 3), and how wide it is (4). u: where it is struck */
static APART f32 layout(int algo, int i, f32 *e)
{
    f32 f = (f32)i, m = absf(f - 5.5f) * (1.0f / 5.5f);
    board(0.5f * (f32)SPOT[i], 0.0f, e);
    e[1] -= 5.0f;
    e[4] = 3.4f - 0.13f * f;
    switch (algo) {
    default:
        e[2] = 36.0f + 14.6f * f; e[3] = (f32)GRANDY[i] + 6.0f;
        return 0.3f;
    case UPRIGHT:
        if (i < 5) { e[2] = e[0] + 118.0f; e[4] = 4.4f; }
        else e[2] = e[0] - 74.0f;
        e[3] = -14.0f;
        return 0.34f;
    case FELT:
        e[2] = e[0]; e[3] = -14.0f;
        return 0.2f;
    case TINES:
        e[2] = e[0] + 5.0f; e[3] = 40.0f + 5.0f * f; e[4] = 5.0f;
        return 0.34f;
    case WHEELS: {                               /* its drawbars hang from the top, some out further than others */
        static const uint8_t OUT[12] = {66, 66, 52, 58, 40, 46, 28, 34, 22, 42, 18, 28};
        e[0] = e[2] = 21.0f + 18.0f * f; e[1] = -8.0f; e[3] = (f32)OUT[i]; e[4] = 12.0f;
        return 0.95f;
    }
    case TAPES:
        e[2] = e[0]; e[3] = -14.0f; e[4] = 5.4f;
        return 0.28f;
    case PIPES:
        e[2] = e[0]; e[3] = 62.0f - 84.0f * m + (i & 1 ? 8.0f : 0.0f); e[4] = 12.0f;
        return 0.16f;
    case REEDS:
        e[2] = e[0] + (e[0] - 120.0f) * 0.55f; e[3] = 44.0f + 40.0f * m * m; e[4] = 5.0f;
        return 0.4f;
    case SLIDE:                                  /* away to where they meet */
        e[2] = 120.0f + (e[0] - 120.0f) * 0.14f; e[3] = 64.0f; e[4] = 2.6f;
        return 0.3f;
    }
}

static int bends(int algo) { return algo == TINES || algo == REEDS; }    /* held at one end only */

/* The heavy curve, moved by (0, dy) and with its corners cut twice */
static SMALL void curve(int from, int to, f32 mt, f32 dy, f32 w, f32 a)
{
    f32 p[2 * 32], q[2 * 32];
    int i, k, pass, n = NCURVE;
    for (i = 0; i < n; i++)
        for (k = 0; k < 2; k++)
            p[2 * i + k] = lerpf((f32)CURVE[from][i][k], (f32)CURVE[to][i][k], mt) + (k ? dy : 0.0f);
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < n - 1; i++)
            for (k = 0; k < 2; k++) {
                q[4 * i + k] = lerpf(p[2 * i + k], p[2 * i + 2 + k], 0.25f);
                q[4 * i + 2 + k] = lerpf(p[2 * i + k], p[2 * i + 2 + k], 0.75f);
            }
        n = 2 * n - 2;
        for (i = 0; i < 2 * n; i++)
            p[i] = q[i];
    }
    g_poly(p, n, 0, w, a);
}

/* The octave: white keys, then the black ones on top of them. What is down is lit, and sinks. */
static SMALL void octave(void)
{
    static const uint8_t WHITE[7] = {0, 2, 4, 5, 7, 9, 11}, BLACK[5] = {1, 3, 6, 8, 10};
    static const int8_t BX[9] = {-2, -1, 1, 2, 4, 5, 6, 8, 9};
    f32 q[8], d;
    int j;
    for (j = -2; j < 9; j++) {
        f32 amp = j >= 0 && j < 7 ? P[WHITE[j]].amp : 0.0f, x = (f32)j;
        d = 0.05f * sat(amp * 3.0f);
        board(x + 0.04f, d, q); board(x + 0.96f, d, q + 2); board(x + 0.96f, 1.0f, q + 4); board(x + 0.04f, 1.0f, q + 6);
        g_fillv(q, 4, q[1], lerpf(0.13f, 1.0f, sat(amp * 1.6f)), 244.0f, lerpf(0.36f, 0.62f, amp));
        g_poly(q, 4, 1, 1.4f, 0.5f + 0.5f * sat(amp * 3.0f));
    }
    for (j = 0; j < 9; j++) {
        f32 amp = j >= 2 && j < 7 ? P[BLACK[j - 2]].amp : 0.0f, x = (f32)BX[j];
        d = 0.04f * sat(amp * 3.0f);
        board(x - 0.31f, 0.0f, q); board(x + 0.31f, 0.0f, q + 2); board(x + 0.31f, 0.58f + d, q + 4); board(x - 0.31f, 0.58f + d, q + 6);
        g_mode(G_PAINT);
        g_fill(q, 4, 0.0f);
        g_poly(q, 4, 1, 3.5f, 0.0f);
        g_mode(G_MAX);
        if (amp > 0.01f)
            g_fillv(q, 4, q[1], sat(amp * 1.6f), q[5], 0.6f * amp);
        g_poly(q, 4, 1, 1.4f, 0.5f + 0.5f * sat(amp * 3.0f));
        board(x - 0.2f, 0.5f + d, q); board(x + 0.2f, 0.5f + d, q + 2);
        g_line(q[0], q[1], q[2], q[3], 1.5f, 0.7f + 0.3f * amp);       /* the light on its front edge */
    }
}

static SMALL void keys_draw(const Vis *vis)
{
    f32 dt = vis->dt, damp = vis->k[0], touch = vis->k[1], trem = vis->k[2], age = vis->k[3], mt = smooth01(vis->algo_t);
    f32 want[NKEY] = {0}, su, su0, a, felt = damp * 0.36f, t60 = 5.0f * exp2fx(-damp * 5.0f), lev = sat(vis->level * 2.5f);
    f32 sway = trem * 11.0f * sin_turns(vis->t * lerpf(1.2f, 3.2f, trem));
    int algo = KALGO(vis->algo), prev = KALGO(vis->algo_prev), i, j, held = KA[algo].kind >= K_HELD;

    if (vis->fresh) {
        for (i = 0; i < NKEY; i++) P[i].amp = 0.0f;
        H.seen = vis->notes;
        H.at = 5;
        H.x = 120.0f; H.y = -20.0f;
        H.side = 1.0f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].on) {
            int s = art_pc(vis->v[i].pitch);
            f32 w = vis->v[i].env * (held ? 0.85f : exp2fx(-4.0f * vis->v[i].age / t60));
            want[s] = maxf(want[s], w);
            if (vis->v[i].serial != P[s].serial && vis->v[i].age < 0.2f) {
                P[s].serial = vis->v[i].serial;
                P[s].ph = 0.0f;
            }
        }
    if (vis->notes != H.seen) {
        H.seen = vis->notes;
        H.at = art_pc(vis->last_pitch);
        H.side = -H.side;
        H.hit = 1.0f;
    }
    H.hit = maxf(0.0f, H.hit - dt * 5.0f);
    for (i = 0; i < NBOARD; i++)
        kb[i] = lerpf(BOARD[prev][i], BOARD[algo][i], mt);

    g_origin(sway, 0.0f);

    /* ---- far off: what stands behind the parts, faint ---- */
    a = art_on(vis, GRAND);                      /* the round hole in its frame */
    if (a > 0.01f) {
        g_ring(66.0f, 58.0f, 15.0f, 1.3f, 0.35f * a);
        g_ring(66.0f, 58.0f, 10.0f, 1.0f, 0.25f * a);
    }
    a = art_on(vis, WHEELS);                     /* the horn that goes round behind its lip, and where it points */
    if (a > 0.01f) {
        f32 c, s;
        horn = fractf(horn + dt * lerpf(0.35f, 2.6f, trem));
        c = cos_turns(horn); s = sin_turns(horn);
        for (i = 0; i < 3; i++)
            art_oval(120.0f, 104.0f, 142.0f - 34.0f * (f32)i, 29.0f - 7.0f * (f32)i, 1.2f, (0.34f - 0.07f * (f32)i) * a);
        for (j = -1; j <= 1; j += 2) {
            f32 f = (f32)j, x = 120.0f + f * c * 88.0f, y = 104.0f + f * s * 13.0f, near = 1.0f + 0.3f * f * s, wx = 9.0f * s, wy = 15.0f * near, tri[8];
            tri[0] = 120.0f; tri[1] = 99.0f; tri[2] = x + wx; tri[3] = y - wy; tri[4] = x - wx; tri[5] = y + wy; tri[6] = 120.0f; tri[7] = 109.0f;
            g_fill(tri, 4, (j > 0 ? 0.22f + 0.5f * lev : 0.10f) * a);
            g_line(tri[0], tri[1], tri[2], tri[3], 1.6f, 0.7f * a);
            g_line(tri[6], tri[7], tri[4], tri[5], 1.6f, 0.7f * a);
            g_ellipse(x, y, 3.0f + 9.0f * absf(s), wy, 1.8f, 0.9f * a);
            if (j > 0 && lev > 0.02f)
                g_glow(x + f * c * 14.0f, y, 34.0f * near, 0.55f * lev * a);
        }
        g_disc(120.0f, 104.0f, 8.0f, a);
    }
    a = art_on(vis, SLIDE);                      /* the moon, the stars, and the frets that come towards you */
    if (a > 0.01f) {
        g_glow(176.0f, 26.0f, 54.0f, (0.25f + 0.3f * lev) * a);
        g_disc(176.0f, 26.0f, 17.0f, 0.95f * a);
        g_mode(G_PAINT);
        g_disc(169.0f, 21.0f, 15.0f, 0.0f);
        g_mode(G_MAX);
        for (i = 0; i < 16; i++) {
            f32 h = art_hash((uint32_t)i + 9u);
            g_disc(240.0f * art_hash((uint32_t)i + 77u), 46.0f * h, 0.8f + 0.5f * h, (0.35f + 0.3f * sin_turns(vis->t * 0.3f + h * 5.0f)) * a);
        }
        for (i = 0; i < 9; i++) {
            f32 u = ((f32)i + fractf(vis->t * 0.25f)) * (1.0f / 9.0f), y = 64.0f + 104.0f * u * u, w = lerpf(16.0f, 118.0f, u * u);
            g_line(120.0f - w, y, 120.0f + w, y, 0.8f + 1.2f * u, (0.12f + 0.32f * u) * a);
        }
    }
    a = art_on(vis, PIPES);                      /* a round window, high up, slowly turning */
    if (a > 0.01f) {
        g_glow(120.0f, 22.0f, 90.0f, (0.10f + 0.25f * lev) * a);
        for (i = 0; i < 3; i++)
            g_ring(120.0f, 22.0f, 14.0f + 13.0f * (f32)i, 1.2f, 0.4f * a);
        for (i = 0; i < 12; i++) {
            f32 an = (f32)i / 12.0f + vis->t * 0.01f, c = cos_turns(an), s = sin_turns(an);
            g_line(120.0f + 14.0f * c, 22.0f + 14.0f * s, 120.0f + 40.0f * c, 22.0f + 40.0f * s, 1.0f, 0.35f * a);
        }
    }
    a = art_on(vis, REEDS);                      /* the folds of the bellows, drawing breath */
    for (i = 1; i < 5 && a > 0.01f; i++)
        curve(prev, algo, mt, (13.0f + 8.0f * lev + 1.5f * sin_turns(vis->t * 0.2f)) * (f32)i, 1.3f, (0.5f - 0.08f * (f32)i) * a);
    a = art_on(vis, TAPES);                      /* the rollers they run round, turning */
    if (a > 0.01f)
        for (j = 0; j < 2; j++) {
            f32 y = 22.0f + 108.0f * (f32)j;
            g_line(-10.0f, y - 7.0f, 250.0f, y - 7.0f, 1.2f, 0.4f * a);
            g_line(-10.0f, y + 7.0f, 250.0f, y + 7.0f, 1.2f, 0.4f * a);
            for (i = 0; i < 13; i++) {
                f32 x = 20.0f * ((f32)i + fractf(vis->t * (0.1f + 0.5f * lev))) - 10.0f;
                g_line(x, y - 6.0f, x - 5.0f, y + 6.0f, 1.0f, 0.22f * a);
            }
        }

    /* ---- the parts ---- */
    for (i = 0; i < NKEY; i++) {
        f32 e[5], q[5], dx, dy, len, nx, ny, amp, live = 1.0f - felt, A, pts[2 * 13], bend, wd, hung;
        layout(algo, i, e);
        layout(prev, i, q);
        for (j = 0; j < 5; j++)
            P[i].e[j] = e[j] = lerpf(q[j], e[j], mt);
        if (age > 0.02f) {                       /* AGE: crooked */
            e[2] += (art_hash((uint32_t)i + 40u) - 0.5f) * 30.0f * age;
            e[3] += (art_hash((uint32_t)i + 60u) - 0.5f) * 22.0f * age;
        }
        P[i].amp += (want[i] - P[i].amp) * minf(1.0f, dt * (want[i] > P[i].amp ? 50.0f : 12.0f));
        P[i].ph = fractf(P[i].ph + dt * (3.0f + 0.25f * (f32)i));
        amp = P[i].amp;
        hung = art_on(vis, WHEELS);              /* a bar that is played is pulled out */
        if (hung > 0.01f)
            P[i].e[3] = e[3] += (16.0f * amp + (touch - 0.5f) * 22.0f * (f32)(i > 1)) * hung * (1.0f - 0.5f * damp);
        dx = e[2] - e[0]; dy = e[3] - e[1];
        len = sqrtfx(dx * dx + dy * dy) + 0.01f;
        nx = -dy / len; ny = dx / len;
        bend = lerpf(bends(prev) ? 1.0f : 0.0f, bends(algo) ? 1.0f : 0.0f, mt);
        A = amp * lerpf(8.0f, 15.0f, bend) * cos_turns(P[i].ph) * sat((9.0f - e[4]) * 0.3f);
        wd = 0.46f + 0.54f * sat(amp * 3.0f);
        if (e[4] > 5.5f) {                       /* a pipe: two walls, a light down one side, and the air in it lit */
            f32 hw = e[4] * 0.5f, box[8];
            box[0] = e[0] - nx * hw; box[1] = e[1] - ny * hw; box[2] = e[2] - nx * hw; box[3] = e[3] - ny * hw;
            box[4] = e[2] + nx * hw; box[5] = e[3] + ny * hw; box[6] = e[0] + nx * hw; box[7] = e[1] + ny * hw;
            g_mode(G_PAINT);
            g_fill(box, 4, 0.0f);
            g_mode(G_MAX);
            g_fillv(box, 4, minf(e[1], e[3]), 0.10f + 0.8f * amp, maxf(e[1], e[3]), 0.22f + 0.3f * amp);
            g_poly(box, 4, 1, 1.4f, wd);
            g_line(e[0] - hw * 0.4f, e[1], e[2] - hw * 0.4f, e[3], 1.0f, 0.4f);
            a = art_on(vis, PIPES);
            if (a > 0.01f) {                     /* its mouth, and breath out of its top */
                f32 y = e[1] - 22.0f;
                g_mode(G_PAINT);
                g_ellipse(e[0], y, 3.6f, 5.0f, 0.0f, 0.0f);
                g_mode(G_MAX);
                g_ellipse(e[0], y, 3.6f, 5.0f, 1.2f, wd * a);
                for (j = 0; j < 3 && amp > 0.05f; j++) {
                    f32 u = fractf(vis->t * 1.3f + (f32)j * 0.333f + art_hash((uint32_t)i));
                    g_glow(e[2] + sin_turns(u + (f32)i * 0.3f) * 5.0f, maxf(e[3], 20.0f) - 4.0f - 26.0f * u, 4.0f + 9.0f * u, amp * (1.0f - u) * a);
                }
            }
            if (hung > 0.01f) {                  /* a drawbar's marks, and its knob */
                for (j = 1; j <= 7; j++)
                    g_line(e[0] - 2.5f, e[3] - 4.0f - 9.0f * (f32)j, e[0] + 2.5f, e[3] - 4.0f - 9.0f * (f32)j, 1.0f, 0.5f * hung);
                g_line(e[2] - 3.5f, e[3] + 1.0f, e[2] + 3.5f, e[3] + 1.0f, 9.0f, (0.62f + 0.38f * amp) * hung);
            }
        } else {
            for (j = 0; j <= 12; j++) {
                f32 u = (f32)j / 12.0f, d = A * lerpf(sin_turns(u * 0.5f) + 0.35f * sin_turns(u) * cos_turns(P[i].ph * 2.0f), u * u, bend);
                pts[2 * j] = e[0] + dx * u * live + nx * d;
                pts[2 * j + 1] = e[1] + dy * u * live + ny * d;
            }
            if (amp > 0.03f && bend < 0.5f) {    /* the blur of its swing */
                f32 B = absf(amp) * 9.0f, mx = e[0] + dx * 0.5f * live, my = e[1] + dy * 0.5f * live;
                art_bow(e[0], e[1], mx + nx * B, my + ny * B, e[0] + dx * live, e[1] + dy * live, 1.0f, 0.34f);
                art_bow(e[0], e[1], mx - nx * B, my - ny * B, e[0] + dx * live, e[1] + dy * live, 1.0f, 0.34f);
            }
            g_poly(pts, 13, 0, e[4], wd);
            if (age > 0.05f)                     /* AGE: and its double, a little off */
                g_line(e[0] + nx * 4.0f * age, e[1] + ny * 4.0f * age, e[0] + dx * live + nx * 7.0f * age, e[1] + dy * live + ny * 7.0f * age, 1.0f, 0.5f * age);
            a = art_on(vis, TINES);              /* the pickup each tine rings at */
            if (a > 0.01f) {
                f32 y = e[3] - 15.0f;
                g_line(e[2], y - 60.0f, e[2], y - 7.0f, 1.2f, 0.3f * a);
                g_ring(e[2], y, 6.0f, 1.8f, (0.45f + 0.55f * amp) * a);
                g_disc(e[2], y, 2.2f, (0.45f + 0.55f * amp) * a);
                if (amp > 0.02f)
                    g_glow(e[2], y, 24.0f, 0.8f * amp * a);
            }
            a = art_on(vis, TAPES);              /* the tape runs past its head as long as the key is down */
            if (a > 0.01f) {
                P[i].run = fractf(P[i].run + dt * 1.6f * (amp > 0.04f ? 1.0f : 0.0f));
                g_mode(G_PAINT);
                for (j = 0; j < 9; j++) {
                    f32 y = -8.0f + ((f32)j + P[i].run) * 19.0f;
                    if (y < e[1] - 4.0f)
                        g_line(e[0] - 1.0f, y, e[0] + 1.0f, y, 3.0f, 0.0f);
                }
                g_mode(G_MAX);
            }
        }
        if (felt > 0.01f && hung < 0.5f)         /* DAMP: the felt */
            g_line(e[0] + dx * live, e[1] + dy * live, e[2], e[3], maxf(6.0f, e[4]), 0.75f);
    }

    /* ---- nearer: the heavy curve, and what is on it ---- */
    a = art_on(vis, FELT);                       /* the felt itself, thick and soft, let down over the strings */
    if (a > 0.01f) {
        g_mode(G_PAINT);
        g_rect(-20.0f, 38.0f, 280.0f, 46.0f * a, 0.0f);
        g_mode(G_MAX);
        g_rect(-20.0f, 38.0f, 280.0f, 46.0f * a, 0.15f * a);
        g_line(-20.0f, 38.0f, 260.0f, 38.0f, 1.4f, 0.5f * a);
        for (i = 0; i < 40; i++) {
            f32 x = fractf(art_hash((uint32_t)i + 3u)) * 236.0f, y = 38.0f + (7.0f + 31.0f * art_hash((uint32_t)i + 90u)) * a, t = art_hash((uint32_t)i + 50u) - 0.5f;
            g_line(x, y, x + 7.0f, y + 7.0f * t, 1.0f, 0.42f * a);
        }
    }
    g_mode(G_PAINT);
    curve(prev, algo, mt, 0.0f, 9.0f, 0.0f);
    g_mode(G_MAX);
    curve(prev, algo, mt, 0.0f, 4.6f, 0.86f + 0.14f * lev);
    a = art_on(vis, GRAND) + art_on(vis, UPRIGHT);
    if (a > 0.01f)
        curve(prev, algo, mt, 8.0f, 1.2f, 0.4f * a);
    a = art_on(vis, TAPES);                      /* the heads, one a tape, lit by what they read */
    for (i = 0; i < NKEY && a > 0.01f; i++) {
        f32 amp = P[i].amp, x = P[i].e[0];
        if (amp > 0.03f)
            g_glow(x, 90.0f, 26.0f, 0.9f * amp * a);
        g_mode(G_PAINT);
        g_rect(x - 7.0f, 80.0f, 14.0f, 18.0f, 0.0f);
        g_mode(G_MAX);
        g_rect(x - 5.5f, 82.0f, 11.0f, 14.0f, (0.5f + 0.5f * sat(amp * 3.0f)) * a);
    }

    {                                            /* ---- in front: the octave, on its own dark ---- */
        f32 q[8];
        g_mode(G_PAINT);
        for (j = 0; j < 12; j++) {               /* a strip at a time, as the row bows */
            f32 x = -2.0f + (f32)j;
            board(x, -0.03f, q); board(x + 1.02f, -0.03f, q + 2); board(x + 1.02f, 1.0f, q + 4); board(x, 1.0f, q + 6);
            g_fill(q, 4, 0.0f);
        }
        g_mode(G_MAX);
        octave();
    }

    if (egg_t[EGG_NAP] >= 0.0f)                  /* (hidden: left alone, he sleeps) */
        for (i = 0; i < 3; i++) {
            f32 u = fractf(egg_t[EGG_NAP] * 0.28f + (f32)i * 0.333f), s = H.x > 170.0f ? -1.0f : 1.0f;
            g_text(H.x + s * (16.0f + 26.0f * u + 4.0f * sin_turns(u * 2.0f)), H.y - 16.0f - 46.0f * u, "Z", 8.0f + 9.0f * u, 1.8f, sat(egg_t[EGG_NAP]) * sat(4.0f * u) * (1.0f - u), 1);
        }

    /* the hammer: he waits beside the part he last struck, and swings through to strike */
    {
        f32 t0[5], e[5], dx, dy, len, nx, ny, r = lerpf(15.0f, 8.0f, touch) * (1.0f + 0.2f * H.hit), tx, ty, dir, hx, hy, sq = 1.0f - 0.2f * H.hit;
        su = layout(algo, H.at, e);
        su0 = layout(prev, H.at, t0);
        su = lerpf(su0, su, mt) * (1.0f - felt);
        for (j = 0; j < 5; j++)
            e[j] = P[H.at].e[j];
        dx = e[2] - e[0]; dy = e[3] - e[1];
        len = sqrtfx(dx * dx + dy * dy) + 0.01f;
        nx = -dy / len; ny = dx / len;
        spring_z(&H.off, &H.offv, H.side * (r + 2.0f), 26.0f, 0.5f, dt);
        tx = e[0] + dx * su + nx * H.off;
        ty = e[1] + dy * su + ny * H.off + (egg_t[EGG_NAP] >= 0.0f ? 3.0f * sin_turns(egg_t[EGG_NAP] * 0.28f) : 0.0f);
        {
            const f32 sl = art_on(vis, SLIDE), px = H.x, py = H.y, om = lerpf(24.0f, 15.0f, sl);
            spring(&H.x, &H.vx, tx, om, dt);
            spring(&H.y, &H.vy, ty, om, dt);
            if (sl > 0.01f) {                    /* SLIDE: he goes along, and leaves a light behind him */
                g_glow(H.x, H.y, 36.0f, (0.25f + 0.5f * lev) * sl);
                g_beam(H.x, H.y, H.x - (H.x - px) * 7.0f, H.y - (H.y - py) * 7.0f, 20.0f, 2.0f, 0.8f * sl, 0.0f, 1.0f);
            }
        }
        dir = H.off > 0.0f ? 1.0f : -1.0f;
        hx = nx * dir; hy = ny * dir;            /* away from the string: where his handle goes */
        g_mode(G_PAINT);
        g_disc(H.x, H.y, r + 4.0f, 0.0f);
        g_line(H.x, H.y, H.x + hx * r * 2.6f, H.y + hy * r * 2.6f, 8.0f, 0.0f);
        g_mode(G_MAX);
        g_line(H.x + hx * r * 0.7f, H.y + hy * r * 0.7f, H.x + hx * r * 2.6f, H.y + hy * r * 2.6f, 3.4f, 1.0f);
        g_line(H.x - hy * r * 0.62f, H.y + hx * r * 0.62f, H.x + hy * r * 0.62f, H.y - hx * r * 0.62f, r * 1.45f * sq, 1.0f);    /* his felt, squashed as he strikes */
        art_eyes(H.x, H.y - r * 0.08f, r * 0.3f, r * 0.1f + 0.7f, fractf(vis->t * 0.23f) < 0.03f || H.hit > 0.75f || egg_t[EGG_NAP] >= 0.0f ? 1.0f : 0.0f, 0.0f, -1.0f);
    }
    g_origin(0.0f, 0.0f);
}

const InstDef inst_keys = {
    "KEYS",
    {255, 236, 206},
    {"DAMP", "TOUCH", "TREM", "AGE"},
    {"GRAND", "UPRIGHT", "FELT", "TINES", "WHEELS", "TAPES", "PIPES", "REEDS", "SLIDE"},
    {{25, 50, 0, 5}, 0, {0, 50, 100, 34}, {0, 55, 0, 0}, {6, 3, 26, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.3f,
    keys_block, keys_note, keys_render, keys_post, keys_draw,
};
