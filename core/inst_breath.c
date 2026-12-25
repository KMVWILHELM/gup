/* BREATH: things you blow. Each is a recorded note, its start and a stretch that holds, with the air,
 * the lip, the vibrato and the growl put in by hand. The screen is one tube that bends itself into each
 * of them, the notes running down it as light, and the cloud that does the blowing.
 *
 *   K1 AIR      the breath round the note          wisps from the bell
 *   K2 LIP      a slack lip .. a tight, bright one a narrow light .. a wide one
 *   K3 VIB      vibrato, once the note has settled the tube wavers
 *   K4 GROWL    a flutter in the throat            its walls shake
 */
#include "internal.h"
#include "dsp.h"
#include "smp.h"
#include "art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { FLUTE, OCARINA, CLARINET, OBOE, SAX, TRUMPET, MUTED, HORN };

static const struct { uint8_t bank; f32 transpose, level, air, vib; } WA[NALGO] = {
    /* FLUTE    */ {SMP_FLUTE, 12.0f, 1.7f, 1.0f, 5.2f},
    /* OCARINA  */ {SMP_OCARINA, 12.0f, 1.7f, 0.8f, 4.8f},
    /* CLARINET */ {SMP_CLARINET, 0.0f, 1.8f, 0.5f, 4.8f},
    /* OBOE     */ {SMP_OBOE, 0.0f, 1.7f, 0.4f, 5.5f},
    /* SAX      */ {SMP_SAX, 0.0f, 1.8f, 0.7f, 5.0f},
    /* TRUMPET  */ {SMP_TRUMPET, 0.0f, 1.7f, 0.4f, 5.4f},
    /* MUTED    */ {SMP_MUTED, 0.0f, 1.8f, 0.5f, 5.0f},
    /* HORN     */ {SMP_HORN, -12.0f, 1.9f, 0.5f, 4.4f},
};

static struct { int algo; f32 air, lip, vib, growl; } A;

static void breath_block(const Blk *b)
{
    A.algo = b->algo & 7;
    A.air = b->k[0];
    A.lip = b->k[1];
    A.vib = b->k[2];
    A.growl = b->k[3];
}

/* s[0]: LIP's filter, s[1]: the lowpass, s[2], s[3]: the air's, s[4]: the growl's wander; ph[0], ph[1]: vibrato and growl */
static void breath_note(Voice *v, const Blk *b)
{
    f32 pitch = v->target + b->bend + WA[A.algo].transpose;
    int i;
    if (!v->u[0]) v->u[0] = 0x1F123BB5u + v->idx * 7919u;
    v->q[1] = (uint32_t)smp_pick(WA[A.algo].bank, pitch);
    smp_start(&v->r[0]);
    for (i = 0; i < 5; i++)
        v->s[i] = 0.0f;
    v->ph[0] = v->r1;
    v->ph[1] = v->r2;
}

static void breath_render(Voice *v, const Blk *b, f32 *out, int n)
{
    f32 pitch = v->pitch + b->bend + WA[A.algo].transpose, settle = smooth01((v->age - 0.25f) * 1.6f), dt = (f32)n * b->isr;
    f32 vs = tsin(v->ph[0]), hz, lip, tilt, k, kl, lp = v->s[0], dull = v->s[1], air, drive, wet, g, level = WA[A.algo].level;
    const SmpZone *z;
    Svf f;
    int i;
    v->ph[0] = fractf(v->ph[0] + dt * WA[A.algo].vib * (0.92f + 0.16f * v->r2));
    v->s[4] += (noise_s(&v->u[0]) - v->s[4]) * 0.02f;
    pitch += 0.55f * A.vib * settle * vs + 0.4f * v->s[4] * (0.15f + A.growl);
    z = smp_zone(WA[A.algo].bank, v->q[1], pitch);
    hz = mtof(pitch);
    lip = clampf(A.lip + 0.4f * ((f32)v->vel * (1.0f / 127.0f) - 1.0f) + 0.18f * A.vib * settle * vs, 0.0f, 1.0f);
    tilt = lip < 0.5f ? lerpf(0.05f, 1.0f, lip * 2.0f) : 1.0f + (lip - 0.5f) * 3.2f;
    k = onepole_k(1.0f / (H1_TAU * (200.0f + 1.5f * hz)), b->sr);
    kl = onepole_k(1.0f / (H1_TAU * lerpf(1500.0f + hz, 15000.0f, sat(lip * 2.0f))), b->sr);
    /* the air is loudest as the note starts, and never quite gone */
    air = A.air * A.air * WA[A.algo].air * (0.10f + 0.22f * exp2fx(-v->age * 18.0f));
    drive = 1.0f + 5.0f * A.growl * A.growl;
    wet = 0.75f * A.growl;
    svf_set(&f, clampf(hz * 2.0f, 600.0f, 7000.0f), 1.1f, b->isr);
    smp_read(z, &v->r[0], smp_inc(z, pitch, b->isr), z->gain, out, n, 0);
    for (i = 0; i < n; i++) {
        f32 x = out[i], lo, bp, nz = noise_s(&v->u[0]);
        lp += k * (x - lp);
        x = lp + tilt * (x - lp);
        dull += kl * (x - dull);
        SVF_TICK(f, &v->s[2], nz, lo, bp);
        (void)lo;
        v->ph[1] += b->isr * (23.0f + 7.0f * v->s[4]);
        if (v->ph[1] >= 1.0f)
            v->ph[1] -= 1.0f;
        g = v->ph[1] < 0.5f ? 4.0f * v->ph[1] - 1.0f : 3.0f - 4.0f * v->ph[1];
        x = dull * (1.0f - wet * (0.5f + 0.5f * g)) + bp * air;
        out[i] = softclip(x * drive) * level * (1.0f / (0.5f + 0.5f * drive));
    }
    v->s[0] = lp;
    v->s[1] = dull;
}

/* ---- picture ---------------------------------------------------------------------------- */
#define NT 20                                    /* the tube's middle line: x, y and half its width */
#define NP (2 * NT - 1)                          /* and as it is drawn, with a point between every two */
static const uint8_t TUBE[8][NT][3] = {
    /* FLUTE: straight, its end open */
    {{40,176,8},{48,170,8},{57,164,8},{66,158,8},{75,151,8},{84,145,8},{93,139,8},{102,133,8},{111,127,8},{120,120,8},{129,114,8},{138,108,8},{147,102,8},{156,95,8},{165,89,8},{174,83,8},{183,77,8},{192,70,8},{201,64,8},{210,58,8}},
    /* OCARINA: a clay egg on its side with a spout, cut into level slices */
    {{82,44,9},{83,55,10},{84,66,11},{85,77,12},{88,79,13},{89,82,25},{91,86,38},{93,92,50},{96,101,62},{100,110,72},{105,120,81},{111,132,88},{118,143,92},{124,154,94},{128,164,91},{130,174,82},{128,182,68},{125,188,51},{122,193,34},{121,195,18}},
    /* CLARINET: a long stick, and a bell */
    {{52,40,3},{57,48,6},{62,56,8},{67,64,8},{72,72,8},{77,80,8},{82,88,8},{87,96,8},{92,104,8},{97,112,8},{102,120,8},{107,128,8},{112,136,8},{117,144,9},{122,152,9},{127,160,10},{132,168,12},{137,176,15},{142,184,19},{147,192,24}},
    /* OBOE: a reed, a cone */
    {{60,30,1},{63,38,2},{67,46,3},{71,54,5},{75,62,6},{79,70,6},{83,78,7},{87,86,7},{91,94,8},{95,102,8},{99,110,9},{103,118,9},{107,126,10},{111,134,10},{115,142,11},{119,150,11},{123,158,12},{127,166,14},{131,174,15},{135,182,13}},
    /* SAX: down, round the bow, and up into the bell */
    {{50,50,3},{62,42,4},{76,40,5},{88,46,6},{94,58,6},{97,72,7},{99,86,8},{101,100,9},{103,114,9},{105,128,10},{107,142,11},{110,158,12},{116,174,13},{128,188,14},{146,194,15},{162,186,16},{172,170,17},{177,152,19},{182,134,23},{188,116,29}},
    /* TRUMPET: once round, and out */
    {{34,104,4},{60,104,4},{90,104,4},{120,104,4},{150,104,4},{168,108,4},{178,120,4},{176,134,4},{162,142,4},{130,144,4},{96,144,4},{74,140,4},{66,128,4},{70,114,4},{86,106,5},{112,104,6},{140,104,7},{166,104,10},{190,104,17},{208,104,29}},
    /* MUTED: the same, with a mute in it */
    {{34,110,4},{58,110,4},{86,110,4},{114,110,4},{140,110,4},{156,114,4},{165,126,4},{163,140,4},{150,148,4},{120,150,4},{90,150,4},{70,146,4},{62,134,4},{66,120,4},{80,112,5},{104,110,6},{130,110,8},{152,110,12},{170,110,19},{180,110,25}},
    /* HORN: round and round */
    {{44,40,3},{66,52,4},{92,58,4},{122,58,4},{150,66,5},{168,86,5},{174,112,5},{166,138,5},{146,156,5},{118,162,5},{92,154,5},{76,134,6},{74,110,6},{84,88,6},{104,76,7},{128,78,8},{146,94,10},{152,118,14},{158,146,22},{170,178,36}},
};
#define NPUFF 26
static struct { f32 x, y, vx, vy, life; } puff[NPUFF];
static f32 beat[6], bv[6], cheek, cx, cy, cvx, cvy, blink;   /* pulses of light going down the tube */
static int next_puff, next_beat;
static uint32_t heard;
static f32 owed;

static SMALL void breath_draw(const Vis *vis)
{
    f32 dt = vis->dt, air = vis->k[0], lip = vis->k[1], vib = vis->k[2], growl = vis->k[3], mt = smooth01(vis->algo_t);
    f32 oca = art_on(vis, OCARINA), ex, ey, er;      /* (ex, ey, er): where the sound comes out, and how wide */
    f32 x[NP], y[NP], r[NP], la[2 * NP], lb[2 * NP], blow = 0.0f, pitch = vis->last_pitch, bx, by, bl, a, lvl;
    int algo = vis->algo & 7, prev = vis->algo_prev & 7, i, j, shut, open;

    if (vis->fresh) {
        for (i = 0; i < NPUFF; i++) puff[i].life = 0.0f;
        for (i = 0; i < 6; i++) beat[i] = 2.0f;
        heard = vis->notes;
        cx = -30.0f; cy = 40.0f;
        cheek = 0.0f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].on)
            blow = maxf(blow, vis->v[i].env);
    if (vis->notes != heard) {
        heard = vis->notes;
        beat[next_beat] = 0.0f;
        bv[next_beat] = 1.6f + 0.03f * (pitch - 53.0f);
        next_beat = (next_beat + 1) % 6;
        blink = 1.0f;
    }
    blink = maxf(0.0f, blink - dt * 4.0f);
    cheek += (blow - cheek) * minf(1.0f, dt * (blow > cheek ? 22.0f : 7.0f));
    lvl = sat(cheek);

    for (i = 0; i < NP; i++) {
        f32 u = (f32)i / (f32)(NP - 1);
        f32 m[3];
        for (j = 0; j < 3; j++) {                /* (between two points: where a smooth curve through four would be) */
            const int k = i >> 1, p = imax(k - 1, 0), q = imin(k + 1, NT - 1), o = imin(k + 2, NT - 1);
            m[j] = lerpf((f32)TUBE[prev][k][j], (f32)TUBE[algo][k][j], mt);
            if (i & 1)
                m[j] = 0.0625f * (9.0f * (m[j] + lerpf((f32)TUBE[prev][q][j], (f32)TUBE[algo][q][j], mt)) -
                                  lerpf((f32)TUBE[prev][p][j], (f32)TUBE[algo][p][j], mt) - lerpf((f32)TUBE[prev][o][j], (f32)TUBE[algo][o][j], mt));
        }
        x[i] = m[0] + 6.0f + 7.0f * art_on(vis, MUTED);
        y[i] = m[1] + 12.0f + 9.0f * art_on(vis, OBOE) + 3.0f * art_on(vis, CLARINET);
        r[i] = m[2] * (1.0f + 0.1f * lvl * u);
        y[i] += vib * 9.0f * (0.25f + lvl) * sin_turns(vis->t * 1.4f - u * 1.5f) * sat(u * 2.0f);
        x[i] += vib * 4.0f * (0.25f + lvl) * sin_turns(vis->t * 1.1f - u * 1.2f) * sat(u * 2.0f);
    }
    for (i = 0; i < NP; i++) {                   /* its two walls */
        int p = imax(i - 1, 0), q = imin(i + 1, NP - 1);
        f32 dx = x[q] - x[p], dy = y[q] - y[p], l = sqrtfx(dx * dx + dy * dy) + 0.01f, sh;
        dx = lerpf(dx / l, 0.0f, oca); dy = lerpf(dy / l, 1.0f, oca);
        sh = growl * (0.4f + lvl) * 6.0f * ((i & 2) ? 1.0f : -1.0f) * (0.6f + 0.4f * sin_turns(vis->t * 11.0f + (f32)i * 0.185f));
        la[2 * i] = x[i] - dy * (r[i] + sh); la[2 * i + 1] = y[i] + dx * (r[i] + sh);
        lb[2 * i] = x[i] + dy * (r[i] + sh); lb[2 * i + 1] = y[i] - dx * (r[i] + sh);
    }
    bx = x[NP - 1] - x[NP - 2]; by = y[NP - 1] - y[NP - 2];
    bl = sqrtfx(bx * bx + by * by) + 0.01f;
    bx /= bl; by /= bl;
    ex = lerpf(x[NP - 1], x[24] + 84.0f, oca); ey = lerpf(y[NP - 1], y[24] + 24.0f, oca); er = lerpf(r[NP - 1], 9.0f, oca);
    bx = lerpf(bx, 0.96f, oca); by = lerpf(by, 0.28f, oca);

    /* the air it is all in: long faint lines that drift the way the sound goes, and part round it */
    for (j = 0; j < 9; j++) {
        f32 w[2 * 15], o = 34.0f * ((f32)j - 4.0f) + 9.0f * sin_turns((f32)j * 0.37f);
        for (i = 0; i < 15; i++) {
            f32 u = 26.0f * ((f32)i - 7.0f), k = o + (5.0f + 9.0f * lvl * (0.4f + air)) * sin_turns(u * 0.0042f - vis->t * (0.10f + 0.03f * (f32)(j & 3)) + (f32)j * 0.23f);
            w[2 * i] = 120.0f + bx * u - by * k;
            w[2 * i + 1] = 120.0f + by * u + bx * k;
        }
        g_poly(w, 15, 0, 1.1f, j & 1 ? 0.15f : 0.26f);
        i = (int)(fractf(vis->t * (0.05f + 0.012f * (f32)(j % 3)) + 0.31f * (f32)j) * 14.0f);     /* and something small carried along */
        g_disc(w[2 * i], w[2 * i + 1] - 4.0f, 1.2f, 0.5f);
    }

    if (lvl > 0.02f)                             /* light from the bell, as wide as the lip is tight */
        g_beam(ex, ey, ex + bx * 90.0f, ey + by * 90.0f, er * 1.6f, er * (1.4f + 3.6f * lip), 0.55f * lvl, 0.0f, 1.0f);
    for (i = 1; i < NP; i++)                     /* the tube: where it crosses itself, the later part is in front */
        {
            f32 q[8], lit = 0.10f + 0.12f * lvl, u = (f32)i / (f32)(NP - 1);
            for (j = 0; j < 6; j++) {
                f32 d = absf(beat[j] - u) * 7.0f;
                if (d < 1.0f)
                    lit = maxf(lit, (1.0f - d) * (1.0f - 0.35f * u));
            }
            q[0] = la[2 * i - 2]; q[1] = la[2 * i - 1]; q[2] = la[2 * i]; q[3] = la[2 * i + 1];
            q[4] = lb[2 * i]; q[5] = lb[2 * i + 1]; q[6] = lb[2 * i - 2]; q[7] = lb[2 * i - 1];
            for (j = 0; j < 2 && i > 1; j++) {   /* (a little under the one before, so no seam shows) */
                q[j] -= 0.2f * (q[2 + j] - q[j]);
                q[6 + j] -= 0.2f * (q[4 + j] - q[6 + j]);
            }
            g_mode(G_PAINT);
            g_fill(q, 4, lit);
            g_mode(G_MAX);
            if (oca < 0.5f)                      /* a light down one side */
                g_line(lerpf(q[0], q[6], 0.24f), lerpf(q[1], q[7], 0.24f), lerpf(q[2], q[4], 0.24f), lerpf(q[3], q[5], 0.24f), 1.3f, 0.5f);
            g_line(q[0], q[1], q[2], q[3], 2.0f, 0.95f);
            g_line(q[6], q[7], q[4], q[5], 2.0f, 0.95f);
        }
    g_line(la[2 * NP - 2], la[2 * NP - 1], lb[2 * NP - 2], lb[2 * NP - 1], 3.0f, 1.0f);
    for (j = 0; j < 6; j++)
        if (beat[j] < 1.5f)
            beat[j] += bv[j] * dt;

    /* its holes, covered as the note is low; on the brass, three valves */
    shut = 12 - art_pc(pitch - 5.0f);
    a = art_on(vis, TRUMPET) + art_on(vis, MUTED) + art_on(vis, HORN);
    if (a < 0.99f)
        for (i = 0; i < 6; i++) {
            f32 fp = 10.0f + (f32)i * 3.8f, ff = fractf(fp);
            int p = (int)fp;
            f32 hx = lerpf(x[p], x[p + 1], ff), hy = lerpf(y[p], y[p + 1], ff), hr = minf(3.8f, r[p] * 0.5f);
            if (oca > 0.01f) {                   /* four under the fingers, and two small ones */
                static const int8_t AT[6][3] = {{-22, 4, 80}, {8, -14, 80}, {14, 17, 80}, {42, 4, 80}, {-52, 6, 44}, {-38, 24, 44}};
                hx = lerpf(hx, x[24] + (f32)AT[i][0], oca); hy = lerpf(hy, y[24] + (f32)AT[i][1], oca); hr = lerpf(hr, 0.1f * (f32)AT[i][2], oca);
            }
            open = !(lvl > 0.05f && shut > i * 2);
            g_mode(G_PAINT);
            g_disc(hx, hy, hr + 1.2f, 0.0f);
            g_mode(G_MAX);
            if (open) g_ring(hx, hy, hr, 1.4f, 0.9f * (1.0f - a));
            else g_disc(hx, hy, hr, 1.0f - a);
        }
    if (a > 0.01f) {
        static const uint8_t VALVE[12] = {0, 7, 6, 5, 3, 1, 0, 6, 5, 3, 1, 2};
        int v = lvl > 0.05f ? VALVE[art_pc(pitch)] : 0;
        for (i = 0; i < 3; i++) {
            f32 vx = lerpf(104.0f, 108.0f, art_on(vis, HORN)) + 15.0f * (f32)i, top = (algo == HORN ? 94.0f : 92.0f) + (v >> i & 1 ? 10.0f : 0.0f);
            g_mode(G_PAINT);
            g_rect(vx - 5.0f, 112.0f, 10.0f, 42.0f, 0.0f);
            g_mode(G_MAX);
            g_line(vx, top, vx, 114.0f, 2.0f, a);
            g_line(vx - 4.0f, top, vx + 4.0f, top, 3.0f, a);
            g_line(vx - 5.0f, 113.0f, vx - 5.0f, 154.0f, 1.6f, a);
            g_line(vx + 5.0f, 113.0f, vx + 5.0f, 154.0f, 1.6f, a);
            g_line(vx - 5.0f, 113.0f, vx + 5.0f, 113.0f, 1.6f, a);
            g_line(vx - 5.0f, 154.0f, vx + 5.0f, 154.0f, 1.6f, a);
        }
    }
    if (oca > 0.5f) {                            /* its shine, the slot its spout blows across, and a band round its nose */
        const f32 X = x[24], Y = y[24];
        a = 2.0f * oca - 1.0f;
        art_bow(X - 78.0f, Y - 22.0f, X - 62.0f, Y - 42.0f, X - 20.0f, Y - 49.0f, 3.0f, 0.75f * a);
        art_bow(X - 72.0f, Y + 26.0f, X - 14.0f, Y + 49.0f, X + 44.0f, Y + 47.0f, 1.2f, 0.4f * a);
        art_bow(X + 58.0f, Y - 13.0f, X + 74.0f, Y + 14.0f, X + 60.0f, Y + 41.0f, 2.0f, 0.95f * a);
        art_bow(X + 65.0f, Y - 9.0f, X + 81.0f, Y + 15.0f, X + 67.0f, Y + 37.0f, 2.0f, 0.95f * a);
        g_mode(G_PAINT);
        g_line(X - 36.0f, Y - 46.0f, X - 24.0f, Y - 46.0f, 6.0f, 0.0f);
        g_mode(G_MAX);
    }
    a = art_on(vis, MUTED);                      /* the mute, and its little stem */
    if (a > 0.01f) {
        f32 mx = x[NP - 1], my = y[NP - 1], q[8];
        q[0] = mx; q[1] = my - 14.0f; q[2] = mx + 26.0f; q[3] = my - 20.0f;
        q[4] = mx + 26.0f; q[5] = my + 20.0f; q[6] = mx; q[7] = my + 14.0f;
        g_fill(q, 4, (0.3f + 0.5f * lvl) * a);
        g_poly(q, 4, 1, 2.0f, a);
        g_line(mx + 26.0f, my, mx + 36.0f, my, 5.0f, a);
    }

    /* AIR: wisps out of the bell */
    owed = minf(owed + dt * lvl * (5.0f + 55.0f * air), 6.0f);
    while (owed >= 1.0f) {
        f32 s = rng_s(vis->rng), sp = 40.0f + 60.0f * rng_f(vis->rng), w = 0.25f + 0.9f * lip;
        owed -= 1.0f;
        puff[next_puff].x = ex - by * er * 0.8f * s;
        puff[next_puff].y = ey + bx * er * 0.8f * s;
        puff[next_puff].vx = (bx - by * s * w) * sp;
        puff[next_puff].vy = (by + bx * s * w) * sp;
        puff[next_puff].life = 1.0f;
        next_puff = (next_puff + 1) % NPUFF;
    }
    for (i = 0; i < NPUFF; i++)
        if (puff[i].life > 0.0f) {
            f32 l = puff[i].life;
            puff[i].x += puff[i].vx * dt;
            puff[i].y += puff[i].vy * dt;
            puff[i].vx *= 1.0f - dt * 1.2f;
            puff[i].vy = puff[i].vy * (1.0f - dt * 1.2f) + 26.0f * sin_turns(vis->t * 0.8f + (f32)i * 0.21f) * dt;
            puff[i].life = l - dt * 1.1f;
            g_glow(puff[i].x, puff[i].y, 3.0f + 9.0f * (1.0f - l) * (0.5f + air), l * 0.9f);
            g_disc(puff[i].x, puff[i].y, 1.5f, l);
        }

    if (egg_t[EGG_TRI] >= 0.0f) {                /* (hidden: a tune of three notes, played twice) */
        const f32 u = egg_t[EGG_TRI], in = ease_out(sat(u * 0.9f)), out = sat((u - 2.6f) * 1.4f), rr = lerpf(210.0f, 74.0f, in) + 150.0f * out * out;
        for (i = 0; i < 3; i++) {
            f32 an = (f32)i / 3.0f + u * 0.42f, tx = 124.0f + rr * cos_turns(an), ty = 128.0f + 0.8f * rr * sin_turns(an), tri[6];
            g_mode(G_PAINT);
            g_glow(tx, ty, 34.0f, 0.9f);
            g_mode(G_MAX);
            g_glow(tx, ty, 40.0f, 0.6f);
            for (j = 0; j < 3; j++) {
                f32 v = (f32)j / 3.0f - 0.25f + u * 0.3f;
                tri[2 * j] = tx + 17.0f * cos_turns(v);
                tri[2 * j + 1] = ty + 17.0f * sin_turns(v);
            }
            g_fill(tri, 3, 1.0f);
            for (j = 1; j < 5; j++) {            /* what it leaves behind it */
                f32 b = an - 0.035f * (f32)j;
                g_disc(124.0f + rr * cos_turns(b), 128.0f + 0.8f * rr * sin_turns(b), 3.6f - 0.7f * (f32)j, 0.9f - 0.18f * (f32)j);
            }
        }
    }

    /* the cloud: he puffs out his cheeks and blows */
    {
        const f32 sn = egg_t[EGG_SNEEZE];        /* (hidden: a note held too long tickles) */
        f32 dx = x[1] - x[0], dy = y[1] - y[0], l = sqrtfx(dx * dx + dy * dy) + 0.01f, s = 15.0f + 4.0f * lvl;
        if (sn >= 0.0f && sn < 0.8f)
            s += 7.0f * sn * (0.8f + 0.2f * sin_turns(sn * 6.0f));
        if (sn >= 0.8f && sn - dt < 0.8f) {
            for (i = 0; i < NPUFF; i++) {
                f32 w = rng_s(vis->rng) * 0.7f, sp = 120.0f + 200.0f * rng_f(vis->rng);
                puff[i].x = ex;
                puff[i].y = ey;
                puff[i].vx = (bx - by * w) * sp;
                puff[i].vy = (by + bx * w) * sp;
                puff[i].life = 1.0f;
            }
            cvx += dx / l * 260.0f;
            cvy += dy / l * 260.0f;
        }
        dx /= l; dy /= l;
        spring(&cx, &cvx, x[0] - dx * (s + 3.0f) + (algo == FLUTE ? 5.0f : 0.0f), 20.0f, dt);
        spring(&cy, &cvy, y[0] - dy * (s + 3.0f) + 1.5f * sin_turns(vis->t * 0.4f), 20.0f, dt);
        g_mode(G_PAINT);
        g_disc(cx, cy, s + 3.0f, 0.0f);
        g_mode(G_MAX);
        g_disc(cx, cy, s, 1.0f);
        for (i = 0; i < 5; i++) {                /* his curls, at the back */
            f32 an = ((f32)i - 2.0f) * 0.105f, c = cos_turns(an), n = sin_turns(an), wob = 1.0f + 0.06f * sin_turns(vis->t * 0.7f + (f32)i * 0.2f);
            g_disc(cx + (-dx * c + dy * n) * s * 0.95f, cy + (-dy * c - dx * n) * s * 0.95f, s * 0.5f * wob, 1.0f);
        }
        g_disc(cx - dy * s * 0.75f + dx * s * 0.2f, cy + dx * s * 0.75f + dy * s * 0.2f, s * (0.3f + 0.38f * lvl), 1.0f);
        g_disc(cx + dy * s * 0.75f + dx * s * 0.2f, cy - dx * s * 0.75f + dy * s * 0.2f, s * (0.3f + 0.38f * lvl), 1.0f);
        g_line(cx + dx * s * 0.8f, cy + dy * s * 0.8f, x[0], y[0], 6.0f, 1.0f);
        art_eyes(cx + dx * s * 0.25f, cy - s * 0.18f, s * 0.36f, 2.3f, blink > 0.5f || (sn >= 0.3f && sn < 1.2f) || fractf(vis->t * 0.19f) < 0.03f ? 1.0f : 0.0f, 0.0f, -1.0f);
    }
}

const InstDef inst_breath = {
    "BREATH",
    {150, 226, 255},
    {"AIR", "LIP", "VIB", "GROWL"},
    {"FLUTE", "OCARINA", "CLARINET", "OBOE", "SAX", "TRUMPET", "MUTED", "HORN"},
    {{30, 50, 25, 0}, 0, {12, 50, 100, 30}, {0, 55, 0, 0}, {12, 3, 30, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.3f,
    breath_block, breath_note, breath_render, 0, breath_draw,
};
