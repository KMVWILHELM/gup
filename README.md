# GUP: custom firmware for the M-VAVE FM-1 synth

**[Play it in your browser](https://kmvwilhelm.github.io/gup-fm1-firmware/)**, no FM-1 needed. Free, open source and [installed from your browser](https://thefirmwarehub.com/firmware/gup/): eight instruments, eight or nine variations each, and an animated picture that
changes with every one of them.

<p><img src="docs/img/splash.png" width="240" alt="A guppy blowing bubbles over the name GUP"></p>

**GUP is a modified version of [h1](https://github.com/jakehandy/h1) by Jake Handy (MIT).** Its engine, sequencer,
effects, drawing and the start of the TWANG instrument are h1's. It is not an h1 release, and Jake Handy has not reviewed it.
If you like GUP, try [h1](https://github.com/jakehandy/h1) too.

**The nod.** GUP was made by fans of Teenage Engineering's OP-1 and Pocket Operators, and of the idea that a small synth
should be fun to look at. The POCKET instrument is our hat tip. Every sound, picture and name in GUP is its own or
credited below. GUP is not made, endorsed by or connected with Teenage Engineering.

> **GUP is new.** It passes its tests and runs in a browser simulator, and 1.1.1 has been installed on one real FM-1, over the official V15, and taken off again.

<p><img src="docs/img/keys.webp" width="180" alt="KEYS"> <img src="docs/img/twang.webp" width="180" alt="TWANG"> <img src="docs/img/bars.webp" width="180" alt="BARS"> <img src="docs/img/breath.webp" width="180" alt="BREATH"> <img src="docs/img/swarm.webp" width="180" alt="SWARM"> <img src="docs/img/volt.webp" width="180" alt="VOLT"> <img src="docs/img/pocket.webp" width="180" alt="POCKET"> <img src="docs/img/kit.webp" width="180" alt="KIT"></p>

| | Sound | Knobs |
|---|---|---|
| **KEYS** | pianos, an electric piano, organs, reeds, a tape keyboard and a sliding lead | DAMP, TOUCH, TREM, AGE |
| **TWANG** | plucked strings, a lap steel guitar and a bowed cello | DAMP, PICK, TONE, BUZZ |
| **BARS** | mallets, bells, a steel drum, a kalimba and wine glasses | RING, MALLET, MOTOR, ROLL |
| **BREATH** | a flute, an ocarina, reeds and brass | AIR, LIP, VIB, GROWL |
| **SWARM** | five voices on every note, as a crowd of creatures | SPREAD, WANDER, LIGHT, STING |
| **VOLT** | bent, broken digital sounds, as an electric ring | BEND, SHOCK, TEAR, CLOCK |
| **POCKET** | eight tiny machines, each filling the screen; BEAT plays each one's own drums while a key is held | TONE, SNAP, BITS, BEAT |
| **KIT** | eight drum kits, house and dusty sampled ones among them | TUNE, DECAY, LOOSE, CRUSH |

- **Pick sounds on the keys.** Hold SEL: the first eight white keys are the instruments, the next eight the variations.
- **The tape.** Press HOME and the four knobs are speed, wow, warmth and stop time for everything you play. PLAY stops the tape. Press HOME again for the instrument's own knobs.
- **Surprises.** There is something hidden in every instrument. EGGS on the SETUP page turns them off.
- **Lights.** Ripples run out along the keys from each note you play. LEDS on the SETUP page changes that.
- **From h1:** the loop recorder with layers and songs, the step sequencer, the arpeggiator, the effects, USB audio and MIDI.
- KEYS, TWANG and SWARM have a ninth variation. Turn ALGORITHM past REEDS, BOW or MOTHS to find it.
- **KEYS SLIDE and TWANG LAPSTEEL.** Hold a key and press another: the note slides to it. Press them together and they are a chord,
  and on LAPSTEEL a whole chord slides to the next.

## Install

- **Back up first.** Presets, projects and samples saved by the firmware you are leaving may be lost. The Firmware Hub's
  notes on this are [here](https://thefirmwarehub.com/kb/#data).
- GUP is community firmware with no warranty. You install it at your own risk. It has nothing to do with M-VAVE.
- It is for the M-VAVE FM-1 only, not the SMK-37, with either flash chip. If the FM-1 runs something older than the
  official V15, update it to V15 with M-VAVE's updater first.

Press **Install** on GUP's card at [The Firmware Hub](https://thefirmwarehub.com). To install a build of your own, run
`python3 tools/build_installer.py app/build/gup.fwsc VERSION install-GUP.html`, open the page it writes in Chrome or
Edge with the FM-1 connected over USB, and press **Install**. Or, from a terminal:

```
pip3 install mido python-rtmidi
python3 base/tools/fm1_install.py app/build/gup.fwsc
```

## Leave GUP again

The package carries an update loader, so other installers can replace GUP. For another custom firmware, press **Install**
on its card at [The Firmware Hub](https://thefirmwarehub.com). For the official firmware, press **Back to official V15**
in the Hub's [Official firmware](https://thefirmwarehub.com/#official) box.

## If something goes wrong

- **An install stopped halfway:** connect the FM-1 again and press Install again.
- **GUP doesn't start:** after two failed starts it comes up in SAFE MODE. There is no sound, but USB works, so GUP,
  another firmware or V15 can be installed.
- **Nothing reaches it:** see the Hub's [rescue page](https://thefirmwarehub.com/tools/rescue/).

## USB audio and MIDI

Plug the FM-1 into a computer or a phone with a USB cable that carries data. It shows up as one
device with two parts.

**Audio.** An audio input, like a USB microphone, with ten channels at 44.1 kHz. Pick the FM-1 as the
input in a DAW, a recording app or the system's sound settings, and record. Nothing plays back through
it: the FM-1 isn't a sound card for the computer.

| Channels | What's on them |
|---|---|
| 1-2 | The whole mix at the MASTER volume, the same as the speaker |
| 3-4 | Stem 1: the instrument of the first layer in the layer view |
| 5-6 | Stem 2: the instrument of the next layer on another instrument |
| 7-8 | Stem 3: the next one again |
| 9-10 | Stem 4: everything else |

Each stem is an instrument at its own volume and MASTER, dry: ECHO, SPACE, TONE, the metronome and
the cue voice are only on 1-2, because they run over the whole mix. With fewer than three instruments
on the loop's layers, the instrument in hand takes the next free stem, so without LAYERS what you
play is on 3-4. Two layers on the same instrument share its stem. A layer keeps its stem while muted, so a take
in a DAW keeps its tracks; a layer with no notes left takes none. A recording app that wants stereo
takes channels 1 and 2. To split a ten-channel file into five stereo ones, run
`python3 tools/h1_stems.py REC.wav --split OUTDIR`.

**MIDI in,** over USB or the TRS jack, on any channel (or the one CHAN on the MIDI page picks):

- Notes play the instrument in hand at their velocity, about 20 dB from the softest to the hardest,
  and darker the softer they are. The FM-1's own keys play at full.
- CC 20 to 23 turn the four knobs. CC 123 stops every note.
- Off until you turn them on, on the MIDI page: pitch bend (BEND, 2 or 12 semitones), the mod wheel
  (WHEEL, deeper live modulation) and a sustain pedal (PEDAL, CC 64).
- The loop and the step sequencer record the velocity and play it back.

**MIDI out,** over USB only, on channel 1 (or CHAN's):

- The notes of the keys, the arpeggiator and the sequencer, so a DAW can record what you play as
  MIDI, or GUP can play another synth.
- CC 20 to 23 as the four knobs turn.
- A note that came in over MIDI isn't sent back out, so a DAW that echoes its input doesn't loop.

**The loop as a MIDI file.** Send GUP the SysEx message `F0 7D 68 31 4C F7` over USB-MIDI and it sends
the loop back as SysEx (the screen says `SENDING LOOP`, then `LOOP SENT`). Save what comes back to a
`.syx` file and run `python3 tools/h1_loop_mid.py loop.syx loop.mid`: one track a layer, at the loop's
tempo and meter. If the loop changes while it goes out, the screen says `LOOP CHANGED` and nothing is
kept; ask again.

**A USB keyboard, with no computer.** Hold **OCT −** and **OCT +** together for a second and the USB
port turns host: plug in a USB-MIDI keyboard or controller and play GUP from it. The screen shows its
name when it connects. The FM-1 gives the port no power, so the keyboard needs its own, or goes through
a powered hub or a powered OTG adapter. While it's a host there's no computer: no USB audio and no MIDI
to a DAW. Hold both again to go back. It's never kept, so the FM-1 always starts as a USB device.

## Hotkeys

| Control | What it does |
|---|---|
| PRESETS | Instrument |
| ALGORITHM | One of the instrument's eight algorithms. Each keeps its own four knob settings |
| KNOB 1–4 | Home screen: the instrument's four live modulations. Settings page: its four columns |
| SELECT | Home screen: tempo. Settings page: next page. Writing steps: moves the cursor |
| FX SEL ENV LFO GLO ARP SEQ | Open that settings page. Press it again, or HOME, to go back. SELECT goes on past SEQ to the MIDI, SETUP and PLAY pages |
| REC / PLAY | Loop: REC arms a take, again closes it, again overdubs. PLAY stops and starts it, and the loop is kept through a power-off. Step: REC turns step-write on and off, PLAY runs the pattern |
| EDIT | Pins the knob strip on the home screen. On a settings page: back home with the strip up. Writing steps: leaves a rest |
| OCT − / + | Octave, two each way. Press both for the middle octave |
| MASTER | Volume of everything. A ring in the middle of the screen shows it while it turns, marked GLOBAL |
| hold EDIT, turn MASTER or SELECT | Volume of the instrument in hand. The same ring, marked INSTRUMENT. MASTER sets it to where the knob stands, SELECT moves it a step a click. Holding EDIT alone shows where it stands |
| hold SEQ | Swap LOOP and STEP |
| hold GLO | Metronome: CLICK REC, CLICK ON, CLICK OFF |
| SEQ + REC | LAYERS on and off (on by default): with it on, each take keeps its own instrument, algorithm and settings |
| hold REC | Clear the loop or the pattern. With LAYERS on: clear what was recorded on the instrument in hand. Keep holding to three seconds and the screen asks `TAP REC: CLEAR ALL`: tap REC within three seconds to clear everything, or any other button to keep it |
| hold PLAY | With LAYERS on: the layer view. The white keys are the layers: tap one to mute it, hold one to solo it, hold one and turn SELECT for its volume, hold one and press REC to clear it. A quick tap of PLAY still stops and starts |
| hold PLAY, press OCT+ / OCT- / EDIT | SONG: OCT+ makes a part of the layers heard now (up to 16), OCT- takes the last part off, EDIT turns the song on and off. On, the loop plays one part a pass, in order, round and round |
| hold SEL, press a white key | The first eight keys pick the instrument, the next eight its variation |
| HOME, on the home screen | The tape on, and off again. With it on, KNOB 1–4 are its SPEED, WOW, WARMTH and STOP time. They stay as you leave them |
| PLAY, with the tape on | Stop the tape, and start it again. If a recorded loop is standing still, start the loop |
| hold HOME | Put the tape back to normal |
| hold HOME, press REC | Silence everything |
| hold OCT − and OCT + | USB host for a keyboard, or back to the computer (a tap of both is the middle octave) |
| hold SAVE | Reset the algorithm in hand: its four knobs go back to how they came (everything else saves by itself) |
| hold SAVE for two seconds | Reset this instrument: every algorithm's knobs, and its FX, ENV, LFO and ARP pages |
| hold SAVE for four seconds | Reset every instrument, and the KEYS and GLOBAL pages. The sequencer and what it holds are left alone |

A button with a hold does its tap when you let go, so holding SEQ or GLO never opens the page, and
holding EDIT never pins the strip.

MASTER is one knob for two volumes, and it can only say where it stands. After you have turned it
with EDIT held it is no longer where the volume of everything was left, so that volume stays put
until you turn MASTER, without EDIT, back through it. Until then the ring shows the volume that is
held, and a small dot outside the ring shows where the knob is.

On the SEQ page or while writing steps (or always, with LEDS on the SETUP page set to SEQ), the sixteen white keys light as the pattern, left to right: lit where
there are notes, with the playing step flipped. Up to sixteen steps each key is a step, up to
thirty-two each key is two. A step holds up to eight notes. With LEDS set to SCALE, the keys in the
KEYS page's scale are lit instead (the roots, on CHROM), a played one goes dark, and the steps stay off the keys.

**The PLAY page** (SELECT on past SETUP) is for playing out. Each setting starts as before.

| Knob | Setting | What it does |
|---|---|---|
| 1 | FX | EACH (as before) or ALL: every instrument gets the FX of the one in hand, and a change on the FX page goes to all of them, so changing instrument (or a layer on another) no longer changes the echo or the space |
| 2 | MAX VOL | A cap on MASTER, 100% down to 20%: MASTER all the way up gives what it gave at that place, so the FM-1 can be handed to someone without it getting loud |
| 3 | KEY VEL | The velocity the FM-1's own keys play at: 127 as before, or down to 32, to sit with an external keyboard's softer notes |
| 4 | TRANSP | The panel's keys up or down to 12 semitones. Scale and root stay on the keys you play, so a shape you know plays in another key |

The four knobs belong to the algorithm. Turn ALGORITHM and they stand where you last left them on
that algorithm, not where they were on the one before. The settings pages and the instrument's
volume belong to the instrument: the volume is saved with it, and resetting the instrument puts it
back to full.

**LAYERS** gives the sequencer more than one instrument, and it's on unless you turn it off with
SEQ + REC. Record a loop, change the instrument (or just its knobs), press REC and play over it:
that take is a new layer. Changing the instrument over a loop says `REC: NEW LAYER`, each take
says `LAYER 2`, `LAYER 3` and so on, and a dot for each layer sits by the loop's progress line. A
take started over a stopped loop joins it, and nothing is erased until you hold REC. Steps work
the same way: each run of step-write is a layer.

Each layer keeps its own instrument, algorithm, four knobs, ENV and LFO, as they stood when its
take ended. Record a bass on KEYS, turn KEYS into a pad and record over it: the bass stays a bass.
Up to sixteen layers. The effects are one chain that follows the instrument in hand, and the
instrument's volume is shared by its layers (hold EDIT and turn MASTER or SELECT to sit one
instrument under another). The eight voices are shared by all the layers, and a step holds eight
notes in all. With the ARP on, the loop records the notes the arpeggiator played.
A loop is 1 to 128 bars (BARS on the SEQ page) and holds 1,024 notes across all its layers; a note
that doesn't fit says `LOOP FULL` on the screen instead of going missing. With LAYERS on and a loop
recorded, BARS is the next take's length. Longer than the loop: the loop repeats itself out to it
first, so a 2-bar drum take sits under the 8-bar chords you record next. Shorter: the take closes
itself once it is that long and repeats over the whole loop, so a 2-bar pattern goes under a 16-bar
melody without playing it eight times. The picture is
the instrument in hand. With LAYERS off, everything recorded plays on the instrument in hand.
The SEQ page's top line scrolls through the sequencer hotkeys and shows which way LAYERS is set.

The loop is saved as soon as a take is closed, while it goes on playing, and comes back after a
restart (power off a second or two after closing a take; a long loop takes a little longer). A loop
left playing has room for dozens of takes this way (three, once it passes about 600 notes); stopping it
with PLAY clears the space again. The
instrument in hand and its knobs save once nothing is sounding. The step pattern and every instrument's settings save by themselves.

**SONG** makes parts of the layers and plays them one after another. In the layer view (PLAY held),
mute the layers a part should leave out and press OCT+: that is a part. Make up to sixteen, then press
EDIT to turn the song on. The loop plays one part a pass, the next as it comes round, and the last goes
back to the first. OCT- takes the last part off. The view's title says `SONG 2/4` while it plays. With
the song on, the part says what is heard (a solo still wins); a layer recorded after the parts were
made plays in all of them. The parts are saved with the loop, and CLEAR ALL clears them. In STEP the
same, a part a time round the pattern.

In the simulator: <kbd>A</kbd>–<kbd>'</kbd> are the white keys from F and <kbd>W</kbd> <kbd>E</kbd> <kbd>R</kbd> <kbd>Y</kbd> <kbd>U</kbd> <kbd>O</kbd> <kbd>P</kbd> <kbd>[</kbd>
the black keys. <kbd>Z</kbd> <kbd>X</kbd> change the octave, <kbd>←</kbd> <kbd>→</kbd> change the
instrument, and <kbd>↑</kbd> <kbd>↓</kbd> change the algorithm. <kbd>1</kbd>–<kbd>4</kbd> turn a knob
up, or down with <kbd>Shift</kbd>.

## For developers

```
core/    the whole firmware: portable C99, no libc, no malloc
app/     the device: fm1-base's app, a thin pass-through to core/
base/    fm1-base (a git submodule, with felucca-bsp inside it)
port/    other builds of the same core: host (pictures, WAVs), rfm1 (the browser simulator)
tests/   the tests
```

- Clone with `git clone --recurse-submodules`.
- `./build.sh` builds `app/build/gup.fwsc`, a development build with identity `FM-1_48700`. It needs JieLi's toolchain
  and the AC79 SDK (see `base/README.md`). `./build.sh --release X.Y.Z` builds the release package, `FM-1_487XXYYZZ`.
- `sh tests/run_tests.sh` runs the tests and `sh tests/run_fuzz.sh` the crash hunt.
- `tools/build_rfm1.sh X.Y.Z` builds `dist/gup.rfm1` for the
  [FM-1 browser simulator](https://github.com/jakehandy/fm1-browser-simulator).
- `python3 tools/guide_media.py` and `python3 tools/hub_card.py` draw the pictures in `docs/img` from the build.
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) and [docs/RESEARCH.md](docs/RESEARCH.md) are h1's notes on the code and
  the hardware. [docs/RELEASE-CHECKLIST.md](docs/RELEASE-CHECKLIST.md) is what to do before a release.

## Licence

GUP is [MIT](LICENSE), as h1 is. Its recorded sounds are public domain (CC0), and
[docs/SAMPLES.md](docs/SAMPLES.md) credits each one.

The firmware package also contains [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp), which come from [Felucca](https://github.com/hugelton/Felucca)
by Leo Kuroshita, Hügelton Instruments. Both are MPL-2.0, unchanged, and their source is the `base` submodule. Their
notices are in `base/LICENSING.md` and `base/bsp/NOTICE`.

M-VAVE and FM-1 are trademarks of their owners, as are Teenage Engineering, OP-1 and Pocket Operator. GUP is not affiliated with
M-VAVE or Teenage Engineering.
