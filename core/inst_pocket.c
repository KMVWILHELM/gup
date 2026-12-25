/* POCKET: eight pocket gadgets. Two are little drum machines (a drum on every note of the octave, as KIT
 * has them), the others play a tune, and each has a small drum part of its own that goes along for as long
 * as a key is held. All of it is worked out as it plays: nothing here is a recording.
 *
 *   TICK   a drum machine: round, soft, a little tinny          a metronome
 *   THUD   a bass                                               a weight on a spring
 *   CLANK  metal: two tones that do not agree                   cog wheels
 *   BLIP   an old arcade machine                                something small that jumps
 *   DESK   an office: a printer's buzz, keys, a bell            a typewriter
 *   BOLT   a robot                                              its head
 *   SNAP   the other drum machine: hard, electric               jaws
 *   YAP    a voice: every note another syllable                 a mouth
 *
 *   K1 TONE    what each is made of, dull to bright             (see each: scene)
 *   K2 SNAP    how long the drums ring, how plucked the tunes   (see each: scene)
 *   K3 BITS    fewer bits, fewer samples                        the picture goes to blocks
 *   K4 BEAT    its own drums, while a key is held               its steps come up and run
 */
#include "internal.h"
#include "dsp.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { TICK, THUD, CLANK, BLIP, DESK, BOLT, SNAP, YAP };

/* a drum: a tone that falls, and noise */
typedef struct Drum {
    uint8_t note, fall, fast;                    /* the tone, semitones it falls from, and how fast (ms) */
    uint8_t tone, tdec;                          /* percent, hundredths of a second */
    uint8_t noise, ndec, cut;                    /* percent, hundredths, the note it is cut at */
    uint8_t kind;                                /* D_ below */
} Drum;
enum { D_SINE, D_METAL, D_CLAP, D_BELL };
static const Drum DRUMS[2][12] = {
    {   /* TICK */
        {31, 26, 22, 100, 28,  8, 1, 100, D_SINE}, {80, 5, 6, 80, 4,  30, 2, 120, D_SINE},
        {55, 9, 14, 60, 12,  70, 16, 112, D_SINE}, {60, 0, 10, 0, 1,  100, 16, 102, D_CLAP},
        {41, 7, 45, 95, 30,  6, 3, 100, D_SINE}, {46, 7, 45, 95, 26,  6, 3, 100, D_SINE},
        {88, 0, 10, 42, 5,  45, 5, 128, D_METAL}, {51, 7, 45, 95, 22,  6, 3, 100, D_SINE},
        {60, 0, 10, 0, 1,  60, 7, 126, D_SINE}, {73, 0, 10, 60, 28,  0, 1, 100, D_BELL},
        {88, 0, 10, 42, 30,  45, 32, 128, D_METAL}, {84, 0, 10, 40, 95,  50, 85, 124, D_METAL},
    },
    {   /* SNAP */
        {28, 48, 12, 100, 20,  45, 1, 118, D_SINE}, {74, 24, 5, 90, 5,  20, 1, 124, D_SINE},
        {50, 30, 10, 70, 10,  95, 20, 120, D_SINE}, {60, 0, 10, 0, 1,  100, 26, 110, D_CLAP},
        {36, 36, 60, 95, 34,  12, 2, 116, D_SINE}, {43, 36, 55, 95, 28,  12, 2, 116, D_SINE},
        {96, 0, 10, 60, 3,  50, 3, 130, D_METAL}, {50, 36, 50, 95, 24,  12, 2, 116, D_SINE},
        {60, 40, 90, 25, 9,  55, 9, 130, D_SINE}, {79, 0, 10, 65, 16,  0, 1, 100, D_BELL},
        {96, 0, 10, 60, 22,  50, 20, 130, D_METAL}, {67, 60, 200, 50, 60,  50, 70, 128, D_SINE},
    },
};

static struct { int algo; f32 tone, snap, bits, beat, dec, isr, sr; } P;

static void pocket_block(const Blk *b)
{
    P.algo = b->algo & 7;
    P.tone = b->k[0];
    P.snap = b->k[1];
    P.bits = b->k[2];
    P.beat = b->k[3];
    P.dec = exp2fx((0.5f - b->k[1]) * 3.6f);
    P.isr = b->isr;
    P.sr = b->sr;
}

/* s: 0 the tone's level, 1 the noise's, 2 how far it still has to fall, 3 and 4 the noise's filter, 5 its age */
static void drum_hit(f32 *s, f32 *ph)
{
    s[0] = s[1] = s[2] = 1.0f;
    s[3] = s[4] = s[5] = 0.0f;
    ph[0] = ph[1] = ph[2] = 0.0f;
}

static void drum_run(const Drum *d, f32 *s, f32 *ph, uint32_t *rng, f32 semis, f32 bright, f32 dec, f32 gain, f32 *out, int n)
{
    f32 sr = P.sr, isr = P.isr;
    f32 inc = minf(mtof((f32)d->note + semis + (f32)d->fall * s[2] * (0.6f + 0.8f * bright)) * isr, 0.4f);
    f32 kf = 1.0f - onepole_k((f32)d->fast * 0.001f, sr), kt = 1.0f - onepole_k(maxf((f32)d->tdec * 0.0045f * dec, 0.002f), sr);
    f32 kn = 1.0f - onepole_k(maxf((f32)d->ndec * 0.0045f * dec, 0.0012f), sr), cut = onepole_k(0.159f / mtof((f32)d->cut + semis * 0.5f + (bright - 0.5f) * 20.0f), sr);
    f32 et = s[0], en = s[1], lp = s[3], hp = s[4], age = s[5], a = ph[0], bb = ph[1], c = ph[2];
    f32 gt = (f32)d->tone * 0.01f * gain, gn = (f32)d->noise * 0.012f * gain * (0.55f + 0.9f * bright), low = d->kind == D_METAL ? 0.35f : 0.06f;
    int i, kind = d->kind;
    for (i = 0; i < n; i++) {
        f32 x, w = noise_s(rng), ne = en;
        if (kind == D_CLAP && age < 0.034f)      /* four hands, not quite together */
            ne = 1.0f - 0.85f * fractf(age * (1.0f / 0.0115f));
        else
            en *= kn;
        lp += cut * (w - lp);
        hp += low * (lp - hp);
        if (kind == D_METAL)
            x = ((a < 0.5f) ^ (bb < 0.5f) ? 0.5f : -0.5f) + (c < 0.5f ? 0.4f : -0.4f);
        else if (kind == D_BELL)
            x = (a < 0.5f ? 0.5f : -0.5f) + (bb < 0.5f ? 0.4f : -0.4f);
        else
            x = tsin(a);
        out[i] += x * et * gt + (lp - hp) * ne * gn;
        a += inc; if (a >= 1.0f) a -= 1.0f;
        bb += inc * 1.483f; if (bb >= 1.0f) bb -= 1.0f;
        c += inc * 0.7411f; if (c >= 1.0f) c -= 1.0f;
        et *= kt;
        age += isr;
    }
    for (i = 0; i < n; i++)
        s[2] *= kf;
    s[0] = et; s[1] = en; s[3] = lp; s[4] = hp; s[5] = age;
    ph[0] = a; ph[1] = bb; ph[2] = c;
}

static void pocket_note(Voice *v, const Blk *b)
{
    int i;
    (void)b;
    if (!v->u[0])
        v->u[0] = 0x90C4E7u + v->idx * 7919u;
    for (i = 0; i < 14; i++)
        v->s[i] = 0.0f;
    drum_hit(v->s, v->ph);
    v->ph[3] = v->ph[4] = 0.0f;
    v->pan = (v->r1 - 0.5f) * 0.3f;
}

/* what a mouth is shaped like: the first three places it rings, for A E I O U */
static const uint16_t VOWEL[5][3] = {{780, 1200, 2550}, {520, 1850, 2500}, {300, 2250, 2950}, {460, 820, 2400}, {330, 680, 2250}};

static void pocket_render(Voice *v, const Blk *b, f32 *out, int n)
{
    int i, algo = P.algo;
    f32 pitch = v->pitch + b->bend, f = minf(mtof(pitch) * b->isr, 0.3f), t = v->age, tone = P.tone;
    f32 pa = v->ph[0], pb = v->ph[1], pc = v->ph[2], lo, bp;
    f32 pluck = exp2fx(-t * (0.6f + 11.0f * P.snap * P.snap));       /* SNAP: from held to plucked */
    f32 body = lerpf(1.0f, pluck, minf(1.0f, P.snap * 1.6f));
    Svf q;

    if (algo == TICK || algo == SNAP) {
        int type = v->note % 12;
        for (i = 0; i < n; i++)
            out[i] = 0.0f;
        drum_run(&DRUMS[algo == SNAP][type], v->s, v->ph, &v->u[0], ((f32)v->note - 60.0f - (f32)type) * 0.42f + b->bend, tone, P.dec, 1.0f, out, n);
        if (algo == SNAP)
            for (i = 0; i < n; i++)
                out[i] = softclip(out[i] * 1.9f) * 0.8f;
        goto bits;
    }
    switch (algo) {
    case THUD: {                                 /* a saw and a square under it, and a filter that shuts */
        f32 fs = f * 0.5f, duty = 0.5f;
        svf_set(&q, mtof(pitch) * exp2fx(0.4f + 3.4f * tone * (0.35f + 0.65f * exp2fx(-t * (3.0f + 9.0f * P.snap))) + 0.8f * tone), 1.0f + 2.2f * tone, b->isr);
        for (i = 0; i < n; i++) {
            f32 x = saw_bl(pa, f) * 0.55f + pulse_bl(pb, fs, duty) * 0.45f;
            SVF_TICK(q, &v->s[6], x, lo, bp);
            out[i] = softclip(lo * 1.7f) * body + 0.35f * tsin(pb) * body;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
            pb += fs; if (pb >= 1.0f) pb -= 1.0f;
        }
        break;
    }
    case CLANK: {                                /* a tone, and one that does not agree shaking it */
        f32 r, ix = (0.12f + 0.5f * tone) * exp2fx(-t * 5.0f) + 0.10f * tone;
        f32 ring = exp2fx(-t * (1.0f + 6.0f * P.snap));
        r = minf(f * lerpf(1.414f, 3.53f, (f32)ifloor(tone * 4.0f + 0.5f) * 0.25f), 0.4f);
        for (i = 0; i < n; i++) {
            f32 m = tsin(pb);
            out[i] = (tsin(pa + ix * m) * 0.7f + tsin(pa * 1.0f + 0.25f) * m * 0.45f * ring) * body;
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
            pb += r; if (pb >= 1.0f) pb -= 1.0f;
        }
        break;
    }
    case BLIP: {                                 /* a narrow pulse that starts up the octave, and flutters */
        static const uint8_t DUTY[4] = {50, 25, 12, 6};
        f32 g = minf(f * (t < 0.045f ? 2.0f : (t < 0.075f ? 1.4983f : 1.0f)), 0.3f), duty = (f32)DUTY[iclamp((int)(tone * 4.0f), 0, 3)] * 0.01f;
        f32 fl = t > 0.28f ? 1.0f + 0.006f * (fractf(t * 6.5f) < 0.5f ? 1.0f : -1.0f) : 1.0f;
        g *= fl;
        for (i = 0; i < n; i++) {
            out[i] = pulse_bl(pa, g, duty) * 0.6f * body;
            pa += g; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    }
    case DESK: {                                 /* pins on paper: a buzz let through in lines, a key's clack, a bell */
        f32 line = fractf(t * 11.0f), gate = t < 0.02f ? 0.0f : (line < 0.72f ? 1.0f : 0.12f), bf = minf(f * 4.0f, 0.4f), clack = exp2fx(-t * 260.0f), bell = 0.35f * exp2fx(-t * 5.0f) * tone;
        svf_set(&q, 500.0f + 5200.0f * tone + mtof(pitch), 1.4f, b->isr);
        for (i = 0; i < n; i++) {
            f32 x;
            v->s[9] += 0.02f * (gate - v->s[9]);
            x = pulse_bl(pa, f, 0.16f) * 0.9f * v->s[9] + noise_s(&v->u[0]) * (0.10f * v->s[9] + 1.6f * clack);
            SVF_TICK(q, &v->s[6], x, lo, bp);
            out[i] = lo * body + bell * tsin(pb);
            pa += f; if (pa >= 1.0f) pa -= 1.0f;
            pb += bf; if (pb >= 1.0f) pb -= 1.0f;
        }
        break;
    }
    case BOLT: {                                 /* a wave started over by another, and a comb a hair behind it */
        f32 wob = 1.0f + 0.012f * tsin(t * 5.5f) * minf(1.0f, t * 3.0f), g = f * wob, ratio = 1.0f + 5.0f * tone * (0.35f + 0.65f * exp2fx(-t * 4.0f)), r2 = ratio * 1.5f;
        for (i = 0; i < n; i++) {
            f32 w = 1.0f - pa;
            out[i] = (tsin(pa * ratio) * w + 0.5f * tsin(pa * r2) * w * w + 0.45f * (pb < 0.5f ? 1.0f : -1.0f) * tsin(pa)) * body * 0.8f;
            pa += g; if (pa >= 1.0f) pa -= 1.0f;
            pb += g * 0.5f; if (pb >= 1.0f) pb -= 1.0f;
        }
        break;
    }
    default: {                                   /* YAP: a buzz through a mouth that moves from one vowel to the next */
        int from = (v->note * 3 + 1) % 5, to = (v->note * 2) % 5, j;
        f32 u = smooth01(t * 5.0f - 0.25f), size = exp2fx((tone - 0.5f) * 0.9f), hiss = exp2fx(-t * 70.0f);
        static const f32 G[3] = {1.0f, 0.55f, 0.32f};
        Svf w[3];
        f32 g = f * (1.0f + 0.010f * tsin(t * 5.1f) * minf(1.0f, t * 2.0f));
        for (j = 0; j < 3; j++)
            svf_set(&w[j], lerpf((f32)VOWEL[from][j], (f32)VOWEL[to][j], u) * size, 6.0f + 2.0f * (f32)j, b->isr);
        for (i = 0; i < n; i++) {
            f32 x = saw_bl(pa, g) * 0.8f + noise_s(&v->u[0]) * (0.05f + 0.7f * hiss), y = 0.18f * tsin(pa);
            for (j = 0; j < 3; j++) {
                SVF_TICK(w[j], &v->s[6 + 2 * j], x, lo, bp);
                y += bp * G[j] * 0.42f;
            }
            out[i] = y * 1.5f * body;
            pa += g; if (pa >= 1.0f) pa -= 1.0f;
        }
        break;
    }
    }
    v->ph[0] = pa; v->ph[1] = pb; v->ph[2] = pc;
bits:
    if (P.bits > 0.02f) {                        /* BITS: fewer samples, in fewer steps */
        f32 z = sqrtfx(P.bits), rate = lerpf(0.75f, 0.075f, z), steps = lerpf(200.0f, 5.0f, z), held = v->s[12], hold = v->s[13];
        for (i = 0; i < n; i++) {
            hold += rate;
            if (hold >= 1.0f) {
                hold -= 1.0f;
                held = (f32)ifloor(out[i] * steps + 0.5f) / steps;
            }
            out[i] = held;
        }
        v->s[12] = held; v->s[13] = hold;
    }
}

/* BEAT: each has its own kick, snare and hat, sixteen steps of them (the first step is the lowest bit) */
static const uint16_t BEATS[8][3] = {
    {0x0101, 0x1010, 0x5555}, {0x0449, 0x1010, 0xDDDD}, {0x1111, 0x9010, 0x4444}, {0x0501, 0x1010, 0xFFFF},
    {0x0081, 0x1410, 0x7357}, {0x2121, 0x1010, 0x5D5D}, {0x0489, 0x9210, 0xFFFF}, {0x0141, 0x5010, 0x6E6E},
};
static const uint8_t BEAT_DRUM[3] = {0, 2, 6};
static struct { f32 s[3][6], ph[3][3], pos; uint32_t rng; int step, on; } R;

static int pocket_held(void)
{
    int i;
    for (i = 0; i < NVOICE; i++)
        if (voices[i].stage && voices[i].gate && PART_SOME(voices[i].part) && insts[PART_INST(voices[i].part)] == &inst_pocket)
            return 1;
    return 0;
}

static void pocket_post(const Blk *b, f32 *l, f32 *r, int n)
{
    f32 mix[CTRL];
    int i, k, held = P.beat > 0.01f && pocket_held();
    if (n > CTRL)
        n = CTRL;
    if (!R.rng)
        R.rng = 0x51CA7u;
    if (held) {
        int was = R.step;
        if (!R.on) {                             /* the first key down starts it */
            R.pos = 0.0f;
            was = -1;
        } else
            R.pos += (f32)n * b->isr * b->bpm * (4.0f / 60.0f);
        if (R.pos >= 16.0f)
            R.pos -= 16.0f;
        R.step = (int)R.pos & 15;
        if (R.step != was)
            for (k = 0; k < 3; k++)
                if ((BEATS[P.algo][k] >> R.step) & 1u)
                    drum_hit(R.s[k], R.ph[k]);
    }
    R.on = held;
    if (R.s[0][0] + R.s[0][1] + R.s[1][0] + R.s[1][1] + R.s[2][0] + R.s[2][1] < 0.001f)
        return;
    for (i = 0; i < n; i++)
        mix[i] = 0.0f;
    for (k = 0; k < 3; k++)
        drum_run(&DRUMS[P.algo >= CLANK && P.algo != DESK && P.algo != YAP][BEAT_DRUM[k]], R.s[k], R.ph[k], &R.rng, 0.0f, 0.5f, 0.8f, k == 2 ? 0.45f : 0.9f, mix, n);
    for (i = 0; i < n; i++) {
        f32 x = mix[i] * P.beat * 0.55f;
        l[i] += x;
        r[i] += x;
    }
}

/* ---- picture: each gadget is the whole screen, and ALGORITHM slides from one to the next ---- */
#define NBIT 20
static f32 hop, hopv, swing, turnv, turn_, amp_s, press, typed, lip, fastn, cheer;
static uint32_t seen_n, seen_h;
static int side, last_note;
static f32 was_beat;
static struct { f32 x, y, vx, vy, life; } bit[NBIT];
static int next_bit;

static APART void eyes_lit(f32 x, f32 y, f32 gap, f32 r, int shut)
{
    int s;
    for (s = -1; s <= 1; s += 2)
        if (shut)
            g_line(x + gap * (f32)s - r, y, x + gap * (f32)s + r, y, 1.6f, 1.0f);
        else
            g_disc(x + gap * (f32)s, y, r, 1.0f);
}

static APART void cog(f32 x, f32 y, f32 r, int teeth, f32 an, int eyes, int shut)
{
    f32 p[2 * 48];
    int i, m = teeth * 4;
    for (i = 0; i < m; i++) {
        f32 a = an + ((f32)i + (((i & 3) == 0) || ((i & 3) == 3) ? 0.0f : ((i & 3) == 1 ? -0.15f : 0.15f))) / (f32)m, rr = (i & 3) == 1 || (i & 3) == 2 ? r : r * 0.78f;
        p[2 * i] = x + cos_turns(a) * rr;
        p[2 * i + 1] = y + sin_turns(a) * rr;
    }
    g_poly(p, m, 1, 2.2f, 0.95f);
    g_ring(x, y, r * 0.5f, 1.4f, 0.5f);
    if (eyes)
        eyes_lit(x, y - 1.0f, r * 0.19f, r * 0.085f, shut);
}

/* each gadget, on all of the screen. TONE and SNAP move something in every one of them. */
static APART void solid(const f32 *q, int n)      /* nothing behind it shows through */
{
    g_mode(G_PAINT);
    g_fill(q, n, 0.0f);
    g_mode(G_MAX);
}

/* The wall behind a gadget: rays that turn slowly, brighter as it is played, and rings that go out on the beat */
static SMALL void rays(const Vis *vis, f32 cx, f32 cy, f32 a)
{
    int i;
    for (i = 0; i < 9; i++) {
        f32 an = ((f32)i + vis->t * 0.09f) * (1.0f / 9.0f), q[6] = {cx, cy, cx + 260.0f * cos_turns(an), cy + 260.0f * sin_turns(an), cx + 260.0f * cos_turns(an + 0.05f), cy + 260.0f * sin_turns(an + 0.05f)};
        G_POLL();
        g_fill(q, 3, (0.10f + 0.10f * amp_s) * a);
    }
    for (i = 0; i < 3; i++)
        g_ring(cx, cy, 60.0f * ((f32)i + vis->beat), 1.2f, (0.36f - 0.09f * ((f32)i + vis->beat)) * a);
}

static SMALL void scene(const Vis *vis, int algo)
{
    static const uint8_t CRIT[2][8] = {{0x3C, 0x7E, 0xDB, 0xFF, 0xFF, 0x7E, 0x24, 0x66}, {0x3C, 0x7E, 0xDB, 0xFF, 0xFF, 0x7E, 0x66, 0xC3}};
    f32 t = vis->t, tone = vis->k[0], tight = vis->k[1], e = sat(hop);
    int i, j, shut = e > 0.5f || fractf(t * 0.19f) < 0.025f;
    switch (algo) {
    case TICK: {                                 /* a metronome. TONE: where its weight sits; SNAP: how wide it swings */
        f32 an = 0.75f + lerpf(0.115f, 0.06f, tight) * swing, x1 = 120.0f + cos_turns(an) * 168.0f, y1 = 190.0f + sin_turns(an) * 168.0f, u = 0.30f + 0.45f * tone;
        f32 q[8] = {88, 34, 152, 34, 196, 212, 44, 212}, wx = lerpf(x1, 120.0f, u), wy = lerpf(y1, 190.0f, u);
        solid(q, 4);
        g_line(-6.0f, 214.0f, 246.0f, 214.0f, 2.0f, 0.6f);
        g_fillv(q, 4, 34.0f, 0.05f, 212.0f, 0.22f);
        g_poly(q, 4, 1, 3.4f, 0.95f);
        g_line(56.0f, 174.0f, 184.0f, 174.0f, 2.0f, 0.55f);
        for (i = 0; i < 9; i++)                  /* its scale */
            g_line(120.0f - (i & 1 ? 5.0f : 9.0f), 56.0f + 12.0f * (f32)i, 120.0f + (i & 1 ? 5.0f : 9.0f), 56.0f + 12.0f * (f32)i, 1.6f, 0.35f);
        g_line(120.0f, 176.0f, x1, y1, 4.0f, 1.0f);
        g_mode(G_PAINT);
        g_disc(wx, wy, 17.0f + 5.0f * e, 0.0f);
        g_mode(G_MAX);
        g_disc(wx, wy, 14.0f + 5.0f * e, 1.0f);
        eyes_lit(120.0f, 188.0f, 17.0f, 4.6f, shut);
        g_arc(120.0f, 193.0f, 7.0f, 0.05f, 0.45f, 2.4f, 0.9f);
        for (i = 0; i < 3; i++)                  /* what it says */
            g_arc(120.0f, 120.0f, 88.0f + 12.0f * (f32)i, side ? 0.94f : 0.44f, side ? 1.06f : 0.56f, 3.0f, e * (1.0f - 0.25f * (f32)i));
        break;
    }
    case THUD: {                                 /* a weight, on a spring. TONE: how hard its edges; SNAP: how stiff the spring */
        f32 y = 92.0f + 34.0f * clampf(hop, -0.5f, 1.0f) * lerpf(1.2f, 0.7f, tight), w = 1.0f + 0.14f * e, q[8], coil[2 * 13], cw = lerpf(40.0f, 26.0f, tight);
        q[0] = 120.0f - 42.0f * w; q[1] = y - 42.0f; q[2] = 120.0f + 42.0f * w; q[3] = y - 42.0f;
        q[4] = 120.0f + 74.0f * w; q[5] = y + 36.0f; q[6] = 120.0f - 74.0f * w; q[7] = y + 36.0f;
        for (i = 0; i < 13; i++) {
            coil[2 * i] = 120.0f + (i == 0 || i == 12 ? 0.0f : (i & 1 ? cw : -cw));
            coil[2 * i + 1] = lerpf(y + 38.0f, 204.0f, (f32)i / 12.0f);
        }
        g_poly(coil, 13, 0, 3.0f, 0.7f);
        solid(q, 4);
        g_fillv(q, 4, y - 42.0f, 0.34f + 0.5f * e, y + 36.0f, 0.12f + 0.6f * e);
        g_poly(q, 4, 1, 4.0f, 1.0f);
        g_ring(120.0f, y - 53.0f, 10.0f, 4.0f, 0.9f);
        g_line(0.0f, 206.0f, 239.0f, 206.0f, 3.4f, 0.85f);
        if (e > 0.35f)
            art_eyes(120.0f, y - 6.0f, 19.0f, 6.0f, shut ? 1.0f : 0.0f, 0.0f, -1.0f);
        else
            eyes_lit(120.0f, y - 6.0f, 19.0f, 6.0f, shut);
        g_line(120.0f - 9.0f, y + 14.0f, 120.0f + 9.0f, y + 14.0f - 3.0f * tone, 3.0f, e > 0.35f ? 0.0f : 0.9f);
        for (i = 0; i < 4; i++) {                /* the ground gives */
            f32 r = 62.0f + 15.0f * (f32)i, h = (16.0f + 26.0f * tone) * e;
            g_line(120.0f - r, 198.0f - 6.0f * e, 114.0f - r, 194.0f - h, 3.0f, e);
            g_line(120.0f + r, 198.0f - 6.0f * e, 126.0f + r, 194.0f - h, 3.0f, e);
        }
        break;
    }
    case CLANK: {                                /* a wall of cogs: every note a tooth on. TONE turns the lamp behind them up */
        cog(84.0f, 126.0f, 62.0f, 12, turn_, 1, shut);
        cog(177.0f, 78.0f, 43.7f, 8, -turn_ * 1.5f + 0.012f, 1, shut);
        cog(186.0f, 163.0f, 32.0f, 6, turn_ * 3.0f + 0.03f, 0, 0);
        cog(20.0f, 30.0f, 43.7f, 8, -turn_ * 1.5f + 0.03f, 0, 0);
        cog(28.0f, 222.0f, 43.7f, 8, -turn_ * 1.5f + 0.055f, 0, 0);
        cog(100.0f, 20.0f, 25.0f, 5, turn_ * 2.4f, 0, 0);
        g_glow(136.0f, 98.0f, 30.0f + 70.0f * tone, 0.5f * e);
        for (i = 0; i < 12; i++) {               /* sparks where they meet */
            f32 an = art_hash((uint32_t)i + vis->notes * 13u), r = 8.0f + lerpf(80.0f, 34.0f, tight) * (1.0f - e) * (0.4f + 0.6f * art_hash((uint32_t)i + 70u));
            g_line(136.0f + cos_turns(an) * r, 98.0f + sin_turns(an) * r, 136.0f + cos_turns(an) * (r + 13.0f), 98.0f + sin_turns(an) * (r + 13.0f), 2.4f, e);
        }
        break;
    }
    case BLIP: {                                 /* something small, jumping over what comes. TONE: the sky; SNAP: how fast it comes */
        const uint8_t *m = CRIT[hop < 0.1f && fractf(t * 3.0f) < 0.5f];
        f32 u = 9.0f, x0 = 42.0f, y0 = 126.0f - 74.0f * clampf(hop, 0.0f, 1.0f), run = fractf(t * lerpf(0.14f, 0.3f, tight)) * 260.0f;
        for (i = 0; i < 16; i++) {               /* stars */
            f32 s = 3.0f + 3.0f * (f32)(i & 1);
            g_rect(fractf(art_hash((uint32_t)i) - t * 0.02f * (f32)(1 + (i & 1))) * 244.0f - 4.0f, 8.0f + 84.0f * art_hash((uint32_t)i + 40u), s, s, 0.25f + 0.5f * tone);
        }
        for (i = 0; i < 5; i++) {                /* hills, in steps */
            f32 x = fractf((f32)i * 0.2f - t * 0.03f) * 300.0f - 50.0f;
            for (j = 0; j < 4; j++)
                g_rect(x + 9.0f * (f32)j, 189.0f - 9.0f * (f32)(j + 1), 63.0f - 18.0f * (f32)j, 9.0f, 0.16f);
        }
        for (j = 0; j < 8; j++)
            for (i = 0; i < 8; i++)
                if ((m[j] >> i) & 1u)
                    g_rect(x0 + u * (f32)i, y0 + u * (f32)j - 9.0f, u - 1.0f, u - 1.0f, 1.0f);
        for (i = 0; i < 27; i++)
            for (j = 0; j < 2; j++)
                g_rect(9.0f * (f32)i - fractf(t * 1.5f) * 9.0f, 190.0f + 9.0f * (f32)j, 8.0f, 8.0f, j ? 0.35f : 0.8f);
        for (i = 0; i < 2; i++) {
            f32 x = 250.0f - fractf((run + 130.0f * (f32)i) * (1.0f / 260.0f)) * 280.0f;
            if (x > 124.0f || x < 14.0f)
                for (j = 0; j < 3; j++)
                    g_rect(x + (j == 1 ? -5.0f : 0.0f), 181.0f - 9.0f * (f32)j, j == 1 ? 18.0f : 8.0f, 8.0f, 0.7f);
        }
        for (i = 0; i < imin((int)(vis->notes % 9u), 8); i++)     /* what it has won */
            g_rect(136.0f + (f32)i * 12.0f, 10.0f, 8.0f, 8.0f, 0.95f);
        break;
    }
    case DESK: {                                 /* a typewriter. TONE: how black its ribbon */
        f32 car = 30.0f - typed * 6.4f, ink = 0.55f + 0.45f * tone;
        int n = (int)(vis->notes % 40u);
        f32 pg[8] = {68, 8, 172, 8, 172, 92, 68, 92}, body[8] = {38, 104, 202, 104, 228, 210, 12, 210};
        for (i = 0; i < 4; i++) pg[2 * i] += car;
        solid(pg, 4);
        g_fill(pg, 4, 0.13f);
        g_poly(pg, 4, 1, 2.4f, 0.8f);
        for (i = 0; i < n; i++)                  /* what has been typed */
            g_line(80.0f + car + 9.0f * (f32)(i % 10), 78.0f - 15.0f * (f32)((n - 1) / 10 - i / 10), 84.0f + car + 9.0f * (f32)(i % 10), 78.0f - 15.0f * (f32)((n - 1) / 10 - i / 10), 5.0f, ink);
        g_line(40.0f + car * 0.6f, 96.0f, 200.0f + car * 0.6f, 96.0f, 11.0f, 0.9f);
        g_disc(33.0f + car * 0.6f, 96.0f, 9.0f, 0.6f);
        g_disc(207.0f + car * 0.6f, 96.0f, 9.0f, 0.6f);
        solid(body, 4);
        g_fillv(body, 4, 104.0f, 0.08f, 210.0f, 0.24f);
        g_poly(body, 4, 1, 3.4f, 0.95f);
        for (i = 0; i < 15; i++) {               /* its keys: the one you play goes down */
            int hot = i == last_note % 12, row = i / 5;
            f32 dn = hot ? 5.0f * press : 0.0f, kx = 120.0f + ((f32)(i % 5) - 2.0f) * (33.0f + 3.0f * (f32)row), ky = 146.0f + 22.0f * (f32)row + dn;
            g_disc(kx, ky, 8.0f, dn > 1.0f ? 1.0f : 0.25f);
            g_ring(kx, ky, 8.0f, 1.8f, 0.8f);
        }
        g_line(120.0f, 106.0f, 120.0f, 106.0f - 14.0f * press, 4.0f, 1.0f);
        eyes_lit(120.0f, 121.0f, 26.0f, 5.0f, shut);
        break;
    }
    case BOLT: {                                 /* a robot's head. TONE lights its eyes; its mouth is what is heard */
        f32 q[8], sq = 1.0f + 0.05f * clampf(hop, -1.0f, 1.0f), hw = 82.0f * sq, w = 10.0f * sin_turns(t * 0.6f) + 26.0f * clampf(hop, -1.0f, 1.0f);
        q[0] = 120.0f - hw; q[1] = 50.0f; q[2] = 120.0f + hw; q[3] = 50.0f; q[4] = 120.0f + hw; q[5] = 194.0f; q[6] = 120.0f - hw; q[7] = 194.0f;
        solid(q, 4);
        g_fillv(q, 4, 50.0f, 0.28f, 194.0f, 0.08f);
        g_poly(q, 4, 1, 4.0f, 1.0f);
        g_line(120.0f, 48.0f, 120.0f + w, 18.0f, 3.4f, 0.9f);
        g_disc(120.0f + w, 17.0f, 7.0f + 6.0f * e, 1.0f);
        g_rect(92.0f, 196.0f, 56.0f, 12.0f, 0.4f);                               /* its neck, and shoulders */
        g_line(40.0f, 211.0f, 200.0f, 211.0f, 5.0f, 0.85f);
        for (i = -1; i <= 1; i += 2) {
            f32 ex = 120.0f + 36.0f * (f32)i, h = shut ? 6.0f : lerpf(38.0f, 22.0f, tight);
            g_rect(ex - 20.0f, 96.0f - h * 0.5f, 40.0f, h, 0.45f + 0.5f * tone);
            if (!shut) {
                g_mode(G_PAINT);
                g_rect(ex - 7.0f + 9.0f * sin_turns(t * 0.13f), 89.0f, 14.0f, 14.0f, 0.0f);
                g_mode(G_MAX);
            }
            g_rect(120.0f + (hw + 10.0f) * (f32)i - 7.0f, 96.0f, 14.0f, 44.0f, 0.55f + 0.45f * e);
            g_disc(120.0f + (hw - 14.0f) * (f32)i, 64.0f, 3.4f, 0.5f);
            g_disc(120.0f + (hw - 14.0f) * (f32)i, 180.0f, 3.4f, 0.5f);
        }
        for (i = 0; i < 13; i++) {
            f32 h = 3.0f + 19.0f * minf(1.0f, 1.6f * absf(vis->scope[(vis->scope_pos + i * SCOPE_N / 13) & (SCOPE_N - 1)]));
            g_rect(66.0f + 8.4f * (f32)i, 154.0f - h, 6.4f, 2.0f * h, 0.95f);
        }
        break;
    }
    case SNAP: {                                 /* jaws. TONE: how sharp the teeth; SNAP: how hard they shut */
        f32 open = 42.0f * (1.0f - e) + 8.0f * sin_turns(t * 0.23f) * (1.0f - e), tooth = 14.0f + 16.0f * tone, top[2 * 15], bot[2 * 15], up[2 * 5], dn[2 * 5], ey;
        for (i = 0; i < 15; i++) {
            top[2 * i] = bot[2 * i] = 12.0f + 14.0f * (f32)i;
            top[2 * i + 1] = 114.0f - open + (i & 1 ? tooth : 0.0f);
            bot[2 * i + 1] = 114.0f + tooth + open * 0.7f - (i & 1 ? 0.0f : tooth);
        }
        up[0] = 12.0f; up[1] = 114.0f - open; up[2] = 20.0f; up[3] = 72.0f - open * 0.7f; up[4] = 70.0f; up[5] = 52.0f - open * 0.5f; up[6] = 160.0f; up[7] = 72.0f - open * 0.6f; up[8] = 246.0f; up[9] = 78.0f - open * 0.5f;
        dn[0] = 12.0f; dn[1] = 114.0f + open * 0.7f; dn[2] = 26.0f; dn[3] = 168.0f + open * 0.4f; dn[4] = 90.0f; dn[5] = 184.0f + open * 0.4f; dn[6] = 170.0f; dn[7] = 180.0f + open * 0.4f; dn[8] = 246.0f; dn[9] = 176.0f;
        g_poly(up, 5, 0, 3.8f, 0.95f);
        g_poly(dn, 5, 0, 3.8f, 0.95f);
        g_poly(top, 15, 0, 3.4f, 1.0f);
        g_poly(bot, 15, 0, 3.4f, 1.0f);
        ey = 74.0f - open * 0.6f;
        g_ring(66.0f, ey, 15.0f, 3.4f, 1.0f);
        if (shut)
            g_line(56.0f, ey, 76.0f, ey, 3.4f, 1.0f);
        else
            g_disc(70.0f, ey, 6.0f, 1.0f);
        g_disc(24.0f, 88.0f - open * 0.8f, 2.6f, 0.8f);
        for (i = 0; i < 6; i++) {                /* its scales */
            g_arc(118.0f + 22.0f * (f32)i, 82.0f - open * 0.55f, 9.0f, 0.55f, 0.95f, 2.0f, 0.4f);
            g_arc(106.0f + 24.0f * (f32)i, 164.0f + open * 0.4f, 9.0f, 0.05f, 0.45f, 2.0f, 0.4f);
        }
        for (i = 0; i < 9; i++) {                /* the bite */
            f32 an = 0.5f + (f32)i * 0.0625f + 0.25f, r = 24.0f + (30.0f + 50.0f * tight) * (1.0f - e);
            g_line(112.0f + cos_turns(an) * r * 1.5f, 118.0f + sin_turns(an) * r, 112.0f + cos_turns(an) * (r + 14.0f) * 1.5f, 118.0f + sin_turns(an) * (r + 14.0f), 2.6f, e * e * 0.8f);
        }
        break;
    }
    default: {                                   /* a face, most of it a mouth. TONE: how bright its teeth */
        static const uint8_t SHAPE[5][2] = {{58, 46}, {72, 24}, {80, 12}, {38, 42}, {24, 24}};     /* A E I O U */
        int a = (last_note * 3 + 1) % 5, c = (last_note * 2) % 5;
        f32 u = smooth01(lip * 5.0f - 0.25f), op = 0.14f + 0.86f * amp_s, rx = lerpf(66.0f, lerpf((f32)SHAPE[a][0], (f32)SHAPE[c][0], u), op), ry = maxf(3.0f, lerpf((f32)SHAPE[a][1], (f32)SHAPE[c][1], u) * op), my = 142.0f;
        g_ellipse(120.0f, my, rx + 19.0f, ry + 15.0f, 0.0f, 0.5f);
        g_ellipse(120.0f, my, rx + 19.0f, ry + 15.0f, 3.6f, 1.0f);
        g_mode(G_PAINT);
        g_ellipse(120.0f, my, rx, ry, 0.0f, 0.0f);
        g_mode(G_MAX);
        g_ellipse(120.0f, my, rx, ry, 3.0f, 0.9f);
        if (ry > 14.0f) {
            g_ellipse(120.0f, my + ry * 0.62f, rx * 0.5f, ry * 0.26f, 0.0f, 0.7f);     /* its tongue */
            for (i = 0; i < 4; i++)
                g_rect(120.0f + rx * (-0.46f + 0.235f * (f32)i), my - ry * 0.84f, rx * 0.21f, ry * 0.25f, 0.5f + 0.5f * tone);
        }
        for (i = -1; i <= 1; i += 2) {
            f32 ex = 120.0f + 52.0f * (f32)i, ey = 56.0f - 6.0f * e;
            g_ellipse(ex, ey, 25.0f, shut && e < 0.5f ? 2.0f : 21.0f, 3.2f, 0.95f);
            if (!(shut && e < 0.5f))
                g_disc(ex + 7.0f * sin_turns(t * 0.11f), ey + 4.0f, 9.0f + 4.0f * e, 1.0f);
            g_line(ex - 24.0f, 25.0f - 14.0f * e + 4.0f * (f32)i, ex + 24.0f, 25.0f - 14.0f * e - 4.0f * (f32)i, 5.0f, 0.95f);
        }
        break;
    }
    }
}

static SMALL void gadget(const Vis *vis, int algo, f32 x, f32 tilt)
{
    int i, step = P.beat > 0.01f && R.on ? R.step : -1;
    f32 show = sat(vis->k[3] * 6.0f);
    G_POLL();
    g_origin(x, tilt);
    scene(vis, algo);
    if (show > 0.01f)                            /* BEAT: its sixteen steps come up along the bottom: kick, snare, and the hats between */
        for (i = 0; i < 16; i++) {
            f32 dx = 15.0f + 14.0f * (f32)i, y = 226.0f, k = i == step ? 1.0f : 0.45f;
            g_mode(G_PAINT);
            g_disc(dx, y, 8.0f, 0.0f);
            g_mode(G_MAX);
            if ((BEATS[algo][0] >> i) & 1u)
                g_disc(dx, y, i == step ? 7.0f : 5.6f, maxf(k, 0.7f) * show);
            else if ((BEATS[algo][1] >> i) & 1u)
                g_ring(dx, y, i == step ? 6.0f : 4.8f, 2.4f, maxf(k, 0.8f) * show);
            else
                g_disc(dx, y, ((BEATS[algo][2] >> i) & 1u ? 2.8f : 1.4f) + (i == step ? 2.0f : 0.0f), k * show);
        }
    g_origin(0.0f, 0.0f);
}

/* BITS: the picture goes to blocks as the sound does */
static APART void blocks(int q)
{
    int x, y, i, j;
    if (q < 2)
        return;
    for (y = 0; y + q <= FB_H; y += q)
        for (x = 0; x + q <= FB_W; x += q) {
            int m = 0;
            for (j = 0; j < q; j++)
                for (i = 0; i < q; i++)
                    m += g_fb[(y + j) * FB_W + x + i];
            m = imin(255, m * 2 / (q * q));
            for (j = 0; j < q; j++)
                for (i = 0; i < q; i++)
                    g_fb[(y + j) * FB_W + x + i] = (uint8_t)(i == q - 1 || j == q - 1 ? m >> 1 : m);
        }
}

static SMALL void pocket_draw(const Vis *vis)
{
    f32 dt = vis->dt, mt = smooth01(vis->algo_t);
    int algo = vis->algo & 7, prev = vis->algo_prev & 7, i, dir;

    if (vis->fresh) {
        hop = hopv = turnv = amp_s = press = lip = cheer = fastn = 0.0f;
        for (i = 0; i < NBIT; i++) bit[i].life = 0.0f;
        seen_n = vis->notes;
        seen_h = vis->hand;
        last_note = 60;
    }
    if (vis->notes != seen_n) {
        seen_n = vis->notes;
        last_note = (int)(vis->last_pitch + 0.5f);
        hopv += algo == BLIP || algo == THUD ? 26.0f : 20.0f;
        hop = maxf(hop, 0.55f);
        turnv += 0.55f;
        press = 1.0f;
        lip = 0.0f;
        typed = (f32)(vis->notes % 10u);
        side ^= 1;
    }
    if (vis->hand != seen_h) {                   /* (hidden) played fast enough for long enough, it cheers */
        fastn += 1.0f;                           /* (a chord is one) */
        seen_h = vis->hand;
        if (fastn > 13.0f && egg_hatch(EGG_CHEER, CUE_CHEER))
            cheer = 1.0f;
    }
    fastn -= fastn * minf(1.0f, dt * 0.8f);
    spring_z(&hop, &hopv, 0.0f, algo == BLIP ? 9.0f : 15.0f, algo == BLIP ? 1.0f : 0.35f, dt);
    turnv -= turnv * minf(1.0f, dt * 7.0f);
    turn_ = fractf((turn_ + dt * (turnv + 0.02f)) * 0.5f) * 2.0f;
    press = maxf(0.0f, press - dt * 7.0f);
    lip += dt;
    amp_s += (minf(1.0f, vis->level * 5.0f) - amp_s) * minf(1.0f, dt * 18.0f);
    if (vis->beat < was_beat - 0.3f)
        side ^= 2;
    was_beat = vis->beat;
    swing += ((side & 2 ? 1.0f : -1.0f) * cos_turns(vis->beat * 0.5f) - swing) * minf(1.0f, dt * 20.0f);

    dir = algo >= prev ? 1 : -1;                 /* along the shelf, the way the encoder went */
    {
        const f32 wall = 1.0f - art_on(vis, BLIP);
        if (wall > 0.01f)
            rays(vis, 120.0f, 112.0f, wall);
    }
    if (mt < 1.0f && prev != algo)
        gadget(vis, prev, -(f32)dir * 240.0f * mt, 0.0f);
    gadget(vis, algo, prev == algo ? 0.0f : (f32)dir * 240.0f * (1.0f - mt), 0.0f);
    if (mt >= 0.999f && vis->k[2] > 0.15f)
        blocks(2 + (int)((vis->k[2] - 0.15f) * 9.0f));

    if (cheer > 0.0f) {
        cheer = maxf(0.0f, cheer - dt * 0.6f);
        for (i = 0; i < 2; i++) {
            bit[next_bit].x = 20.0f + 200.0f * rng_f(vis->rng);
            bit[next_bit].y = 236.0f;
            bit[next_bit].vx = 60.0f * rng_s(vis->rng);
            bit[next_bit].vy = -260.0f - 160.0f * rng_f(vis->rng);
            bit[next_bit].life = 1.0f;
            next_bit = (next_bit + 1) % NBIT;
        }
    }
    for (i = 0; i < NBIT; i++)
        if (bit[i].life > 0.0f) {
            bit[i].vy += 380.0f * dt;
            bit[i].x += bit[i].vx * dt;
            bit[i].y += bit[i].vy * dt;
            bit[i].life -= dt * 0.6f;
            g_rect(bit[i].x, bit[i].y, 5.0f, 5.0f, sat(bit[i].life * 2.0f));
        }
}

const InstDef inst_pocket = {
    "POCKET",
    {255, 120, 190},
    {"TONE", "SNAP", "BITS", "BEAT"},
    {"TICK", "THUD", "CLANK", "BLIP", "DESK", "BOLT", "SNAP", "YAP"},
    {{50, 30, 12, 0}, 0, {0, 55, 90, 42}, {0, 55, 0, 0}, {0, 3, 8, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.5f,
    pocket_block, pocket_note, pocket_render, pocket_post, pocket_draw,
};
