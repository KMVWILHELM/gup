/* What is hidden in the pictures, and the noise each makes (the list is in core/egg.c). Run by
 * tests/run_tests.sh: the core alone, its keys worked as a hand would.
 *
 * A cue sounds and ends, and one that does not exist is nothing. Each hidden thing comes out for the way
 * of playing that is its own, once, and is ready again only after a pause. A loop that plays the same
 * notes back sets nothing off. */
#include <stdio.h>
#include <stdint.h>
#include "../core/internal.h"
#include "../core/h1.h"

static uint32_t ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static int32_t peak;
static void go(int msec)                         /* the sound and the frames, as the device runs them */
{
    static int32_t out[512];
    int blocks = msec * 441 / 2560 + 1, i, j;
    for (i = 0; i < blocks; i++) {
        h1_render(out, 256);
        for (j = 0; j < 512; j += 2) {
            int32_t a = out[j] < 0 ? -out[j] : out[j];
            if (a > peak) peak = a;
        }
        if (i % 3 == 0)
            h1_frame(ms += 17);
    }
}
static void tap(int b) { h1_button(b, 1); go(40); h1_button(b, 0); go(40); }
static void key(int k, int down_ms, int up_ms) { h1_key(k, 1); go(down_ms); h1_key(k, 0); go(up_ms); }
static void algo(int a) { h1_encoder(H1_ENC_ALGO, a - h1_algorithm()); go(600); }
static void inst(int i) { h1_encoder(H1_ENC_PRESET, i - h1_instrument()); go(600); }
enum { KEYS, TWANG, BARS, BREATH, SWARM, VOLT, POCKET, KIT };

int main(void)
{
    uint32_t n;
    int i, c, off;
    h1_init(44100);
    go(200);

    /* the cues themselves, on an instrument that is silent when nothing is played */
    inst(BARS);
    go(3000);
    peak = 0;
    go(500);
    CHECK(peak == 0, "BARS is silent with nothing played");
    for (c = 0; c < NCUE; c++) {
        peak = 0;
        eng_cue(c);
        go(150);
        CHECK(peak > 100000, "a cue sounds");
        CHECK(peak < 5000000, "and is not louder than a note");
        go(4000);
        peak = 0;
        go(300);
        CHECK(peak == 0, "and it ends");
    }
    n = eng_cues();
    CHECK(n == NCUE, "each of them was counted");
    eng_post(EV_CUE, NCUE);
    eng_post(EV_CUE, 255);
    peak = 0;
    go(300);
    CHECK(peak == 0 && eng_cues() == n, "a cue that does not exist is nothing");
    eng_cue(CUE_CHEER);
    go(100);
    eng_post(EV_PANIC, 0);
    go(60);
    peak = 0;
    go(300);
    CHECK(peak == 0, "silencing everything silences a cue");

    /* POCKET: fast, for long enough */
    inst(POCKET);
    n = eng_cues();
    for (i = 0; i < 16; i++)
        key(i % 12, 150, 100);                   /* four notes a second is not fast */
    CHECK(eng_cues() == n, "POCKET: ordinary playing is not noticed");
    for (i = 0; i < 60 && eng_cues() == n; i++)
        key(i % 12, 40, 25);                     /* fifteen a second is */
    CHECK(eng_cues() == n + 1, "POCKET: fast enough for long enough is");
    for (i = 0; i < 60; i++)
        key(i % 12, 40, 25);
    CHECK(eng_cues() == n + 1, "and once");

    /* the others, each by its own way of playing, then all again with EGGS off */
    for (off = 0; off < 2; off++) {
        opt[OPT_EGGS] = (uint8_t)off;
#define SHOWS(e, what) CHECK((egg_t[e] >= 0.0f) == !off, what)
        inst(KEYS);
        key(5, 200, 50000);
        CHECK(egg_t[EGG_NAP] < 0.0f, "KEYS: still awake");
        go(17000);
        SHOWS(EGG_NAP, "KEYS: left alone, he sleeps");
        key(5, 200, 100);
        CHECK(egg_t[EGG_NAP] < 0.0f, "a note wakes him");
        go(160000);
        CHECK(egg_t[EGG_GUPPY] < 0.0f, "no guppy yet");
        for (i = 0; i < 40 && egg_t[EGG_GUPPY] < 0.0f; i++) go(1000);
        SHOWS(EGG_GUPPY, "three minutes alone: the guppy");
        h1_encoder(H1_ENC_K1, 1); go(60);
        CHECK(egg_t[EGG_GUPPY] < 0.0f, "a knob, and it is gone");

        inst(TWANG);
        n = eng_cues();
        for (i = 0; i < 15; i++) key(7, 80, 60);
        CHECK(egg_t[EGG_DIZZY] < 0.0f && eng_cues() == n, "TWANG: fifteen times is not enough");
        key(7, 80, 60);
        SHOWS(EGG_DIZZY, "sixteen is");
        CHECK(eng_cues() == n + !off, "with its noise, once");
        go(3500);
        CHECK(egg_t[EGG_DIZZY] < 0.0f, "and it passes");
        for (i = 0; i < 20; i++) key(7, 80, 60);
        CHECK(egg_t[EGG_DIZZY] < 0.0f && eng_cues() == n + !off, "and does not come again so soon");

        inst(BARS);
        for (i = 0; i < 9; i++) key(3 + i * 2, 80, 60);
        CHECK(egg_t[EGG_WAVE] < 0.0f, "BARS: nine up is not a run");
        go(800);
        for (i = 0; i < 10; i++) key(3 + i * 2, 80, 60);
        SHOWS(EGG_WAVE, "ten is");
        go(3000);
        for (i = 10; i > 0; i--) key(3 + i * 2, 80, 60);
        CHECK(egg_t[EGG_WAVE] < 0.0f, "down is not");

        inst(BREATH);
        h1_key(7, 1); go(12000);
        CHECK(egg_t[EGG_SNEEZE] < 0.0f, "BREATH: twelve seconds is only a long note");
        for (i = 0, c = 0; i < 40; i++) { go(100); c |= egg_t[EGG_SNEEZE] >= 0.0f; }
        h1_key(7, 0);
        CHECK(c == !off, "fifteen tickle");
        go(600);

        algo(1);                                 /* the OCARINA: a tune of three notes, twice */
        n = eng_cues();
        for (i = 0; i < 5; i++) key(3 + i % 3 * 4, 120, 80);
        CHECK(egg_t[EGG_TRI] < 0.0f, "BREATH: not before it is finished");
        key(11, 120, 80);
        SHOWS(EGG_TRI, "OCARINA: three notes twice");
        CHECK(eng_cues() == n + !off, "with its noise");
        go(4000);
        CHECK(egg_t[EGG_TRI] < 0.0f, "and they go");
        for (i = 0; i < 6; i++) key(3, 120, 80);
        CHECK(egg_t[EGG_TRI] < 0.0f, "one note is not a tune");
        algo(0);

        inst(SWARM);
        for (i = 0; i < 4; i++) { h1_key(i * 4, 1); go(40); }
        go(500);
        CHECK(egg_t[EGG_HEART] < 0.0f, "SWARM: four keys are a chord");
        for (i = 0; i < 5; i++) { h1_key(i * 4, 0); h1_key(i * 4, 1); go(40); }
        go(1500);
        CHECK(egg_t[EGG_HEART] < 0.0f, "so are five");
        go(2500);
        SHOWS(EGG_HEART, "five held are a heart");
        for (i = 0; i < 5; i++) h1_key(i * 4, 0);
        go(200);
        CHECK(egg_t[EGG_HEART] < 0.0f, "for as long as they are held");

        inst(VOLT);
        for (i = 0; i < 3; i++) h1_midi(0xB0, (uint8_t)(20 + i), 127);
        go(2000);
        CHECK(egg_t[EGG_SAD] < 0.0f, "VOLT: three knobs up it can take");
        h1_midi(0xB0, 23, 127); go(2000);
        SHOWS(EGG_SAD, "not four");
        h1_midi(0xB0, 23, 20); go(2000);
        CHECK(egg_t[EGG_SAD] < 0.0f, "it gets over it");

        inst(KIT);
        for (i = 0; i < 11; i++) key(i, 80, 100);
        CHECK(egg_t[EGG_TADA] < 0.0f, "KIT: eleven drums");
        key(11, 80, 100);
        SHOWS(EGG_TADA, "all twelve");
        go(3000);
    }
    opt[OPT_EGGS] = 0;

    /* a loop going round is not somebody playing */
    inst(TWANG);
    tap(H1_BTN_REC);
    for (i = 0; i < 6; i++) key(7, 80, 60);
    tap(H1_BTN_REC);
    n = eng_cues();
    go(9000);
    CHECK(eng_cues() == n, "a loop sets nothing off");
    tap(H1_BTN_PLAY);

    /* SETUP EGGS OFF: none of them, however they are asked for */
    opt[OPT_EGGS] = 1;
    inst(POCKET);
    n = eng_cues();
    for (i = 0; i < 80; i++)
        key(i % 12, 40, 25);
    CHECK(eng_cues() == n, "EGGS OFF: POCKET's fanfare stays away");
    opt[OPT_EGGS] = 0;

    printf("eggs: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
