# The recordings in GUP

KEYS, TWANG, BARS, BREATH and KIT are built on recordings of real instruments. Every one of them is CC0: the people
who made them gave them to the public domain, so they can be used in anything, sold or not, with no
credit owed. They are credited here all the same.

This file is written by `tools/samples/build.py` from `tools/samples/sources.py`, with
`core/smp_data.c`. To change a recording, change the sources and run it again. (KIT's hits are
at the end, and `tools/samples/drums.py` cuts those.)

In the firmware the first four's come to 261,912 bytes: 104 cuts, 8-bit mu-law at 22.05 kHz.

## Libraries

| Library | By | Licence |
|---|---|---|
| [Karoryfer x bigcat Cello](https://github.com/sfzinstruments/karoryfer-bigcat.cello) | Karoryfer Samples and bigcat Instruments | CC0 1.0 |
| [Versilian Community Sample Library (VCSL)](https://github.com/sgossner/VCSL) | Versilian Studios LLC (Sam Gossner and contributors) | CC0 1.0 |
| [Shinyguitar](https://github.com/sfzinstruments/karoryfer.shinyguitar) | Karoryfer Samples | CC0 1.0 |
| [Discord SFZ GM Bank: 105 Sitar and 112 Shanai](https://github.com/sfzinstruments/Discord-SFZ-GM-Bank) | Dr. Narayan Bhagawan Raikar (the recordings), the Discord SFZ GM Bank contributors | CC0 (stated in each instrument's .sfz) |
| [Ganjo (SX six-string banjo)](https://github.com/sfzinstruments/ganjo) | itsclipping / sfzinstruments | CC0 1.0 |
| [Meatbass](https://github.com/sfzinstruments/karoryfer.meatbass) | Karoryfer Samples | CC0 1.0 |
| [jRhodes3c, in the Discord SFZ GM Bank's cut](https://github.com/sfzinstruments/jlearman.jRhodes3c) | Jeff Learman | CC0 1.0 |
| [VSCO 2: Community Edition](https://github.com/sgossner/VSCO-2-CE) | Versilian Studios LLC (Sam Gossner, Simon Dalzell and contributors) | CC0 1.0 |

## What is cut from what

A plucked bank keeps only the first tenth of a second of each note, with the string taken back out
of it: the pluck and the instrument's body. The firmware's own string model plays it back, tuned
to the recording's decay. A held bank keeps a note's start and a short stretch that repeats.

### TWANG BOW, and half of KEYS TAPES: a cello

`SMP_CELLO`, held, 10,210 bytes.

| Note | Recording | Library |
|---|---|---|
| 53.5 | [C2_mf_d.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer-bigcat.cello/master/Samples/sus/C2_mf_d.wav) | Karoryfer x bigcat Cello |
| 65.5 | [C3_mf_d.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer-bigcat.cello/master/Samples/sus/C3_mf_d.wav) | Karoryfer x bigcat Cello |
| 74.6 | [A3_mf_d.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer-bigcat.cello/master/Samples/sus/A3_mf_d.wav) | Karoryfer x bigcat Cello |
| 77.6 | [C4_mf_d.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer-bigcat.cello/master/Samples/sus/C4_mf_d.wav) | Karoryfer x bigcat Cello |

### TWANG HARP: a concert harp

`SMP_CONCERTHARP`, plucked, 13,230 bytes.

| Note | Recording | Library |
|---|---|---|
| 41.0 | [KSHarp_F2_f1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Composite%20Chordophones/Concert%20Harp/KSHarp_F2_f1.wav) | Versilian Community Sample Library (VCSL) |
| 55.0 | [KSHarp_G3_f1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Composite%20Chordophones/Concert%20Harp/KSHarp_G3_f1.wav) | Versilian Community Sample Library (VCSL) |
| 61.9 | [KSHarp_D4_f1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Composite%20Chordophones/Concert%20Harp/KSHarp_D4_f1.wav) | Versilian Community Sample Library (VCSL) |
| 68.9 | [KSHarp_A4_f1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Composite%20Chordophones/Concert%20Harp/KSHarp_A4_f1.wav) | Versilian Community Sample Library (VCSL) |
| 75.9 | [KSHarp_E5_f1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Composite%20Chordophones/Concert%20Harp/KSHarp_E5_f1.wav) | Versilian Community Sample Library (VCSL) |
| 85.9 | [KSHarp_D6_f1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Composite%20Chordophones/Concert%20Harp/KSHarp_D6_f1.wav) | Versilian Community Sample Library (VCSL) |

### TWANG NYLON: an acoustic guitar played softly

`SMP_GUITAR_SOFT`, plucked, 10,584 bytes.

| Note | Recording | Library |
|---|---|---|
| 45.0 | [a2_vl1_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a2_vl1_rr1_1.wav) | Shinyguitar |
| 57.0 | [a3_vl1_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a3_vl1_rr1_1.wav) | Shinyguitar |
| 69.0 | [a4_vl1_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a4_vl1_rr1_1.wav) | Shinyguitar |
| 81.0 | [a5_vl1_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a5_vl1_rr1_1.wav) | Shinyguitar |

### TWANG TWELVE: the same guitar played hard, strung here in pairs

`SMP_GUITAR_HARD`, plucked, 8,820 bytes.

| Note | Recording | Library |
|---|---|---|
| 45.1 | [a2_vl4_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a2_vl4_rr1_1.wav) | Shinyguitar |
| 57.0 | [a3_vl4_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a3_vl4_rr1_1.wav) | Shinyguitar |
| 69.1 | [a4_vl4_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a4_vl4_rr1_1.wav) | Shinyguitar |
| 81.0 | [a5_vl4_rr1_1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/acoustic/a5_vl4_rr1_1.wav) | Shinyguitar |

### TWANG SITAR

`SMP_SITAR`, plucked, 7,275 bytes.

| Note | Recording | Library |
|---|---|---|
| 48.1 | [Str08.flac](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/105-Sitar/Str08.flac) | Discord SFZ GM Bank: 105 Sitar and 112 Shanai |
| 60.1 | [Str15.flac](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/105-Sitar/Str15.flac) | Discord SFZ GM Bank: 105 Sitar and 112 Shanai |
| 72.1 | [Str22.flac](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/105-Sitar/Str22.flac) | Discord SFZ GM Bank: 105 Sitar and 112 Shanai |

### TWANG BANJO: a six-string banjo

`SMP_BANJO`, plucked, 7,936 bytes.

| Note | Recording | Library |
|---|---|---|
| 45.6 | [Banjo_Common - A3.wav](https://raw.githubusercontent.com/sfzinstruments/ganjo/main/Common/Banjo_Common%20-%20A3.wav) | Ganjo (SX six-string banjo) |
| 55.6 | [Banjo_Common - G4.wav](https://raw.githubusercontent.com/sfzinstruments/ganjo/main/Common/Banjo_Common%20-%20G4.wav) | Ganjo (SX six-string banjo) |
| 67.1 | [Banjo_Common - G5.wav](https://raw.githubusercontent.com/sfzinstruments/ganjo/main/Common/Banjo_Common%20-%20G5.wav) | Ganjo (SX six-string banjo) |
| 71.0 | [Banjo_Common - B5.wav](https://raw.githubusercontent.com/sfzinstruments/ganjo/main/Common/Banjo_Common%20-%20B5.wav) | Ganjo (SX six-string banjo) |

### TWANG KOTO: a dan tranh, the koto's Vietnamese sister

`SMP_KOTO`, plucked, 8,820 bytes.

| Note | Recording | Library |
|---|---|---|
| 47.1 | [B1_ff_1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Dan%20Tranh/Normal/B1_ff_1.wav) | Versilian Community Sample Library (VCSL) |
| 59.4 | [B2_ff_1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Dan%20Tranh/Normal/B2_ff_1.wav) | Versilian Community Sample Library (VCSL) |
| 72.9 | [C#4_ff_1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Dan%20Tranh/Normal/C%234_ff_1.wav) | Versilian Community Sample Library (VCSL) |
| 82.9 | [B4_ff_1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Dan%20Tranh/Normal/B4_ff_1.wav) | Versilian Community Sample Library (VCSL) |

### TWANG BASS: a double bass, plucked

`SMP_BASS`, plucked, 7,938 bytes.

| Note | Recording | Library |
|---|---|---|
| 33.0 | [a1_vl3_rr1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.meatbass/master/Samples/pizz/a1_vl3_rr1.wav) | Meatbass |
| 44.9 | [a2_vl3_rr1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.meatbass/master/Samples/pizz/a2_vl3_rr1.wav) | Meatbass |
| 56.9 | [a3_vl3_rr1.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.meatbass/master/Samples/pizz/a3_vl3_rr1.wav) | Meatbass |

### TWANG LAPSTEEL: an electric guitar, straight from its pickup

`SMP_ELECTRIC`, plucked, 8,820 bytes.

| Note | Recording | Library |
|---|---|---|
| 45.0 | [a2_vl3_rr1_2.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/electric/a2_vl3_rr1_2.wav) | Shinyguitar |
| 57.0 | [a3_vl3_rr1_2.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/electric/a3_vl3_rr1_2.wav) | Shinyguitar |
| 69.0 | [a4_vl3_rr1_2.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/electric/a4_vl3_rr1_2.wav) | Shinyguitar |
| 81.0 | [a5_vl3_rr1_2.wav](https://raw.githubusercontent.com/sfzinstruments/karoryfer.shinyguitar/master/Samples/electric/a5_vl3_rr1_2.wav) | Shinyguitar |

### KEYS GRAND: a concert grand piano

`SMP_GRAND`, plucked, 17,196 bytes.

| Note | Recording | Library |
|---|---|---|
| 36.1 | [JHPiano_Sus_Close_C2_vl3_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/JHPiano_Sus_Close_C2_vl3_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 48.1 | [JHPiano_Sus_Close_C3_vl3_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/JHPiano_Sus_Close_C3_vl3_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 58.2 | [JHPiano_Sus_Close_A#3_vl3_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/JHPiano_Sus_Close_A%233_vl3_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 66.1 | [JHPiano_Sus_Close_F#4_vl3_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/JHPiano_Sus_Close_F%234_vl3_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 72.1 | [JHPiano_Sus_Close_C5_vl3_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/JHPiano_Sus_Close_C5_vl3_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 84.1 | [JHPiano_Sus_Close_C6_vl3_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano%2C%20Steinway%20B/Sus/JHPiano_Sus_Close_C6_vl3_rr1.wav) | Versilian Community Sample Library (VCSL) |

### KEYS UPRIGHT: an upright piano, played hard

`SMP_UPRIGHT`, plucked, 12,125 bytes.

| Note | Recording | Library |
|---|---|---|
| 49.0 | [Player_vl2_rr1_C#2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl2_rr1_C%232.wav) | Versilian Community Sample Library (VCSL) |
| 61.0 | [Player_vl2_rr1_C#3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl2_rr1_C%233.wav) | Versilian Community Sample Library (VCSL) |
| 69.0 | [Player_vl2_rr1_A3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl2_rr1_A3.wav) | Versilian Community Sample Library (VCSL) |
| 77.1 | [Player_vl2_rr1_F4.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl2_rr1_F4.wav) | Versilian Community Sample Library (VCSL) |
| 85.2 | [Player_vl2_rr1_C#5.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl2_rr1_C%235.wav) | Versilian Community Sample Library (VCSL) |

### KEYS FELT: the same upright, barely touched

`SMP_FELT`, plucked, 6,615 bytes.

| Note | Recording | Library |
|---|---|---|
| 49.0 | [Player_vl1_rr1_C#2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl1_rr1_C%232.wav) | Versilian Community Sample Library (VCSL) |
| 69.0 | [Player_vl1_rr1_A3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl1_rr1_A3.wav) | Versilian Community Sample Library (VCSL) |
| 85.1 | [Player_vl1_rr1_C#5.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano%2C%20Knight/Sustains/Player_vl1_rr1_C%235.wav) | Versilian Community Sample Library (VCSL) |

### KEYS TINES: an electric piano, struck tines and all

`SMP_TINES`, held, 17,837 bytes.

| Note | Recording | Library |
|---|---|---|
| 45.6 | [A_040__E2_3.wav](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/005-Electric%20Piano%201/A_040__E2_3.wav) | jRhodes3c, in the Discord SFZ GM Bank's cut |
| 55.6 | [A_050__D3_3.wav](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/005-Electric%20Piano%201/A_050__D3_3.wav) | jRhodes3c, in the Discord SFZ GM Bank's cut |
| 67.6 | [A_062__D4_3.wav](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/005-Electric%20Piano%201/A_062__D4_3.wav) | jRhodes3c, in the Discord SFZ GM Bank's cut |
| 76.6 | [A_071__B4_4.wav](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/005-Electric%20Piano%201/A_071__B4_4.wav) | jRhodes3c, in the Discord SFZ GM Bank's cut |
| 86.6 | [A_081__A5_4.wav](https://raw.githubusercontent.com/sfzinstruments/Discord-SFZ-GM-Bank/master/Discord%20GM/Melodic/005-Electric%20Piano%201/A_081__A5_4.wav) | jRhodes3c, in the Discord SFZ GM Bank's cut |

### KEYS PIPES: a church organ

`SMP_PIPES`, held, 8,131 bytes.

| Note | Recording | Library |
|---|---|---|
| 53.6 | [Rode_Man3Open_C2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Edge-blown%20Aerophones/Pipe%20Organ/Loud/Rode_Man3Open_C2.wav) | Versilian Community Sample Library (VCSL) |
| 65.5 | [Rode_Man3Open_C3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Edge-blown%20Aerophones/Pipe%20Organ/Loud/Rode_Man3Open_C3.wav) | Versilian Community Sample Library (VCSL) |
| 77.5 | [Rode_Man3Open_C4.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Edge-blown%20Aerophones/Pipe%20Organ/Loud/Rode_Man3Open_C4.wav) | Versilian Community Sample Library (VCSL) |

### KEYS REEDS: a chromatic harmonica, played as a reed organ

`SMP_REEDS`, held, 7,903 bytes.

| Note | Recording | Library |
|---|---|---|
| 60.0 | [Hohner-Super64_Normal _C3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Free%20Aerophones/Harmonica-Hohner-Super64/Sustains/Normal/Hohner-Super64_Normal%20_C3.wav) | Versilian Community Sample Library (VCSL) |
| 67.0 | [Hohner-Super64_Normal _G3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Free%20Aerophones/Harmonica-Hohner-Super64/Sustains/Normal/Hohner-Super64_Normal%20_G3.wav) | Versilian Community Sample Library (VCSL) |
| 72.0 | [Hohner-Super64_Normal _C4.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Free%20Aerophones/Harmonica-Hohner-Super64/Sustains/Normal/Hohner-Super64_Normal%20_C4.wav) | Versilian Community Sample Library (VCSL) |

### BARS VIBES: a vibraphone, soft mallets

`SMP_VIBES`, held, 7,113 bytes.

| Note | Recording | Library |
|---|---|---|
| 62.5 | [Vibes_soft_A2_v2_rr1_Main.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Vibraphone/Soft%20Mallets/Vibes_soft_A2_v2_rr1_Main.wav) | Versilian Community Sample Library (VCSL) |
| 69.5 | [Vibes_soft_E3_v2_rr1_Main.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Vibraphone/Soft%20Mallets/Vibes_soft_E3_v2_rr1_Main.wav) | Versilian Community Sample Library (VCSL) |
| 79.6 | [Vibes_soft_D4_v2_rr1_Main.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Vibraphone/Soft%20Mallets/Vibes_soft_D4_v2_rr1_Main.wav) | Versilian Community Sample Library (VCSL) |
| 89.5 | [Vibes_soft_C5_v2_rr1_Main.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Vibraphone/Soft%20Mallets/Vibes_soft_C5_v2_rr1_Main.wav) | Versilian Community Sample Library (VCSL) |

### BARS MARIMBA

`SMP_MARIMBA`, held, 6,874 bytes.

| Note | Recording | Library |
|---|---|---|
| 53.6 | [Marimba_hit_Outrigger_C2_loud_01.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Marimba/Marimba_hit_Outrigger_C2_loud_01.wav) | Versilian Community Sample Library (VCSL) |
| 70.5 | [Marimba_hit_Outrigger_F3_loud_01.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Marimba/Marimba_hit_Outrigger_F3_loud_01.wav) | Versilian Community Sample Library (VCSL) |
| 84.5 | [Marimba_hit_Outrigger_G4_loud_01.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Marimba/Marimba_hit_Outrigger_G4_loud_01.wav) | Versilian Community Sample Library (VCSL) |
| 94.6 | [Marimba_hit_Outrigger_F5_loud_01.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Marimba/Marimba_hit_Outrigger_F5_loud_01.wav) | Versilian Community Sample Library (VCSL) |

### BARS GLOCK: a glockenspiel

`SMP_GLOCK`, held, 3,945 bytes.

| Note | Recording | Library |
|---|---|---|
| 79.1 | [glock_medium_G4_01.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Glockenspiel/glock_medium_G4_01.wav) | Versilian Community Sample Library (VCSL) |
| 96.2 | [glock_medium_C6_01.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Glockenspiel/glock_medium_C6_01.wav) | Versilian Community Sample Library (VCSL) |

### BARS XYLO: a xylophone

`SMP_XYLO`, held, 5,460 bytes.

| Note | Recording | Library |
|---|---|---|
| 67.2 | [Xylo_Medium_G3_ff_01_far.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Xylophone/Medium%20Mallets/Xylo_Medium_G3_ff_01_far.wav) | Versilian Community Sample Library (VCSL) |
| 79.1 | [Xylo_Medium_G4_ff_01_far.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Xylophone/Medium%20Mallets/Xylo_Medium_G4_ff_01_far.wav) | Versilian Community Sample Library (VCSL) |
| 91.2 | [Xylo_Medium_G5_ff_01_far.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Xylophone/Medium%20Mallets/Xylo_Medium_G5_ff_01_far.wav) | Versilian Community Sample Library (VCSL) |

### BARS TUBES: tubular bells

`SMP_TUBES`, held, 8,130 bytes.

| Note | Recording | Library |
|---|---|---|
| 69.6 | [chimes_E3_ff_rr2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Tubular%20Bells%201/chimes_E3_ff_rr2.wav) | Versilian Community Sample Library (VCSL) |
| 79.6 | [chimes_D4_ff_rr2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Tubular%20Bells%201/chimes_D4_ff_rr2.wav) | Versilian Community Sample Library (VCSL) |

### BARS THUMB: a Tanzanian kalimba

`SMP_THUMB`, held, 5,644 bytes.

| Note | Recording | Library |
|---|---|---|
| 66.1 | [MBira3_pluck_Main_C#3_k16_50_100_rr2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Plucked%20Idiophones/Kalimba%2C%20Tanzania/MBira3_pluck_Main_C%233_k16_50_100_rr2.wav) | Versilian Community Sample Library (VCSL) |
| 72.7 | [MBira3_pluck_Main_G3_k6_50_100_rr2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Plucked%20Idiophones/Kalimba%2C%20Tanzania/MBira3_pluck_Main_G3_k6_50_100_rr2.wav) | Versilian Community Sample Library (VCSL) |
| 83.1 | [MBira3_pluck_Main_F4_k21_50_100_rr2.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Plucked%20Idiophones/Kalimba%2C%20Tanzania/MBira3_pluck_Main_F4_k21_50_100_rr2.wav) | Versilian Community Sample Library (VCSL) |

### BARS GLASS: wine glasses, rubbed round the rim

`SMP_GLASS`, held, 5,757 bytes.

| Note | Recording | Library |
|---|---|---|
| 80.9 | [glass1_D#4_Slow_1_Main.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Friction%20Idiophones/Wine%20Glasses/Sustains/Slow/glass1_D%234_Slow_1_Main.wav) | Versilian Community Sample Library (VCSL) |
| 91.6 | [glass4_D5_Slow_2_Main.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Friction%20Idiophones/Wine%20Glasses/Sustains/Slow/glass4_D5_Slow_2_Main.wav) | Versilian Community Sample Library (VCSL) |

### BREATH FLUTE, and half of KEYS TAPES

`SMP_FLUTE`, held, 8,661 bytes.

| Note | Recording | Library |
|---|---|---|
| 65.5 | [LDFlute_susNV_C3_v1_1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Flute/susNV/LDFlute_susNV_C3_v1_1.wav) | VSCO 2: Community Edition |
| 77.6 | [LDFlute_susNV_C4_v1_1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Flute/susNV/LDFlute_susNV_C4_v1_1.wav) | VSCO 2: Community Edition |
| 86.6 | [LDFlute_susNV_A4_v1_1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Flute/susNV/LDFlute_susNV_A4_v1_1.wav) | VSCO 2: Community Edition |

### BREATH OCARINA: a clay ocarina

`SMP_OCARINA`, held, 7,659 bytes.

| Note | Recording | Library |
|---|---|---|
| 74.6 | [StdOcarina_Sus_A3.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Edge-blown%20Aerophones/Ocarina%2C%20Typical/Sustains/Sus/StdOcarina_Sus_A3.wav) | Versilian Community Sample Library (VCSL) |
| 81.6 | [StdOcarina_Sus_E4.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Edge-blown%20Aerophones/Ocarina%2C%20Typical/Sustains/Sus/StdOcarina_Sus_E4.wav) | Versilian Community Sample Library (VCSL) |
| 89.8 | [StdOcarina_Sus_C5.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Edge-blown%20Aerophones/Ocarina%2C%20Typical/Sustains/Sus/StdOcarina_Sus_C5.wav) | Versilian Community Sample Library (VCSL) |

### BREATH CLARINET

`SMP_CLARINET`, held, 7,257 bytes.

| Note | Recording | Library |
|---|---|---|
| 55.6 | [DCClar_susLong_D2_v2_rr1_sum.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Clarinet/susLong/DCClar_susLong_D2_v2_rr1_sum.wav) | VSCO 2: Community Edition |
| 67.5 | [DCClar_susLong_D3_v2_rr1_sum.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Clarinet/susLong/DCClar_susLong_D3_v2_rr1_sum.wav) | VSCO 2: Community Edition |
| 87.6 | [DCClar_susLong_A#4_v2_rr1_sum.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Clarinet/susLong/DCClar_susLong_A%234_v2_rr1_sum.wav) | VSCO 2: Community Edition |

### BREATH OBOE

`SMP_OBOE`, held, 9,952 bytes.

| Note | Recording | Library |
|---|---|---|
| 58.0 | [Oboe_Sus_A#2_v3_Main.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Oboe/Sus/Oboe_Sus_A%232_v3_Main.wav) | VSCO 2: Community Edition |
| 65.0 | [Oboe_Sus_F3_v3_Main.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Oboe/Sus/Oboe_Sus_F3_v3_Main.wav) | VSCO 2: Community Edition |
| 74.0 | [Oboe_Sus_D4_v3_Main.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Woodwinds/Oboe/Sus/Oboe_Sus_D4_v3_Main.wav) | VSCO 2: Community Edition |

### BREATH SAX: a tenor saxophone

`SMP_SAX`, held, 10,546 bytes.

| Note | Recording | Library |
|---|---|---|
| 48.0 | [BrettTenor_NV_Main_C2_vl2_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Reed%20Aerophones/Tenor%20Saxophone/Non-Vibrato/BrettTenor_NV_Main_C2_vl2_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 58.0 | [BrettTenor_NV_Main_A#2_vl2_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Reed%20Aerophones/Tenor%20Saxophone/Non-Vibrato/BrettTenor_NV_Main_A%232_vl2_rr1.wav) | Versilian Community Sample Library (VCSL) |
| 72.0 | [BrettTenor_NV_Main_C4_vl2_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Aerophones/Reed%20Aerophones/Tenor%20Saxophone/Non-Vibrato/BrettTenor_NV_Main_C4_vl2_rr1.wav) | Versilian Community Sample Library (VCSL) |

### BREATH TRUMPET

`SMP_TRUMPET`, held, 9,554 bytes.

| Note | Recording | Library |
|---|---|---|
| 53.0 | [Sum_SHTrumpet_sus_F2_v3_rr1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/Trumpet/sus/Sum_SHTrumpet_sus_F2_v3_rr1.wav) | VSCO 2: Community Edition |
| 63.0 | [Sum_SHTrumpet_sus_D#3_v3_rr1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/Trumpet/sus/Sum_SHTrumpet_sus_D%233_v3_rr1.wav) | VSCO 2: Community Edition |
| 74.0 | [Sum_SHTrumpet_sus_D4_v3_rr1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/Trumpet/sus/Sum_SHTrumpet_sus_D4_v3_rr1.wav) | VSCO 2: Community Edition |

### BREATH MUTED: a trumpet with a harmon mute

`SMP_MUTED`, held, 5,700 bytes.

| Note | Recording | Library |
|---|---|---|
| 60.0 | [Sum_SHTrumpet_harmonM-sus_C3_v3_rr1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/Trumpet/harmonM-sus/Sum_SHTrumpet_harmonM-sus_C3_v3_rr1.wav) | VSCO 2: Community Edition |
| 74.0 | [Sum_SHTrumpet_harmonM-sus_D4_v3_rr1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/Trumpet/harmonM-sus/Sum_SHTrumpet_harmonM-sus_D4_v3_rr1.wav) | VSCO 2: Community Edition |

### BREATH HORN: a French horn

`SMP_HORN`, held, 6,012 bytes.

| Note | Recording | Library |
|---|---|---|
| 55.0 | [MOHorn_sus_G1_v2_1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/F%20Horn/sus/MOHorn_sus_G1_v2_1.wav) | VSCO 2: Community Edition |
| 65.0 | [MOHorn_sus_F2_v2_1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/F%20Horn/sus/MOHorn_sus_F2_v2_1.wav) | VSCO 2: Community Edition |
| 72.0 | [MOHorn_sus_C3_v2_1.wav](https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/Brass/F%20Horn/sus/MOHorn_sus_C3_v2_1.wav) | VSCO 2: Community Edition |

## KIT's hits

KIT's kits are picked from one pool of recorded hits, single strokes from the Versilian
Community Sample Library (CC0 1.0, credited above), and electronic ones made for this firmware. `tools/samples/drums.py` cuts them from
`sources.DRUMS` into `core/kit_data.c`: 37 hits, about 55,589 bytes, 4-bit ADPCM at the rate
each one's top allows. A ringing hit keeps its start and a short stretch that repeats.

| Hit | What it is | Kept | Recording |
|---|---|---|---|
| `VZ_KICK` | a drum kit's kick, beater click and all | 16 kHz, 230 ms | [bdrum_muted_ff_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Bass%20Drum%203%20-%20Legacy/bdrum_muted_ff_rr1.wav) |
| `VZ_SNAP` | a modern snare drum | 22.05 kHz, 200 ms | [Snare3M_HitSN_v4_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Snare%20Drum%2C%20Modern%202/Snare3M_HitSN_v4_rr1_Mid.wav) |
| `VZ_DUSTY` | the same snare, squashed, in a small room | 22.05 kHz, 230 ms | [Snare3M_HitSN_v4_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Snare%20Drum%2C%20Modern%202/Snare3M_HitSN_v4_rr1_Mid.wav) |
| `VZ_CROSS` | the same drum's cross-stick | 22.05 kHz, 60 ms | [Snare3M_Xstick_v2_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Snare%20Drum%2C%20Modern%202/Snare3M_Xstick_v2_rr1_Mid.wav) |
| `VZ_TOM` | a floor tom, sticks | 16 kHz, 260 ms | [TomL_HitS_v4_rr2_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Tom%202/Stick/TomL_HitS_v4_rr2_Mid.wav) |
| `VZ_RACK` | a rack tom, sticks | 16 kHz, 220 ms | [TomH_HitS_v3_rr2_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Tom%201/Stick/TomH_HitS_v3_rr2_Mid.wav) |
| `VZ_OPEN` | a hi-hat, open | 32 kHz, 260 ms | [HiHat_HitOC_rr5_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Hi-Hat%20Cymbal/HiHat_HitOC_rr5_Mid.wav) |
| `VZ_CRISP` | a hi-hat, closed, only its top, driven | 32 kHz, 60 ms | [HiHat_HitC_v4_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Hi-Hat%20Cymbal/HiHat_HitC_v4_rr1_Mid.wav) |
| `VZ_AIR` | a hi-hat, open, only its top, driven | 32 kHz, 240 ms | [HiHat_HitO_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Hi-Hat%20Cymbal/HiHat_HitO_rr1_Mid.wav) |
| `VZ_NINE` | a house snare | 22.05 kHz, 190 ms | made by `drums.py` |
| `VZ_CRACK` | an electronic snare | 22.05 kHz, 150 ms | made by `drums.py` |
| `VZ_BURST` | an electronic clap, and the room after it | 22.05 kHz, 230 ms | made by `drums.py` |
| `VZ_TICK` | an electronic hat | 32 kHz, 50 ms | made by `drums.py` |
| `VZ_SIZZLE` | an electronic open hat | 32 kHz, 180 ms | made by `drums.py` |
| `VZ_RIMSHOT` | an electronic rim | 22.05 kHz, 45 ms | made by `drums.py` |
| `VZ_BLOCK` | an electronic cowbell | 22.05 kHz, 120 ms | made by `drums.py` |
| `VZ_TUMBA` | a tumba, the low conga | 11.025 kHz, 220 ms | [Tumba_HitN_v4_rr1_Sum.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Conga/Tumba_HitN_v4_rr1_Sum.wav) |
| `VZ_QUINTO` | a quinto, the high conga | 16 kHz, 170 ms | [Quinto_HitN_v3_rr1_Sum.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Conga/Quinto_HitN_v3_rr1_Sum.wav) |
| `VZ_BONGO` | a bongo | 16 kHz, 120 ms | [BongoH_Hit1_v2_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Bongos/BongoH_Hit1_v2_rr1_Mid.wav) |
| `VZ_CAJON` | a cajon | 16 kHz, 140 ms | [Cajon_hit1_f_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Cajon/Cajon_hit1_f_rr1.wav) |
| `VZ_CLAP` | hands clapping | 22.05 kHz, 140 ms | [Clap_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Claps/Clap_rr1.wav) |
| `VZ_CABASA` | a cabasa | 22.05 kHz, 60 ms | [Cabasa1_Hit_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Cabasa/Cabasa1_Hit_rr1_Mid.wav) |
| `VZ_CLAVE` | claves | 22.05 kHz, 50 ms | [Claves1_Hit_v3_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Claves/Claves1_Hit_v3_rr1_Mid.wav) |
| `VZ_COWBELL` | a cowbell | 22.05 kHz, 100 ms | [Cowbell2_Normal_v3_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Cowbells/Cowbell2_Normal_v3_rr1_Mid.wav) |
| `VZ_TAMB` | a tambourine | 22.05 kHz, 130 ms | [Tamb1_Hit_v2_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Tambourine%201/Tamb1_Hit_v2_rr1_Mid.wav) |
| `VZ_SHAKER` | a shaker | 22.05 kHz, 90 ms | [Mid_ShakerHighFaster_Down_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Shaker%2C%20Small/Mid_ShakerHighFaster_Down_rr1.wav) |
| `VZ_TIMP` | a kettledrum | 11.025 kHz, 176 ms | [Timpani3_Hit_v3_rr2_Sum.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Timpani%201/Hit/Timpani3_Hit_v3_rr2_Sum.wav) |
| `VZ_BASSDRUM` | a concert bass drum | 8 kHz, 380 ms | [bassdrum_hit_ff.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Bass%20Drum%202/bassdrum_hit_ff.wav) |
| `VZ_SNARE` | a rope-tension snare drum | 22.05 kHz, 150 ms | [RopeSnare_hi_sn_Main_vl4_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Snare%20Drum%2C%20Rope%20Tension/Hi/RopeSnare_hi_sn_Main_vl4_rr1.wav) |
| `VZ_STICK` | the same drum's rim | 22.05 kHz, 45 ms | [RopeSnare_sidestick_Main_vl2_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Membranophones/Struck%20Membranophones/Snare%20Drum%2C%20Rope%20Tension/RopeSnare_sidestick_Main_vl2_rr1.wav) |
| `VZ_CYMBAL` | a suspended cymbal | 22.05 kHz, 380 ms | [susCymb1_hit_fff1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Suspended%20Cymbal%201/susCymb1_hit_fff1.wav) |
| `VZ_TRIANGLE` | a triangle | 22.05 kHz, 46 ms | [Triangle3_HitM_v1_rr2_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Triangles/Triangle3_HitM_v1_rr2_Mid.wav) |
| `VZ_WOODBLOCK` | a woodblock | 22.05 kHz, 45 ms | [wood_click_ff.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Woodblock/wood_click_ff.wav) |
| `VZ_SLAP` | a slapstick | 22.05 kHz, 55 ms | [slapstick_rr1.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Slapstick/slapstick_rr1.wav) |
| `VZ_BRAKE` | a brake drum, hammered | 16 kHz, 90 ms | [BrakeDrum1_Hammer_v3_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Brake%20Drum/BrakeDrum1_Hammer_v3_rr1_Mid.wav) |
| `VZ_ANVIL` | an anvil | 22.05 kHz, 65 ms | [Anvil_Hit2_v3_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Anvil/Anvil_Hit2_v3_rr1_Mid.wav) |
| `VZ_HAT` | a hi-hat, closed | 32 kHz, 60 ms | [HiHat_HitC_v3_rr1_Mid.wav](https://raw.githubusercontent.com/sgossner/VCSL/master/Idiophones/Struck%20Idiophones/Hi-Hat%20Cymbal/HiHat_HitC_v3_rr1_Mid.wav) |
