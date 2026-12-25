/* SWARM's ninth algorithm, HORNET, and what it took: an instrument may have nine algorithms, so a part
 * (an instrument and its algorithm, what a recorded note remembers) is counted, not packed in bits, the
 * state is version 9 and a loop saved is version 2. Run by tests/run_tests.sh: the core alone.
 *
 *   ALGORITHM     SWARM turns through nine, every other instrument through eight
 *   HORNET        sounds, about as loud as SWARM's other algorithms
 *   slots         a version 9 state saved with fewer instruments: the ones after come up as new
 *   round trip    HORNET, its knobs and a loop played on it come back from a save */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"

#define OLD_PART(inst, algo) ((uint8_t)(0x80u | ((uint32_t)(inst) << 3) | ((uint32_t)(algo) & 7u)))
#define SWARM 4
#define TWANG 1

static uint32_t ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static double energy;
static int32_t peak;
static void go(int msec)
{
    static int32_t out[512];
    int blocks = msec * 441 / 2560 + 1, i, j;
    for (i = 0; i < blocks; i++) {
        h1_render(out, 256);
        for (j = 0; j < 512; j += 2) {
            int32_t s = out[j], a = s < 0 ? -s : s;
            energy += (double)s * (double)s;
            if (a > peak) peak = a;
        }
        if (i % 3 == 0)
            h1_frame(ms += 17);
    }
}
static void tap(int b) { h1_button(b, 1); go(40); h1_button(b, 0); go(40); }
static void to(int inst, int algo) { h1_control_set(H1_ENC_PRESET, inst); h1_control_set(H1_ENC_ALGO, algo); }

static double phrase(int algo)                   /* the same notes on one of SWARM's algorithms: how loud */
{
    int k;
    h1_init(44100);
    to(SWARM, algo);
    go(200);
    energy = 0.0;
    peak = 0;
    for (k = 0; k < 4; k++) {
        h1_key(5 + k * 3, 1);
        go(350);
        h1_key(5 + k * 3, 0);
        go(80);
    }
    return energy;
}

static uint8_t blob[4096], lblob[H1_LOOP_MAX];

int main(void)
{
    const uint8_t *p;
    uint32_t size, lsize;
    int i, a;
    double e[NALGO], lo = 1e300, hi = 0.0;

    /* ---- ALGORITHM ---- */
    h1_init(44100);
    CHECK(NALGOS(SWARM) == 9 && !strcmp(insts[SWARM]->algo[8], "HORNET"), "SWARM has nine algorithms, the ninth HORNET");
    for (i = 0; i < NINST; i++)
        if (i != SWARM && i != TWANG && i != I_KEYS)
            CHECK(NALGOS(i) == 8, "every other instrument but KEYS (SLIDE) and TWANG (LAPSTEEL) has eight");
    to(SWARM, 7);
    h1_encoder(H1_ENC_ALGO, 1);
    CHECK(h1_algorithm() == 8, "on SWARM ALGORITHM turns on from MOTHS to HORNET");
    h1_encoder(H1_ENC_ALGO, 1);
    CHECK(h1_algorithm() == 0, "and from HORNET round to BEES");
    to(2, 7);
    h1_encoder(H1_ENC_ALGO, 1);
    CHECK(h1_algorithm() == 0, "on another instrument it goes round after the eighth");
    h1_control_set(H1_ENC_ALGO, 8);
    CHECK(h1_algorithm() == 7, "and cannot be set to a ninth");
    CHECK(1u + 15u * NALGO + 8u <= 255u && PART_INST(PART(4, 8)) == 4 && PART_ALGO(PART(4, 8)) == 8 && !PART_SOME(0),
          "a part fits sixteen instruments of nine in a byte, and 0 is none");
    CHECK(!part_ok(PART(2, 8)) && part_ok(PART(SWARM, 8)), "a ninth algorithm is a part only where there is one");

    /* ---- HORNET sounds, as loud as the rest ---- */
    for (a = 0; a < NALGO; a++) {
        e[a] = phrase(a);
        if (a == 8)
            continue;
        if (e[a] < lo) lo = e[a];
        if (e[a] > hi) hi = e[a];
    }
    CHECK(peak > 400000, "HORNET is heard");
    CHECK(e[8] > lo * 0.5 && e[8] < hi * 2.0, "and sits among SWARM's others, within 3 dB of their range");

    /* ---- KEYS SLIDE: a key pressed while another is down slides from it, two together are a chord ---- */
    to(I_KEYS, 8);
    CHECK(h1_algorithm() == 8 && !strcmp(insts[I_KEYS]->algo[8], "SLIDE"), "KEYS has SLIDE");
    {
        int v, slid = 0, hushed = 0;
        for (a = 0; a < 2; a++) {
            h1_key(3, 1);
            if (a) go(200);
            h1_key(10, 1);
            go(20);
            for (v = slid = hushed = 0; v < NVOICE; v++)
                if (voices[v].stage && voices[v].gate) {
                    slid += voices[v].s[10] < -6.9f && voices[v].s[10] > -7.1f;
                    hushed += voices[v].s[11] > 0.5f;
                }
            CHECK(slid == a && hushed == a, a ? "one after another: it slides, and the first gives way" : "together: neither slides");
            h1_key(3, 0);
            h1_key(10, 0);
            go(2500);
        }
    }

    /* ---- TWANG LAPSTEEL: the bar takes a held chord with it ---- */
    to(I_TWANG, 8);
    go(300);
    {
        int v, slid = 0, left = 0;
        h1_key(3, 1); h1_key(7, 1);
        go(300);
        h1_key(8, 1); h1_key(12, 1);
        go(20);
        for (v = 0; v < NVOICE; v++)
            if (voices[v].stage && voices[v].gate) {
                left += voices[v].s[11] > 0.5f;
                slid += voices[v].s[11] < 0.5f && voices[v].s[4] < -0.9f;
            }
        CHECK(left == 2 && slid == 2, "LAPSTEEL: two held give way, and two slide");
        h1_key(3, 0); h1_key(7, 0); h1_key(8, 0); h1_key(12, 0);
        go(3000);
        h1_key(5, 1);
        go(20);
        for (v = left = 0; v < NVOICE; v++)
            left += voices[v].stage && voices[v].gate && voices[v].s[4] > -0.9f && voices[v].s[4] < -0.7f;
        CHECK(left == 1, "LAPSTEEL: one alone only leans in");
        h1_key(5, 0);
        go(3000);
    }

    /* ---- HORNET saved and back ---- */
    h1_init(44100);
    to(SWARM, 8);
    h1_midi(0xB0, 21, 127);                      /* WANDER */
    tap(H1_BTN_REC);
    h1_key(9, 1); go(150); h1_key(9, 0); go(150);
    tap(H1_BTN_REC);
    go(300);
    tap(H1_BTN_PLAY);
    go(100);
    p = (const uint8_t *)h1_state(&size);
    CHECK(size == sizeof(H1State), "the state is version 9's size");
    memcpy(blob, p, size);
    p = (const uint8_t *)h1_loop(&lsize);
    memcpy(lblob, p, lsize);
    h1_init(44100);
    CHECK(h1_state_load(blob + 0, size) == 0 && h1_loop_load(lblob, lsize) == 0, "both load again");
    CHECK(h1_instrument() == SWARM && h1_algorithm() == 8 && st.knob[SWARM][8][1] == 100, "on HORNET, its knobs where they were");
    p = (const uint8_t *)h1_loop(&lsize);
    {
        int n = 0, ok = 1;
        for (i = 12; i + 8 <= (int)lsize; i += 8, n++)
            ok &= p[i + 4] == PART(SWARM, 8) || p[i + 4] == 0;
        CHECK(n > 0 && ok, "and the loop's notes still on HORNET");
    }
    energy = 0.0;
    tap(H1_BTN_PLAY);
    go(1500);
    CHECK(energy > 0.0, "and it plays");

    /* ---- a version 9 state saved with fewer instruments than there are now (as a 0.3.0 state will be once
     * instruments are added): the ones after come up as new, the rest as saved ---- */
    h1_init(44100);
    to(7, 2);
    h1_midi(0xB0, 21, 0);
    to(6, 4);
    h1_midi(0xB0, 22, 0);
    memcpy(blob, h1_state(&size), size);
    CHECK(size == 3344u, "a version 9 state is 3344 bytes");
    ((H1State *)(void *)blob)->ninst = 7;
    h1_init(44100);
    CHECK(h1_state_load(blob, size) == 0, "it loads");
    CHECK(st.knob[6][4][2] == 0 && h1_instrument() == 6 && h1_algorithm() == 4, "the seven as saved");
    CHECK(st.ip[7].algo == 0 && !memcmp(st.knob[7][2], insts[7]->def.knob0, 4) && st.ink[7][0] == insts[7]->ink[0],
          "the eighth as new");
    CHECK(st.ninst == NINST, "and the count is now's");

    printf("ninth: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
