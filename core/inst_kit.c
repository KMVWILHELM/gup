/* KIT: drums. A real kit, electronic ones, hands, an orchestra's back row and what was lying about, all of
 * them single hits (kit_data.c, docs/SAMPLES.md), one on every note of the octave; the octave you play it
 * in tunes it. The screen is the twelve things themselves, set out as each kit is, with a pair of sticks.
 *
 *   C kick  C# rim  D snare  D# clap  E low tom  F mid tom  F# hat  G high tom
 *   G# shaker  A bell  A# open hat  B crash
 *
 *   K1 TUNE    every hit up or down                       the drums shrink or grow
 *   K2 DECAY   how long they ring                         how far their rings go
 *   K3 LOOSE   each hit a little off its pitch and side   the drums tilt and wander
 *   K4 CRUSH   fewer bits, and harder                     the rings turn to blocks
 */
#include "internal.h"
#include "dsp.h"
#include "kit_data.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { KICK, RIM, SNARE, CLAP, TOML, TOMM, HAT, TOMH, SHAKE, COW, OHAT, CRASH, NDRUM };
enum { STUDIO, BOOM, HOUSE, HANDS, HALL, SHOP, TAPE, CRATE };

/* The electronic kicks and toms, and the weight under the recorded ones: a sine that drops, made as it plays,
 * so there is none of a recording's noise in its low end. */
typedef struct Body {
    f32 hz, a1, t1, a2, t2;                      /* where it lands, and two drops to it: how far above, how fast */
    f32 hold, tau;                               /* seconds at full, and to die away in */
    f32 drive, click, level;
} Body;
enum { B_NONE, B_HOUSE, B_BOOM, B_CRATE, B_UNDER, B_TOM, B_ROUND, B_N };
static const Body BODIES[B_N] = {
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* HOUSE */ {51.0f, 5.0f, 0.008f, 1.6f, 0.036f, 0.045f, 0.105f, 2.2f, 0.55f, 1.0f},
    /* BOOM  */ {47.0f, 3.2f, 0.010f, 0.4f, 0.050f, 0.060f, 0.420f, 1.5f, 0.12f, 1.0f},
    /* CRATE */ {56.0f, 2.2f, 0.014f, 0.6f, 0.045f, 0.030f, 0.085f, 2.6f, 0.0f, 0.75f},
    /* UNDER */ {60.0f, 1.2f, 0.015f, 0.2f, 0.050f, 0.020f, 0.110f, 1.2f, 0.0f, 0.5f},
    /* TOM   */ {104.0f, 1.8f, 0.010f, 0.6f, 0.060f, 0.015f, 0.130f, 1.6f, 0.25f, 0.85f},
    /* ROUND */ {98.0f, 0.8f, 0.012f, 0.35f, 0.080f, 0.015f, 0.180f, 1.2f, 0.06f, 0.85f},
};
#define NO VZ_N                                  /* no recording, only the body */

typedef struct Slot {
    uint8_t zone;
    int8_t semis5;                               /* fifths of a semitone */
    uint8_t level, dec;                          /* percent */
    uint8_t body;
} Slot;

#define NKIT 7                                   /* (TAPE is STUDIO slowed down) */
static const Slot KITS[NKIT][NDRUM] = {
    {   /* STUDIO */
        {VZ_KICK, 0, 110, 100, B_UNDER}, {VZ_CROSS, 0, 85, 100, 0}, {VZ_SNAP, 0, 100, 110, 0}, {VZ_CLAP, 0, 85, 100, 0},
        {VZ_TOM, 0, 100, 100, 0}, {VZ_RACK, -20, 95, 110, 0}, {VZ_HAT, 0, 65, 45, 0}, {VZ_RACK, 0, 95, 100, 0},
        {VZ_SHAKER, 0, 65, 8, 0}, {VZ_COWBELL, 0, 65, 100, 0}, {VZ_OPEN, 0, 115, 120, 0}, {VZ_CYMBAL, 0, 85, 110, 0},
    },
    {   /* BOOM: long and round */
        {NO, 0, 115, 100, B_BOOM}, {VZ_CLAVE, 0, 65, 100, 0}, {VZ_CRACK, 0, 115, 100, 0}, {VZ_BURST, 0, 150, 100, 0},
        {NO, -25, 90, 130, B_ROUND}, {NO, 0, 88, 115, B_ROUND}, {VZ_TICK, 0, 60, 100, 0}, {NO, 25, 85, 100, B_ROUND},
        {VZ_CABASA, 0, 60, 100, 0}, {VZ_BLOCK, 0, 65, 100, 0}, {VZ_SIZZLE, 0, 90, 130, 0}, {VZ_SIZZLE, -20, 110, 250, 0},
    },
    {   /* HOUSE: four on the floor */
        {NO, 0, 120, 100, B_HOUSE}, {VZ_RIMSHOT, 0, 165, 100, 0}, {VZ_NINE, 0, 180, 100, 0}, {VZ_BURST, 0, 230, 100, 0},
        {NO, -15, 120, 100, B_TOM}, {NO, 10, 118, 100, B_TOM}, {VZ_CRISP, 0, 105, 60, 0}, {NO, 35, 115, 100, B_TOM},
        {VZ_SHAKER, 10, 110, 7, 0}, {VZ_BLOCK, 10, 80, 90, 0}, {VZ_AIR, 0, 135, 65, 0}, {VZ_CYMBAL, 10, 140, 100, 0},
    },
    {   /* HANDS: congas, bongos, a cajon, and what is shaken and clapped */
        {VZ_CAJON, -20, 110, 140, B_UNDER}, {VZ_CLAVE, 0, 80, 100, 0}, {VZ_QUINTO, 0, 95, 100, 0}, {VZ_CLAP, 0, 90, 100, 0},
        {VZ_TUMBA, -10, 100, 100, 0}, {VZ_TUMBA, 15, 95, 100, 0}, {VZ_CABASA, 0, 75, 100, 0}, {VZ_BONGO, 0, 95, 100, 0},
        {VZ_SHAKER, 0, 70, 8, 0}, {VZ_COWBELL, 0, 70, 100, 0}, {VZ_TAMB, 0, 80, 100, 0}, {VZ_TAMB, -15, 85, 180, 0},
    },
    {   /* HALL: the back row of an orchestra */
        {VZ_BASSDRUM, 0, 110, 100, 0}, {VZ_STICK, 0, 85, 100, 0}, {VZ_SNARE, 0, 95, 100, 0}, {VZ_SLAP, 0, 75, 100, 0},
        {VZ_TIMP, -25, 95, 100, 0}, {VZ_TIMP, 0, 95, 100, 0}, {VZ_TRIANGLE, 0, 60, 12, 0}, {VZ_TIMP, 25, 95, 100, 0},
        {VZ_WOODBLOCK, 0, 80, 100, 0}, {VZ_TRIANGLE, -20, 65, 60, 0}, {VZ_TRIANGLE, 0, 65, 100, 0}, {VZ_CYMBAL, -20, 100, 160, 0},
    },
    {   /* SHOP: what was lying about */
        {VZ_CAJON, -60, 110, 140, B_UNDER}, {VZ_WOODBLOCK, -25, 85, 100, 0}, {VZ_BRAKE, 0, 85, 55, 0}, {VZ_SLAP, -20, 80, 100, 0},
        {VZ_BRAKE, -60, 90, 100, 0}, {VZ_ANVIL, -60, 80, 100, 0}, {VZ_HAT, 0, 65, 30, 0}, {VZ_ANVIL, -25, 80, 100, 0},
        {VZ_CABASA, -35, 75, 100, 0}, {VZ_COWBELL, -20, 70, 50, 0}, {VZ_ANVIL, 15, 70, 130, 0}, {VZ_BRAKE, 35, 80, 220, 0},
    },
    {   /* CRATE: off old records, through an old sampler */
        {VZ_KICK, -8, 118, 75, B_CRATE}, {VZ_STICK, -15, 90, 100, 0}, {VZ_DUSTY, -8, 135, 100, 0}, {VZ_CLAP, -12, 125, 100, 0},
        {VZ_TOM, -10, 98, 70, 0}, {VZ_RACK, -15, 95, 70, 0}, {VZ_HAT, -10, 72, 32, 0}, {VZ_RACK, 10, 92, 70, 0},
        {VZ_TAMB, 5, 65, 40, 0}, {VZ_COWBELL, -15, 65, 80, 0}, {VZ_OPEN, -10, 140, 55, 0}, {VZ_CYMBAL, -10, 115, 70, 0},
    },
};
static const uint8_t KIT_OF[8] = {0, 1, 2, 3, 4, 5, 0, 6};

static struct { int algo; f32 tune, dec, loose, crush, wow; } K;

static void kit_block(const Blk *b)
{
    K.algo = b->algo & 7;
    K.tune = (b->k[0] - 0.5f) * 24.0f;
    K.dec = exp2fx((b->k[1] - 0.5f) * 5.0f);
    K.loose = b->k[2];
    K.crush = b->k[3];
    K.wow = tsin(b->time * 0.7f) + 0.5f * tsin(b->time * 2.3f);
}

static void kit_note(Voice *v, const Blk *b)
{
    int type = v->note % 12, i;
    const Slot *sl = &KITS[KIT_OF[K.algo]][type];
    (void)b;
    if (type == HAT || type == OHAT)             /* the pedal: a new hat shuts the open one */
        for (i = 0; i < NVOICE; i++) {
            Voice *o = &voices[i];
            if (o != v && o->stage && o->note % 12 == OHAT && PART_SOME(o->part) && insts[PART_INST(o->part)] == &inst_kit)
                o->s[7] = 0.0f;
        }
    v->q[0] = 0;                                 /* the next stored sample */
    v->q[1] = 0;                                 /* the decoder: its value (a signed number in here) */
    v->q[2] = sl->zone < VZ_N ? kit_zones[sl->zone].idx0 : 0u;   /* and its step */
    v->q[3] = sl->zone;
    v->u[1] = 0;                                 /* how far between two stored samples, in 1/65536 */
    for (i = 0; i < 12; i++)                     /* 0..3 the last four decoded, 8, 9 CRUSH's, 11 TAPE's dullness */
        v->s[i] = 0.0f;
    v->s[4] = 1.0f;                              /* its dying away */
    v->u[2] = sl->body;                          /* what is made as it plays: its phase, the two drops, its level, the click */
    v->u[0] = 0x2545F491u + v->serial * 7919u;
    v->ph[0] = 0.0f;
    v->ph[1] = v->ph[2] = v->ph[3] = v->ph[4] = 1.0f;
    v->ph[5] = 0.0f;
    v->s[5] = (f32)sl->semis5 * 0.2f + (v->r1 - 0.5f) * 5.0f * K.loose * K.loose;
    v->s[6] = (f32)sl->level * 0.01f * (1.0f - 0.4f * K.loose * v->r2);
    v->s[7] = (f32)sl->dec * 0.01f;
    v->pan = type == KICK || type == SNARE ? 0.0f : clampf(((f32)type - 5.5f) * (0.06f + 0.14f * K.loose), -0.85f, 0.85f);
}

static void kit_render(Voice *v, const Blk *b, f32 *out, int n)
{
    int none = v->q[3] >= VZ_N;                  /* no recording under this one */
    const KitZone *z = &kit_zones[none ? 0 : v->q[3]];
    const Body *bd = &BODIES[v->u[2] < B_N ? v->u[2] : 0];
    const uint8_t *d = kit_data + z->off;
    int type = v->note % 12, i;
    f32 oct = ((f32)v->note - 60.0f - (f32)type) * (1.0f / 12.0f);
    f32 semis = v->s[5] + K.tune + oct * 5.0f + b->bend
              + (K.algo == TAPE ? -9.0f + 0.3f * K.wow * (1.0f + 2.0f * K.loose) : 0.0f);
    f32 ratio = exp2fx(clampf(semis * (1.0f / 12.0f), -4.0f, 3.0f));
    uint32_t inc = (uint32_t)(ratio * (f32)z->rate * b->isr * 65536.0f), frac = v->u[1] & 0xFFFFu, idx = v->q[0];
    uint32_t len = z->len, loop = z->loop;
    int32_t pred = (int32_t)v->q[1];
    uint32_t step = v->q[2] > 88u ? 88u : v->q[2];
    f32 dec = K.dec * v->s[7] * (K.algo == TAPE ? 1.5f : 1.0f);
    f32 kd = 1.0f - onepole_k(maxf(z->tau * dec, 0.004f), b->sr), env = v->s[4];
    f32 a = v->s[0], bb = v->s[1], c = v->s[2], e = v->s[3], gain = z->gain * v->s[6];
    f32 drive = 1.0f + 4.0f * K.crush, dull = v->s[11], kdull = K.algo == TAPE ? 0.24f : (K.algo == CRATE ? 0.72f : 1.0f), held = v->s[8], hold = v->s[9];
    f32 rate = K.crush < 0.02f ? 1.0f : lerpf(0.7f, 0.07f, sqrtfx(K.crush)), bits = lerpf(512.0f, 9.0f, sqrtfx(K.crush));
    f32 made[CTRL];
    if (n > CTRL) n = CTRL;
    for (i = 0; i < n; i++)
        made[i] = 0.0f;
    if (bd->hz > 0.0f && v->ph[3] > 0.0005f) {
        f32 ph = v->ph[0], d1 = v->ph[1], d2 = v->ph[2], amp = v->ph[3], ck = v->ph[4], lp = v->ph[5], w = bd->hz * ratio * b->isr;
        f32 k1 = 1.0f - onepole_k(bd->t1, b->sr), k2 = 1.0f - onepole_k(bd->t2, b->sr), kc = 1.0f - onepole_k(0.0022f, b->sr);
        f32 ka = v->age < bd->hold * minf(dec, 1.5f) ? 1.0f : 1.0f - onepole_k(maxf(bd->tau * dec, 0.004f), b->sr);
        f32 norm = bd->level * v->s[6] * 0.8f / softclip(bd->drive);
        uint32_t rng = v->u[0];
        for (i = 0; i < n; i++) {
            f32 x = softclip(tsin(ph) * bd->drive) * norm * amp;
            ph += w * (1.0f + bd->a1 * d1 + bd->a2 * d2);
            if (ph >= 1.0f) ph -= 1.0f;
            d1 *= k1;
            d2 *= k2;
            amp *= ka;
            rng = rng * 1664525u + 1013904223u;
            lp += 0.45f * ((f32)(int32_t)rng * (1.0f / 2147483648.0f) - lp);
            made[i] = x + lp * ck * bd->click * v->s[6] * 0.9f;     /* the beater */
            ck *= kc;
        }
        v->ph[0] = ph; v->ph[1] = d1; v->ph[2] = d2; v->ph[3] = amp; v->ph[4] = ck; v->ph[5] = lp;
        v->u[0] = rng;
    }
    if (K.algo == CRATE) {                       /* an old sampler: 26 kHz, 12 bits */
        rate = minf(rate, 26040.0f * b->isr);
        bits = minf(bits, 900.0f);
        drive += 0.8f;
    }
    if (inc > (6u << 16))
        inc = 6u << 16;
    if (pred > 32767 || pred < -32768)
        pred = 0;
    for (i = 0; i < n; i++) {
        f32 t, x;
        frac += inc;
        while (frac >= 65536u && !none) {        /* take up the next stored sample (six at most) */
            frac -= 65536u;
            a = bb;
            bb = c;
            c = e;
            if (idx >= len && loop < len) {      /* a ringing hit goes round, the decoder as it was there */
                idx = loop;
                pred = z->lpred;
                step = z->lidx > 88u ? 88u : z->lidx;
            }
            if (idx < len) {
                uint32_t nib = (d[idx >> 1] >> ((idx & 1u) << 2)) & 15u, sz = kit_steps[step];
                int32_t q = (int32_t)(sz >> 3);
                if (nib & 4u) q += (int32_t)sz;
                if (nib & 2u) q += (int32_t)(sz >> 1);
                if (nib & 1u) q += (int32_t)(sz >> 2);
                pred = iclamp(nib & 8u ? pred - q : pred + q, -32768, 32767);
                step = (uint32_t)iclamp((int32_t)step + ((nib & 4u) ? (int32_t)((nib & 3u) * 2u + 2u) : -1), 0, 88);
                idx++;
                e = (f32)pred * (1.0f / 32768.0f);
            } else
                e = 0.0f;
        }
        t = (f32)frac * (1.0f / 65536.0f);
        x = bb + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * bb + 4.0f * c - e + t * (3.0f * (bb - c) + e - a)));
        x = none ? made[i] : x * env * gain + made[i];
        env *= kd;
        if (rate < 1.0f) {                       /* CRUSH: fewer samples, in fewer steps */
            hold += rate;
            if (hold >= 1.0f) {
                hold -= 1.0f;
                held = (f32)ifloor(x * bits + 0.5f) / bits;
            }
            x = held;
        }
        dull += kdull * (x - dull);              /* TAPE: the top is gone */
        out[i] = softclip(dull * drive) * (1.0f / (0.6f + 0.4f * drive));
    }
    v->u[1] = frac; v->q[0] = idx; v->q[1] = (uint32_t)pred; v->q[2] = step;
    v->s[0] = a; v->s[1] = bb; v->s[2] = c; v->s[3] = e; v->s[4] = env; v->s[8] = held; v->s[9] = hold; v->s[11] = dull;
}

/* ---- picture ---------------------------------------------------------------------------- */
#define NWAVE 10
#define NCHIP 24
static struct { f32 amp, dip, dv, x, y, rx, ry, dp; } D[NDRUM];
static struct { f32 x, y, r, t; } W[NWAVE];
static struct { f32 x, y, vx, vy, life; } chip[NCHIP];
static struct { f32 x, y, vx, vy, lift, lv; int at; } S[2];
static uint32_t seen[NVOICE];
static int turn, next_wave, next_chip;
static f32 dig;

/* where each kit has its twelve: x, y, half its width, half its height, how deep its shell is */
static const uint8_t PLACE[8][NDRUM][5] = {
    /* STUDIO: as a drummer has it */
    {{120,168,44,40,6}, {58,160,8,3,0}, {58,176,27,10,18}, {24,128,9,9,0}, {190,176,28,11,26}, {92,98,22,9,18}, {26,96,24,5,0}, {146,98,20,8,16}, {218,130,8,9,0}, {120,66,9,6,6}, {48,48,26,6,0}, {194,54,32,7,0}},
    /* BOOM: four by three, round pads */
    {{39,196,23,23,0}, {93,196,18,18,0}, {147,196,23,23,0}, {201,196,18,18,0}, {39,136,21,21,0}, {93,136,21,21,0}, {147,136,16,16,0}, {201,136,21,21,0}, {39,76,16,16,0}, {93,76,16,16,0}, {147,76,19,19,0}, {201,76,23,23,0}},
    /* HOUSE: on a record, all round the kick */
    {{120,120,38,38,0}, {120,40,14,14,0}, {165,52,19,19,0}, {197,85,15,15,0}, {205,130,19,19,0}, {186,173,19,19,0}, {146,203,14,14,0}, {98,205,19,19,0}, {57,177,14,14,0}, {35,136,14,14,0}, {42,90,17,17,0}, {74,54,20,20,0}},
    /* HANDS: tall ones, and a box to sit on */
    {{120,150,27,12,58}, {212,58,12,4,0}, {74,120,20,8,74}, {120,40,13,13,0}, {30,128,24,9,82}, {166,120,20,8,74}, {30,48,13,11,8}, {210,132,22,9,64}, {72,46,10,12,0}, {212,86,10,7,8}, {166,46,19,19,0}, {120,94,22,22,0}},
    /* HALL: a half circle, the kettles in front */
    {{120,74,38,38,0}, {30,86,10,5,0}, {38,116,21,8,14}, {212,84,12,5,0}, {46,178,36,12,28}, {120,186,38,13,30}, {66,38,10,10,0}, {194,178,36,12,28}, {200,116,12,6,8}, {24,38,8,8,0}, {174,36,12,12,0}, {216,48,20,6,0}},
    /* SHOP: a heap */
    {{114,166,40,15,44}, {48,204,18,7,6}, {52,126,28,28,0}, {200,206,20,6,0}, {188,148,30,30,0}, {112,108,24,9,14}, {34,66,17,6,0}, {156,96,19,8,12}, {216,98,11,14,0}, {84,72,13,9,12}, {142,50,16,7,8}, {198,46,26,26,0}},
    /* TAPE: six to a reel (turned as it is drawn) */
    {{66,120,16,16,0}, {66,120,9,9,0}, {66,120,14,14,0}, {66,120,9,9,0}, {66,120,13,13,0}, {66,120,12,12,0}, {174,120,9,9,0}, {174,120,12,12,0}, {174,120,9,9,0}, {174,120,10,10,0}, {174,120,11,11,0}, {174,120,14,14,0}},
    /* CRATE: four by three, square pads under your fingers */
    {{39,207,25,23,0}, {93,207,25,23,0}, {147,207,25,23,0}, {201,207,25,23,0}, {39,157,25,23,0}, {93,157,25,23,0}, {147,157,25,23,0}, {201,157,25,23,0}, {39,107,25,23,0}, {93,107,25,23,0}, {147,107,25,23,0}, {201,107,25,23,0}},
};

static void place(int algo, int i, f32 t, f32 *p)
{
    int j;
    for (j = 0; j < 5; j++)
        p[j] = (f32)PLACE[algo][i][j];
    if (algo == TAPE) {
        f32 an = (f32)(i % 6) / 6.0f + t * 0.09f;
        p[0] += cos_turns(an) * 33.0f;
        p[1] += sin_turns(an) * 33.0f - 10.0f;
    }
}

/* A ring that goes out, or with CRUSH a square one */
static APART void wave(f32 x, f32 y, f32 rx, f32 ry, f32 w, f32 a, int block)
{
    if (block) {
        f32 q[8];
        q[0] = x - rx; q[1] = y - ry; q[2] = x + rx; q[3] = y - ry; q[4] = x + rx; q[5] = y + ry; q[6] = x - rx; q[7] = y + ry;
        g_poly(q, 4, 1, w, a);
    } else
        art_oval(x, y, rx, ry, w, a);
}

static SMALL void kit_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, tune = vis->k[0], decay = vis->k[1], loose = vis->k[2], crush = vis->k[3], mt = smooth01(vis->algo_t), a;
    int algo = vis->algo & 7, prev = vis->algo_prev & 7, i, j;
    f32 scale = 1.14f - 0.28f * tune, sq = art_on(vis, CRATE);
    static const uint8_t ORDER[NDRUM] = {KICK, OHAT, CRASH, COW, TOMM, TOMH, HAT, SHAKE, CLAP, SNARE, TOML, RIM};     /* back to front */

    if (vis->fresh) {
        for (i = 0; i < NDRUM; i++) D[i].amp = D[i].dip = D[i].dv = 0.0f;
        for (i = 0; i < NWAVE; i++) W[i].t = 1.0f;
        for (i = 0; i < NCHIP; i++) chip[i].life = 0.0f;
        for (i = 0; i < NVOICE; i++) seen[i] = vis->v[i].serial;
        for (i = 0; i < 2; i++) { S[i].x = 60.0f + 120.0f * (f32)i; S[i].y = 280.0f; S[i].lift = 1.0f; S[i].at = i ? TOMH : SNARE; }
    }
    for (i = 0; i < NDRUM; i++) {
        f32 p[5], q[5], wob = loose * loose;
        place(algo, i, t, p);
        place(prev, i, t, q);
        for (j = 0; j < 5; j++)
            p[j] = lerpf(q[j], p[j], mt);
        D[i].x = p[0] + wob * 9.0f * sin_turns(t * 0.31f + art_hash((uint32_t)i) * 7.0f);
        D[i].y = p[1] + wob * 7.0f * sin_turns(t * 0.27f + art_hash((uint32_t)i + 20u) * 7.0f);
        D[i].rx = p[2] * scale;
        D[i].ry = p[3] * scale;
        D[i].dp = p[4] * scale;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != seen[i]) {       /* struck */
            int s = art_pc((f32)vis->v[i].note), n = 2 + (int)(crush * 6.0f);
            seen[i] = vis->v[i].serial;
            D[s].amp = 1.0f;
            D[s].dv += 70.0f;
            turn ^= 1;
            S[turn].at = s;
            S[turn].lift = 0.0f;
            S[turn].lv = 14.0f;
            W[next_wave].x = D[s].x;
            W[next_wave].y = D[s].y;
            W[next_wave].r = D[s].ry / maxf(D[s].rx, 1.0f);
            W[next_wave].t = 0.0f;
            next_wave = (next_wave + 1) % NWAVE;
            while (n--) {
                f32 an = rng_f(vis->rng), sp = 50.0f + 90.0f * rng_f(vis->rng);
                chip[next_chip].x = D[s].x;
                chip[next_chip].y = D[s].y;
                chip[next_chip].vx = cos_turns(an) * sp;
                chip[next_chip].vy = sin_turns(an) * sp - 60.0f;
                chip[next_chip].life = 1.0f;
                next_chip = (next_chip + 1) % NCHIP;
            }
        }

    if (egg_t[EGG_TADA] >= 0.0f && egg_t[EGG_TADA] < 1.8f)       /* (hidden: every drum there is, and it throws confetti) */
        for (i = 0; i < 2; i++) {
            chip[next_chip].x = 240.0f * rng_f(vis->rng);
            chip[next_chip].y = 170.0f * rng_f(vis->rng);
            chip[next_chip].vx = 60.0f * rng_s(vis->rng);
            chip[next_chip].vy = -20.0f;
            chip[next_chip].life = 1.6f;
            next_chip = (next_chip + 1) % NCHIP;
            S[i].lift = maxf(S[i].lift, 2.4f);
            D[(int)(egg_t[EGG_TADA] * 14.0f) % NDRUM].amp = 1.0f;
        }

    for (i = 0; i < NWAVE; i++)                  /* behind them: rings, or blocks */
        if (W[i].t < 1.0f) {
            f32 u = W[i].t, r = 12.0f + (50.0f + 130.0f * decay) * ease_out(u), q = crush > 0.05f ? 12.0f * crush : 0.0f;
            if (q > 0.5f)
                r = (f32)ifloor(r / q) * q + q;
            for (j = 0; j < 2; j++)
                if (r > 14.0f * (f32)(j + 1))
                    wave(W[i].x, W[i].y, r - 14.0f * (f32)j, (r - 14.0f * (f32)j) * lerpf(W[i].r, 1.0f, 0.35f), 1.3f, (0.6f - 0.17f * (f32)j) * (1.0f - u) * (1.0f - u), crush > 0.3f);
            W[i].t = u + dt / (0.4f + 0.8f * decay);
        }
    a = art_on(vis, STUDIO) + art_on(vis, HANDS) + art_on(vis, HALL) + art_on(vis, SHOP);
    if (a > 0.01f) {                             /* a stage: lights from above that come up with the sound, boards, a rug */
        f32 lev = sat(vis->level * 2.5f);
        for (i = 0; i < 4; i++) {
            f32 x = 24.0f + 64.0f * (f32)i, sw = 26.0f * sin_turns(t * 0.05f + 0.29f * (f32)i);
            g_beam(x, -8.0f, 120.0f + (x - 120.0f) * 0.55f + sw, 190.0f, 6.0f, 66.0f, (0.20f + 0.30f * lev) * a, 0.0f, 1.0f);
            g_line(x - 5.0f, 1.0f, x + 5.0f, 1.0f, 5.0f, 0.8f * a);
        }
        g_line(-6.0f, 152.0f, 246.0f, 152.0f, 1.2f, 0.35f * a);
        for (i = -5; i <= 5; i++)
            g_line(120.0f + 19.0f * (f32)i, 152.0f, 120.0f + 46.0f * (f32)i, 246.0f, 1.0f, 0.17f * a);
        for (i = 0; i < 3; i++)
            art_oval(120.0f, 206.0f, 126.0f - 9.0f * (f32)i, 34.0f - 4.0f * (f32)i, 1.2f, (0.36f - 0.08f * (f32)i) * a);
    }
    a = art_on(vis, TAPE);                       /* the two reels, and the tape between them */
    if (a > 0.01f) {
        for (i = 0; i < 2; i++) {
            f32 x = 66.0f + 108.0f * (f32)i;
            g_ring(x, 110.0f, 53.0f, 2.4f, 0.7f * a);
            g_ring(x, 110.0f, 9.0f, 3.0f, 0.8f * a);
            for (j = 0; j < 3; j++) {
                f32 an = t * 0.09f + (f32)j / 3.0f + 1.0f / 12.0f;
                g_line(x + cos_turns(an) * 9.0f, 110.0f + sin_turns(an) * 9.0f, x + cos_turns(an) * 52.0f, 110.0f + sin_turns(an) * 52.0f, 1.6f, 0.4f * a);
            }
        }
        g_line(14.0f, 118.0f, 40.0f, 206.0f, 1.8f, 0.7f * a);
        g_line(226.0f, 118.0f, 200.0f, 206.0f, 1.8f, 0.7f * a);
        for (i = 0; i < 20; i++) {               /* what goes past the head */
            int k = (vis->scope_pos + i * SCOPE_N / 20) & (SCOPE_N - 1);
            f32 h = 1.5f + 26.0f * minf(absf(vis->scope[k]), 1.0f);
            g_line(44.0f + 8.0f * (f32)i, 206.0f - h, 44.0f + 8.0f * (f32)i, 206.0f + h, 3.0f, 0.9f * a);
        }
    }
    a = art_on(vis, HOUSE);                      /* the record they stand on, and the arm that plays it */
    if (a > 0.01f) {
        f32 an = vis->beat * 0.139f;             /* (33 to the minute, at 120) */
        for (i = 0; i < 5; i++)
            g_ring(120.0f, 120.0f, 116.0f - 11.0f * (f32)i, i ? 1.0f : 2.6f, (i ? 0.22f : 0.8f) * a);
        for (i = 0; i < 2; i++)                  /* the light on its grooves turns with it, near enough */
            for (j = 0; j < 4; j++)
                g_arc(120.0f, 120.0f, 111.0f - 11.0f * (f32)j, fractf(an + 0.5f * (f32)i), fractf(an + 0.5f * (f32)i) + 0.07f, 3.0f, 0.4f * a);
        g_line(226.0f, 16.0f, 214.0f, 66.0f, 4.0f, 0.8f * a);
        g_line(214.0f, 66.0f, 200.0f, 78.0f, 7.0f, 0.95f * a);
        g_disc(227.0f, 14.0f, 9.0f, 0.9f * a);
    }
    a = sq;                                      /* the crate: records on their edges, and it goes through them */
    if (a > 0.01f) {
        dig += (0.5f + 12.0f * absf(sin_turns((f32)vis->notes * 0.137f)) - dig) * minf(1.0f, dt * 9.0f);
        for (i = 0; i < 14; i++) {
            f32 x = 22.0f + 14.5f * (f32)i, lean = (f32)i < dig ? -9.0f : 8.0f, up = absf((f32)i - dig) < 0.8f ? 9.0f : 0.0f;
            g_line(x, 62.0f, x + lean, 20.0f - up, 3.2f, (up > 0.0f ? 1.0f : 0.5f) * a);
        }
        g_mode(G_PAINT);
        g_rect(10.0f, 50.0f, 220.0f, 24.0f, 0.0f);
        g_mode(G_MAX);
        for (i = 0; i < 2; i++)
            g_line(10.0f, 52.0f + 18.0f * (f32)i, 230.0f, 52.0f + 18.0f * (f32)i, 2.4f, 0.8f * a);
        g_line(10.0f, 52.0f, 10.0f, 70.0f, 2.4f, 0.8f * a);
        g_line(230.0f, 52.0f, 230.0f, 70.0f, 2.4f, 0.8f * a);
        g_line(104.0f, 61.0f, 136.0f, 61.0f, 6.0f, 0.55f * a);
    }
    a = art_on(vis, BOOM);                       /* a row of steps over the pads */
    if (a > 0.01f)
        for (i = 0; i < 16; i++)
            g_rect(3.0f + 14.8f * (f32)i, 20.0f, 11.6f, 16.0f, ((int)(vis->beat * 4.0f) == (i & 3) ? 0.9f : (i & 3 ? 0.25f : 0.45f)) * a);
    a = art_on(vis, STUDIO);                     /* stands */
    if (a > 0.01f) {
        g_line(D[HAT].x, D[HAT].y, D[HAT].x, 222.0f, 1.6f, 0.4f * a);
        g_line(D[OHAT].x, D[OHAT].y, 60.0f, 150.0f, 1.6f, 0.35f * a);
        g_line(D[CRASH].x, D[CRASH].y, 206.0f, 160.0f, 1.6f, 0.35f * a);
    }

    for (j = 0; j < NDRUM; j++) {                /* the drums, back to front */
        f32 x, y, rx, ry, dp, e, dip;
        i = ORDER[j];
        x = D[i].x; y = D[i].y; rx = D[i].rx; ry = D[i].ry; dp = D[i].dp;
        spring_z(&D[i].dip, &D[i].dv, 0.0f, 28.0f, 0.2f, dt);
        D[i].amp = maxf(0.0f, D[i].amp - dt * (0.4f + D[i].amp) / (0.12f + 0.7f * decay * decay));
        e = D[i].amp;
        dip = D[i].dip;
        G_POLL();
        if (dp > 1.0f) {                         /* its shell */
            f32 q[8];
            g_mode(G_PAINT);
            g_ellipse(x, y + dp, rx, ry, 0.0f, 0.10f);
            q[0] = x - rx; q[1] = y; q[2] = x + rx; q[3] = y; q[4] = x + rx; q[5] = y + dp; q[6] = x - rx; q[7] = y + dp;
            g_fill(q, 4, 0.0f);
            g_mode(G_MAX);
            g_fillv(q, 4, y, 0.36f + 0.3f * e, y + dp, 0.10f + 0.1f * e);
            {                                    /* its lugs, round the front */
                int k;
                for (k = 1; k < 6; k++) {
                    f32 c = cos_turns((f32)k * 0.0833f), n = sin_turns((f32)k * 0.0833f), d = maxf(dp * 0.62f, 4.0f);
                    g_line(x + c * rx, y + n * ry + 2.0f, x + c * rx, y + n * ry + d, 1.8f, 0.55f);
                }
            }
            g_line(x - rx, y, x - rx, y + dp, 1.8f, 0.8f);
            g_line(x + rx, y, x + rx, y + dp, 1.8f, 0.8f);
            {
                f32 arc[2 * 11];
                int k;
                for (k = 0; k <= 10; k++) {
                    arc[2 * k] = x + cos_turns((f32)k * 0.05f) * rx;
                    arc[2 * k + 1] = y + dp + sin_turns((f32)k * 0.05f) * ry;
                }
                g_poly(arc, 11, 0, 1.8f, 0.8f);
            }
        }
        if (sq > 0.5f) {                         /* a pad, pushed in */
            f32 q[8], w = rx * (1.0f - 0.05f * e), h = ry * (1.0f - 0.05f * e);
            q[0] = x - w; q[1] = y - h; q[2] = x + w; q[3] = y - h; q[4] = x + w; q[5] = y + h; q[6] = x - w; q[7] = y + h;
            g_mode(G_PAINT);
            g_fill(q, 4, 0.10f + 0.9f * e);
            g_mode(G_MAX);
            g_poly(q, 4, 1, 3.0f, 0.7f + 0.3f * e);
        } else {
        g_mode(G_PAINT);                         /* its head, which gives when it is struck */
        g_ellipse(x, y, rx, ry, 0.0f, 0.13f + 0.87f * e);
        g_mode(G_MAX);
        g_ellipse(x, y, rx, ry, dp > 1.0f ? 3.0f : 2.0f, 0.75f + 0.25f * e);
        if (ry < 8.0f && rx > 11.0f)             /* a cymbal: its grooves, and its bell */
            for (i = 1; i < 4; i++)
                g_ellipse(x, y, rx * (1.0f - 0.24f * (f32)i), ry * (1.0f - 0.24f * (f32)i), 1.0f, 0.3f + 0.15f * (f32)i);
        i = ORDER[j];
        }
        if (rx > 11.0f && ry > 11.0f && sq <= 0.5f)
            g_ellipse(x, y, rx * 0.72f + dip, ry * 0.72f + dip, 1.2f, 0.35f + 0.5f * e);
        if (rx > 20.0f) {                        /* a face, on the big ones: on the head if it looks at you, or on the shell. It shuts its eyes. */
            f32 fy = ry > 11.0f ? y - ry * 0.08f : (dp > 12.0f ? y + ry + dp * 0.32f : -99.0f), r = clampf(rx * 0.085f, 1.5f, 3.4f), g = rx * 0.27f;
            if (fy > 0.0f) {
                int s, shut = e > 0.55f || fractf(t * 0.17f + art_hash((uint32_t)i + 9u)) < 0.02f, dark = ry > 11.0f && e > 0.35f;
                g_mode(G_PAINT);
                for (s = -1; s <= 1; s += 2)
                    if (shut)
                        g_line(x + g * (f32)s - r, fy, x + g * (f32)s + r, fy, 1.6f, dark ? 0.0f : 1.0f);
                    else
                        g_disc(x + g * (f32)s, fy, r, dark ? 0.0f : 1.0f);
                if (e > 0.15f)
                    g_ellipse(x, fy + r * 2.6f, r * 0.9f, r * (0.5f + e), 0.0f, dark ? 0.0f : 1.0f);
                g_mode(G_MAX);
            }
        }
    }

    for (i = 0; i < NCHIP; i++)
        if (chip[i].life > 0.0f) {
            f32 s = 1.5f + 4.5f * crush + (egg_t[EGG_TADA] >= 0.0f ? 3.0f : 0.0f);
            chip[i].vy += 260.0f * dt;
            chip[i].x += chip[i].vx * dt;
            chip[i].y += chip[i].vy * dt;
            chip[i].life -= dt * 2.2f;
            g_rect(chip[i].x - s * 0.5f, chip[i].y - s * 0.5f, s, s, sat(chip[i].life * 1.5f));
        }

    for (i = 0; i < 2; i++) {                    /* the sticks */
        f32 s = i ? 1.0f : -1.0f, k = algo == CRATE ? 0.8f : 1.0f, tx, ty;
        const int at = S[i].at;
        spring_z(&S[i].lift, &S[i].lv, 1.0f, 16.0f, 0.55f, dt);
        tx = D[at].x + s * (4.0f + 15.0f * S[i].lift) * k;
        ty = D[at].y - (1.0f + 24.0f * S[i].lift) * k;
        spring(&S[i].x, &S[i].vx, tx, 34.0f, dt);
        spring(&S[i].y, &S[i].vy, ty, 34.0f, dt);
        g_mode(G_PAINT);
        g_line(S[i].x, S[i].y, S[i].x + s * 38.0f * k, S[i].y + 66.0f * k, 7.0f * k + 1.0f, 0.0f);
        g_mode(G_MAX);
        g_beam(S[i].x, S[i].y, S[i].x + s * 38.0f * k, S[i].y + 66.0f * k, 2.6f * k + 0.4f, 4.6f * k + 0.4f, 1.0f, 0.8f, 0.0f);
        g_disc(S[i].x, S[i].y, 3.6f * k, 1.0f);
    }
}

const InstDef inst_kit = {
    "KIT",
    {190, 255, 120},
    {"TUNE", "DECAY", "LOOSE", "CRUSH"},
    {"STUDIO", "BOOM", "HOUSE", "HANDS", "HALL", "SHOP", "TAPE", "CRATE"},
    {{50, 50, 10, 0}, 0, {0, 50, 100, 80}, {0, 55, 0, 0}, {0, 3, 14, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.7f,
    kit_block, kit_note, kit_render, 0, kit_draw,
};
