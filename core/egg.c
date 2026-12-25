/* What is hidden in the pictures. Each answers to a way of playing of its own; SETUP EGGS OFF turns off the lot.
 *
 *   KEYS     left alone for a minute             the hammer nods off
 *   TWANG    one note sixteen times, quickly     the pick sees stars
 *   BARS     ten notes in a row, going up        the bars do a wave
 *   BREATH   one note held for fifteen seconds   the cloud sneezes
 *            on the OCARINA, three notes twice  three triangles come to dance
 *   SWARM    five keys held for three seconds    they make a heart
 *   VOLT     all four knobs turned right up      it is not happy about it
 *   POCKET   very fast playing                   the gadget cheers (inst_pocket.c)
 *   KIT      all twelve drums in five seconds    confetti
 *   any      left alone for three minutes        a guppy swims by
 *
 * Each is a rare thing: once out, it stays away for ten minutes, however it is asked (EGGS off and on again, or
 * the power, and it is ready). Only the nap is not counted: he sleeps whenever he is left.
 * This only decides when; the drawing is with each instrument's own. egg_t: seconds since each began, below 0 for
 * not now. What was played counts (Vis.hand), not a loop going round. */
#include "internal.h"

#define NAP_S 60.0f
#define GUPPY_S 180.0f
#define REST_S 600.0f

f32 egg_t[NEGG], egg_idle;
static uint32_t seen_hand, seen_notes, drums;
static f32 rest[NEGG];                           /* seconds until each may come again */
static f32 since, last, drums_t, was_pitch;
static f32 tune[6];                              /* the last six played */
static f32 was_k = 1.0f;
static int run, same, on_inst = -1;

int egg_hatch(int e, int cue)
{
    if (!EGGS_ON || rest[e] > 0.0f)
        return 0;
    rest[e] = REST_S;
    egg_t[e] = 0.0f;
    if (cue < NCUE)
        eng_cue(cue);
    return 1;
}

SMALL void eggs_frame(const Vis *v, int inst)
{
    static const f32 LAST[NEGG] = {1e9f, 2.6f, 1.9f, 1.8f, 1e9f, 1e9f, 2.4f, 3.4f, 8.0f, 0.0f};
    int i, played, on = 0, held = 0;
    f32 dt = v->dt;
    if (inst != on_inst || v->fresh || !EGGS_ON) {
        for (i = 0; i < NEGG; i++) egg_t[i] = -1.0f;
        if (inst != on_inst) egg_idle = 0.0f;
        on_inst = inst;
        seen_hand = v->hand;
        seen_notes = v->notes;
        drums = 0;
        run = same = 0;
        since = last = 9.0f;
        was_pitch = -1.0f;
        for (i = 0; i < 6; i++) tune[i] = 0.0f;
        if (!EGGS_ON) {
            for (i = 0; i < NEGG; i++) rest[i] = 0.0f;
            return;
        }
    }
    for (i = 0; i < NEGG; i++) {
        rest[i] -= dt;
        if (egg_t[i] >= 0.0f && (egg_t[i] += dt) > LAST[i])
            egg_t[i] = -1.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        on |= v->v[i].on;
        held += v->v[i].on && v->v[i].gate;
    }
    since += dt;
    last += dt;
    egg_idle += dt;
    drums_t += dt;
    played = (int)(v->hand - seen_hand);
    seen_hand = v->hand;
    if (on || v->notes != seen_notes)
        egg_idle = 0.0f;
    seen_notes = v->notes;

    if (played > 0) {
        f32 p = v->hand_pitch;
        run = last < 0.6f && p > was_pitch ? run + 1 : 1;
        same = last < 0.35f && absf(p - was_pitch) < 0.5f ? same + 1 : 1;
        was_pitch = p;
        for (i = 5; i > 0; i--) tune[i] = last > 1.5f ? 0.0f : tune[i - 1];
        tune[0] = p;
        if (inst == I_BREATH && v->algo == 1 && tune[5] > 0.0f && tune[0] == tune[3] && tune[1] == tune[4] && tune[2] == tune[5] &&
            tune[0] != tune[1] && tune[1] != tune[2] && tune[0] != tune[2]) {
            egg_hatch(EGG_TRI, CUE_CHARM);
            tune[0] = 0.0f;
        }
        last = since = 0.0f;
        if (!drums) drums_t = 0.0f;
        drums |= 1u << (((int)(p + 0.5f) % 12 + 12) % 12);
        if (inst == I_TWANG && same == 16) egg_hatch(EGG_DIZZY, CUE_BOING);
        if (inst == I_BARS && run == 10) egg_hatch(EGG_WAVE, CUE_RUN);
        if (inst == I_KIT && drums == 0xFFFu) { egg_hatch(EGG_TADA, CUE_TADA); drums = 0; }
    }
    if (drums_t > 5.0f) drums = 0;

    if (inst == I_KEYS) {
        if (egg_idle < NAP_S) egg_t[EGG_NAP] = -1.0f;
        else if (egg_t[EGG_NAP] < 0.0f) egg_t[EGG_NAP] = 0.0f;
    }
    if (inst == I_BREATH && since > 15.0f && since - dt <= 15.0f)
        for (i = 0; i < NVOICE; i++)             /* (the note that was played then, still down) */
            if (v->v[i].on && v->v[i].gate && absf(v->v[i].age - since) < 0.4f) {
                egg_hatch(EGG_SNEEZE, CUE_SNEEZE);
                break;
            }
    if (inst == I_SWARM) {
        if (held < 5) egg_t[EGG_HEART] = -1.0f;
        else if (since > 3.0f && since - dt <= 3.0f) egg_hatch(EGG_HEART, CUE_AWW);
    }
    if (inst == I_VOLT) {
        f32 k = minf(minf(v->k[0], v->k[1]), minf(v->k[2], v->k[3]));
        if (k < 0.85f) egg_t[EGG_SAD] = -1.0f;
        else if (k > 0.96f && was_k <= 0.96f) egg_hatch(EGG_SAD, CUE_DOWN);
        was_k = k;
    }
    if (egg_idle > GUPPY_S) {
        egg_hatch(EGG_GUPPY, NCUE);
        egg_idle = NAP_S;                        /* (and again in its time, if it is still alone; the hammer sleeps on) */
    }
    if (egg_idle < NAP_S)
        egg_t[EGG_GUPPY] = -1.0f;
}
