/* What this version adds to h1: SEL held, and the white keys pick the instrument and its variation; the
 * RIPPLE lights; the tape (HOME turns it on and off), whose speed moves tempo and pitch together, and its brake; and
 * every new instrument, on every variation, sounding, ending and changing its picture. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../core/internal.h"

static uint32_t ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)
static double energy;
static float cap[1 << 17];
static int ncap;
static void go(int msec)
{
    static int32_t out[512];
    int blocks = msec * 441 / 2560 + 1, i, j;
    for (i = 0; i < blocks; i++) {
        h1_render(out, 256);
        for (j = 0; j < 512; j += 2) {
            energy += fabs((double)out[j]);
            if (ncap < (1 << 17)) cap[ncap++] = (float)out[j];
        }
        if (i % 3 == 0) h1_frame(ms += 17);
    }
}
static void key(int k, int d) { h1_key(k, 1); go(d); h1_key(k, 0); go(40); }
static double pitch_of(double lo, double hi)     /* the strongest frequency between two, in what was last heard */
{
    double best = 0, at = 0, f;
    for (f = lo; f < hi; f *= 1.001) {
        double c = 0, s = 0;
        int i;
        for (i = 0; i < 16384 && i < ncap; i++) {
            double w = 0.5 - 0.5 * cos(6.283185307 * i / 16384);
            c += w * cap[i] * cos(6.283185307 * f * i / 44100);
            s += w * cap[i] * sin(6.283185307 * f * i / 44100);
        }
        if (c * c + s * s > best) { best = c * c + s * s; at = f; }
    }
    return at;
}
static const int WHITE[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
enum { KEYS, TWANG, BARS, BREATH, SWARM, VOLT, POCKET, KIT };

int main(void)
{
    int i, a, k;
    double f0, f1;
    h1_init(44100);
    go(300);

    /* SEL held: the keys pick, and play nothing */
    h1_button(H1_BTN_SEL, 1);
    go(500);
    for (i = 0; i < NINST; i++)
        for (a = 0; a < 8; a++) {
            key(WHITE[i], 30);
            key(WHITE[8 + a], 30);
            CHECK(h1_instrument() == i && h1_algorithm() == a, "SEL held: a key picks the instrument, another its variation");
        }
    go(700);
    CHECK(eng_voices() == 0, "and none of them sounds");
    for (i = k = 0; i < 40; i++) {
        uint32_t m = h1_key_leds();
        go(20);
        if (m) k = m == (1u << WHITE[KIT] | 1u << WHITE[15]);
    }
    CHECK(k, "the two that are chosen are lit");
    h1_button(H1_BTN_SEL, 0);
    CHECK(h1_page() == PG_HOME, "let go after picking, no page opens");
    h1_button(H1_BTN_SEL, 1); go(40); h1_button(H1_BTN_SEL, 0);
    CHECK(h1_page() == PG_KEYS, "a tap of SEL opens its page");
    h1_button(H1_BTN_SEL, 1); go(40); h1_button(H1_BTN_SEL, 0);

    /* RIPPLE: a light runs out from a note both ways; PLAYED has only the note */
    h1_encoder(H1_ENC_PRESET, BREATH - h1_instrument());
    h1_encoder(H1_ENC_ALGO, -h1_algorithm());
    go(400);
    h1_key(13, 1);
    {
        uint32_t all = 0;
        for (i = 0; i < 30; i++) { go(12); all |= h1_key_leds(); }
        CHECK((all & (1u << 13)) && (all & (1u << 16)) && (all & (1u << 10)), "RIPPLE: out both ways from the note");
        CHECK(h1_key_leds() == 1u << 13, "and then the note alone");
        opt[OPT_LEDS] = 3;
        h1_key(13, 0); go(600); h1_key(13, 1);
        for (all = 0, i = 0; i < 30; i++) { go(12); all |= h1_key_leds(); }
        CHECK(all == 1u << 13, "LEDS PLAYED: the note alone");
        opt[OPT_LEDS] = 0;
    }

    /* the tape: an octave up is twice the pitch, and twice the tempo */
    st.knob[BREATH][0][2] = 0;                   /* no vibrato */
    go(600);
    ncap = 0; go(450);
    f0 = pitch_of(500, 1500);
    h1_button(H1_BTN_HOME, 1); h1_button(H1_BTN_HOME, 0);
    for (i = 0; i < 12; i++) h1_encoder(H1_ENC_K1, 1);
    go(1200);
    CHECK(eng_tape(0) > 1.999f && eng_tape(0) < 2.001f, "the tape on, KNOB 1 up twelve: double speed");
    ncap = 0; go(450);
    f1 = pitch_of(1000, 3000);
    printf("eight: %.1f Hz, and %.1f Hz at double speed\n", f0, f1);
    CHECK(fabs(f1 / f0 - 2.0) < 0.006, "an octave up");
    h1_button(H1_BTN_PLAY, 1); h1_button(H1_BTN_PLAY, 0);
    go(4000);                                    /* (the echo dies away) */
    energy = 0; go(300);
    CHECK(eng_tape(0) == 0.0f && energy / 13000 < 4000, "PLAY: the tape stops, and nothing is heard");
    h1_button(H1_BTN_PLAY, 1); h1_button(H1_BTN_PLAY, 0);
    go(1500);
    energy = 0; go(300);
    CHECK(eng_tape(0) > 1.99f && energy / 13000 > 20000, "PLAY again: up to speed again");
    h1_button(H1_BTN_HOME, 1); h1_button(H1_BTN_HOME, 0);
    CHECK(h1_page() == PG_HOME && opt[OPT_TSPEED] == 24, "HOME turns it off, and the speed stays");
    h1_key(13, 0);
    {
        double n[2];
        for (k = 0; k < 2; k++) {                /* beats in four seconds */
            Vis v; float was = 0, c = 0;
            memset(&v, 0, sizeof v);
            opt[OPT_TSPEED] = k ? TAPE_MID : 0;
            go(800);
            for (i = 0; i < 400; i++) { go(10); eng_snapshot(&v); if (v.beat < was - 0.5f) c++; was = v.beat; }
            n[k] = c;
        }
        printf("eight: %g beats at half speed, %g at its own\n", n[0], n[1]);
        CHECK(fabs(n[1] / n[0] - 2.0) < 0.35, "half speed is half the tempo");
    }
    CHECK(eng_tape(0) == 1.0f, "back at its own speed exactly");

    /* every new instrument */
    for (i = 0; i < NINST; i++) {
        static uint8_t last[H1_W * H1_H];
        if (i != KEYS && i != BARS && i != BREATH && i != KIT) continue;
        h1_encoder(H1_ENC_PRESET, i - h1_instrument());
        go(600);
        for (a = 0; a < 8; a++) {
            int n = 0, p;
            h1_encoder(H1_ENC_ALGO, a - h1_algorithm());
            go(900);
            for (p = 0; p < H1_W * H1_H; p++) {
                n += (h1_framebuffer()[p] > 90) != (last[p] > 90);
                last[p] = h1_framebuffer()[p];
            }
            CHECK(n > 700, "each variation has a picture of its own");
            energy = 0;
            for (k = 0; k < H1_NKEYS; k += 5) key(k, 120);
            CHECK(energy / 44100 > 20000, "and sounds");
            for (k = 0; k < 4; k++) h1_midi(0xB0, (uint8_t)(20 + k), a & 1 ? 127 : 0);
            for (k = 0; k < H1_NKEYS; k += 5) key(k, 120);
            for (k = 0; k < 200 && eng_voices(); k++) go(100);
            CHECK(!eng_voices(), "and ends, wherever its knobs are");
        }
    }
    {                                            /* HOME on and off: the knobs, and a host's sliders, are the tape's */
        int lo, hi, z; const char *nm, *tx;
#define TAP(b) (h1_button(b, 1), go(60), h1_button(b, 0), go(60))
        opt[OPT_TSPEED] = TAPE_MID;
        h1_button(H1_BTN_HOME, 1); go(100);
        h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx);
        CHECK(hi == 100, "HOME just down: still the instrument's knob");
        h1_button(H1_BTN_HOME, 0); go(300);
        z = h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx);
        CHECK(z == TAPE_MID && hi != 100, "the tape on, with no button held: the slider is its speed");
        z = st.knob[st.inst][st.ip[st.inst].algo][0];
        h1_control_set(H1_ENC_K1, 0); go(1500);
        CHECK(opt[OPT_TSPEED] == 0 && eng_tape(0) < 0.6f, "and setting it slows the tape");
        h1_encoder(H1_ENC_K1, 3);
        CHECK(opt[OPT_TSPEED] == 3, "and so does the knob");
        CHECK(st.knob[st.inst][st.ip[st.inst].algo][0] == z, "and the instrument is left alone");
        TAP(H1_BTN_PLAY); go(1500);
        CHECK(eng_brake && eng_tape(0) == 0.0f, "PLAY with no loop stops the tape");
        TAP(H1_BTN_FX);
        CHECK(!eng_brake && h1_page() == PG_FX, "a page opens as ever, and the tape runs");
        h1_encoder(H1_ENC_K1, 1);
        CHECK(opt[OPT_TSPEED] == 3, "its knobs are the page's");
        TAP(H1_BTN_HOME);
        CHECK(h1_page() == PG_HOME, "HOME on a page still goes home");
        h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx);
        CHECK(hi != 100, "with the tape still on");
        h1_button(H1_BTN_HOME, 1); go(1100); h1_button(H1_BTN_HOME, 0); go(60);
        CHECK(opt[OPT_TSPEED] == TAPE_MID, "HOME held: the tape as it came");
        h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx);
        CHECK(hi != 100, "and letting go turns nothing off");
        TAP(H1_BTN_REC); key(5, 300); key(7, 300); TAP(H1_BTN_REC); go(200);
        TAP(H1_BTN_PLAY); go(1500);
        CHECK(eng_brake, "a loop runs: PLAY stops the tape under it");
        TAP(H1_BTN_HOME); go(1500);
        CHECK(!eng_brake && eng_tape(0) == 1.0f, "HOME: off, and it runs again");
        h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx);
        CHECK(hi == 100, "the knobs are the instrument's again");
        TAP(H1_BTN_PLAY); go(300);               /* the loop stopped */
        TAP(H1_BTN_HOME); TAP(H1_BTN_PLAY); go(100);
        CHECK(!eng_brake, "a loop standing still: PLAY starts it, tape on or not");
        TAP(H1_BTN_HOME);
    }
    {                                            /* POCKET's BEAT: its drums go with a held key, and stop with it */
        double off, on;
        h1_init(44100); go(200);
        h1_control_set(H1_ENC_PRESET, POCKET); h1_control_set(H1_ENC_ALGO, 0);
        h1_control_set(H1_ENC_K1 + 3, 0); go(300);
        h1_key(0, 1); go(1500);                  /* a kick, long gone */
        energy = 0; go(1000); off = energy;
        h1_key(0, 0); go(500);
        h1_control_set(H1_ENC_K1 + 3, 100); go(300);
        h1_key(0, 1); go(1500);
        energy = 0; go(1000); on = energy;
        CHECK(on > 100.0 * (off + 1.0), "BEAT up: the drums go along while a key is held");
        h1_key(0, 0); go(3500);
        energy = 0; go(500);
        CHECK(energy < on * 0.001, "and stop when it is let go");
    }
    printf("eight: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
