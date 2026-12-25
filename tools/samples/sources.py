"""Where h1's recordings come from, and what each bank is cut from.

Every source is CC0 (public domain dedication): free to use in anything, commercial or not, with no
credit owed. They are credited anyway, in docs/SAMPLES.md, which tools/samples/build.py writes from this
file.
"""

VCSL = "https://raw.githubusercontent.com/sgossner/VCSL/master/"
SFZ = "https://raw.githubusercontent.com/sfzinstruments/"

LIBRARIES = {
    "vsco": dict(
        name="VSCO 2: Community Edition",
        by="Versilian Studios LLC (Sam Gossner, Simon Dalzell and contributors)",
        licence="CC0 1.0",
        url="https://github.com/sgossner/VSCO-2-CE"),
    "own": dict(
        name="Made for this firmware",
        by="synthesized by tools/samples/drums.py",
        licence="MIT, with the rest of it",
        url="https://github.com/jakehandy/h1"),
    "vcsl": dict(
        name="Versilian Community Sample Library (VCSL)",
        by="Versilian Studios LLC (Sam Gossner and contributors)",
        licence="CC0 1.0",
        url="https://github.com/sgossner/VCSL"),
    "cithara": dict(
        name="Cithara Barbarica",
        by="Karoryfer Samples / sfzinstruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/cithara-barbarica"),
    "erhu": dict(
        name="AliExpress Erhu",
        by="Karoryfer Samples / sfzinstruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/aliexpress-erhu"),
    "squid": dict(
        name="Squidpipes",
        by="Karoryfer Samples (Karoryfer Lecolds)",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer.squidpipes"),
    "cello": dict(
        name="Karoryfer x bigcat Cello",
        by="Karoryfer Samples and bigcat Instruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer-bigcat.cello"),
    "meatbass": dict(
        name="Meatbass",
        by="Karoryfer Samples",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer.meatbass"),
    "shiny": dict(
        name="Shinyguitar",
        by="Karoryfer Samples",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/karoryfer.shinyguitar"),
    "ganjo": dict(
        name="Ganjo (SX six-string banjo)",
        by="itsclipping / sfzinstruments",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/ganjo"),
    "rhodes": dict(
        name="jRhodes3c, in the Discord SFZ GM Bank's cut",
        by="Jeff Learman",
        licence="CC0 1.0",
        url="https://github.com/sfzinstruments/jlearman.jRhodes3c"),
    "gm": dict(
        name="Discord SFZ GM Bank: 105 Sitar and 112 Shanai",
        by="Dr. Narayan Bhagawan Raikar (the recordings), the Discord SFZ GM Bank contributors",
        licence="CC0 (stated in each instrument's .sfz)",
        url="https://github.com/sfzinstruments/Discord-SFZ-GM-Bank"),
}


def vcsl(path):
    return ("vcsl", VCSL + path)


def sfz(lib, repo, path):
    return (lib, SFZ + repo + "/" + path)


def folk(n):
    return vcsl(f"Chordophones/Composite Chordophones/Folk Harp/EWHarp_Normal_{n}_v3_RR1.wav")


def concert(n):
    return vcsl(f"Chordophones/Composite Chordophones/Concert Harp/KSHarp_{n}.wav")


def psal(n, rr):
    return vcsl(f"Chordophones/Zithers/Psaltery, Bowed and Plucked/Pluck/BowedPsaltery_{n}_Main_Pluck_rr{rr}.wav")


def organ(n, near):
    return vcsl(f"Aerophones/Edge-blown Aerophones/Renaissance Organ/8'/RenOrgan_8foot_Room_{n}_rr1.wav") + (near,)


def tranh(n):
    return vcsl(f"Chordophones/Zithers/Dan Tranh/Normal/{n}_ff_1.wav")


def cith(n):
    return sfz("cithara", "cithara-barbarica/main", f"Samples/finger/cithara_{n}_finger_rr1.wav")


def erhu(n, near):
    return sfz("erhu", "aliexpress-erhu/main", f"Samples/sus/erhu_{n}_sus_rr1.wav") + (near,)


def squid(n, near):
    return sfz("squid", "karoryfer.squidpipes/master", f"Samples/long_clean/{n}_long_clean.wav") + (near,)


def cello(n, near):
    return sfz("cello", "karoryfer-bigcat.cello/master", f"Samples/sus/{n}_mf_d.wav") + (near,)


def arco(n, near):
    return sfz("meatbass", "karoryfer.meatbass/master", f"Samples/arco_looped/{n}_vl2_down.wav") + (near,)


def pizz(n):
    return sfz("meatbass", "karoryfer.meatbass/master", f"Samples/pizz/{n}_vl3_rr1.wav")


def shiny(n, vl):
    return sfz("shiny", "karoryfer.shinyguitar/master", f"Samples/acoustic/{n}_vl{vl}_rr1_1.wav")


def electric(n):
    return sfz("shiny", "karoryfer.shinyguitar/master", f"Samples/electric/{n}_vl3_rr1_2.wav")


def ganjo(n):
    return sfz("ganjo", "ganjo/main", f"Common/Banjo_Common - {n}.wav")


def sitar(n):
    return sfz("gm", "Discord-SFZ-GM-Bank/master", f"Discord GM/Melodic/105-Sitar/Str{n}.flac")


def shanai(n, near):
    return sfz("gm", "Discord-SFZ-GM-Bank/master", f"Discord GM/Melodic/112-Shanai/Shn{n}.flac") + (near,)


# A bank: (C name, kind, what it is in the firmware, options, [sources]).
#   kind "pluck": the first moments of a plucked note, with the string taken back out of them, to be fed
#                 into the engine's own string. Options: ms (how much is kept).
#   kind "loop":  the start of a held note and a stretch of it that repeats. Options: attack_ms, loop_ms,
#                 rate (what it is stored at; 22050 unless the recording is dull enough for less). Each
#                 source names the MIDI note the recording is near, which settles its octave.
def vsco(path):
    return ("vsco", "https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/" + path)


_ZI = "Chordophones/Zithers/"
_EB = "Aerophones/Edge-blown Aerophones/"
_ST = "Idiophones/Struck Idiophones/"


def grand(n):
    return vcsl(f"{_ZI}Grand Piano, Steinway B/Sus/JHPiano_Sus_Close_{n}_vl3_rr1.wav")


def upright(n, vl):
    return vcsl(f"{_ZI}Upright Piano, Knight/Sustains/Player_vl{vl}_rr1_{n}.wav")


def tines(n, near):
    return sfz("rhodes", "Discord-SFZ-GM-Bank/master", f"Discord GM/Melodic/005-Electric Piano 1/A_{near:03d}__{n}.wav") + (near,)


def pipes(n, near):
    return vcsl(f"{_EB}Pipe Organ/Loud/Rode_Man3Open_{n}.wav") + (near,)


def reeds(n, near):
    return vcsl(f"Aerophones/Free Aerophones/Harmonica-Hohner-Super64/Sustains/Normal/Hohner-Super64_Normal _{n}.wav") + (near,)


# (a "ring" is a struck thing: the start of it, then a stretch that repeats while the player lets it die away as
#  the recording did. near: the MIDI note it is, which settles its octave)
BANKS = [
    ("CELLO", "loop", "TWANG BOW, and half of KEYS TAPES: a cello",
     dict(attack_ms=60, loop_ms=100, rate=16000), [cello("C2", 48), cello("C3", 60), cello("A3", 69), cello("C4", 72)]),
    ("CONCERTHARP", "pluck", "TWANG HARP: a concert harp",
     dict(ms=100), [concert("F2_f1"), concert("G3_f1"), concert("D4_f1"), concert("A4_f1"), concert("E5_f1"), concert("D6_f1")]),
    ("GUITAR_SOFT", "pluck", "TWANG NYLON: an acoustic guitar played softly",
     dict(ms=120), [shiny("a2", 1), shiny("a3", 1), shiny("a4", 1), shiny("a5", 1)]),
    ("GUITAR_HARD", "pluck", "TWANG TWELVE: the same guitar played hard, strung here in pairs",
     dict(ms=100), [shiny("a2", 4), shiny("a3", 4), shiny("a4", 4), shiny("a5", 4)]),
    ("SITAR", "pluck", "TWANG SITAR",
     dict(ms=110), [sitar("08"), sitar("15"), sitar("22")]),
    ("BANJO", "pluck", "TWANG BANJO: a six-string banjo",
     dict(ms=90), [ganjo("A3"), ganjo("G4"), ganjo("G5"), ganjo("B5")]),
    ("KOTO", "pluck", "TWANG KOTO: a dan tranh, the koto's Vietnamese sister",
     dict(ms=100), [tranh("B1"), tranh("B2"), tranh("C#4"), tranh("B4")]),
    ("BASS", "pluck", "TWANG BASS: a double bass, plucked",
     dict(ms=120), [pizz("a1"), pizz("a2"), pizz("a3")]),
    ("ELECTRIC", "pluck", "TWANG LAPSTEEL: an electric guitar, straight from its pickup",
     dict(ms=100), [electric("a2"), electric("a3"), electric("a4"), electric("a5")]),
    ("GRAND", "pluck", "KEYS GRAND: a concert grand piano",
     dict(ms=130), [grand("C2"), grand("C3"), grand("A#3"), grand("F#4"), grand("C5"), grand("C6")]),
    ("UPRIGHT", "pluck", "KEYS UPRIGHT: an upright piano, played hard",
     dict(ms=110), [upright("C#2", 2), upright("C#3", 2), upright("A3", 2), upright("F4", 2), upright("C#5", 2)]),
    ("FELT", "pluck", "KEYS FELT: the same upright, barely touched",
     dict(ms=100), [upright("C#2", 1), upright("A3", 1), upright("C#5", 1)]),
    ("TINES", "ring", "KEYS TINES: an electric piano, struck tines and all",
     dict(ms=170, loop_ms=60, rate=16000), [tines("E2_3", 40), tines("D3_3", 50), tines("D4_3", 62), tines("B4_4", 71), tines("A5_4", 81)]),
    ("PIPES", "loop", "KEYS PIPES: a church organ",
     dict(attack_ms=70, loop_ms=100, rate=16000), [pipes("C2", 48), pipes("C3", 60), pipes("C4", 72)]),
    ("REEDS", "loop", "KEYS REEDS: a chromatic harmonica, played as a reed organ",
     dict(attack_ms=50, loop_ms=70), [reeds("C3", 60), reeds("G3", 67), reeds("C4", 72)]),

    ("VIBES", "ring", "BARS VIBES: a vibraphone, soft mallets",
     dict(ms=90, loop_ms=30, rate=16000), [(*vcsl(f"{_ST}Vibraphone/Soft Mallets/Vibes_soft_{n}_v2_rr1_Main.wav"), k) for n, k in (("A2", 57), ("E3", 64), ("D4", 74), ("C5", 84))]),
    ("MARIMBA", "ring", "BARS MARIMBA",
     dict(ms=90, loop_ms=25, rate=16000), [(*vcsl(f"{_ST}Marimba/Marimba_hit_Outrigger_{n}_loud_01.wav"), k) for n, k in (("C2", 48), ("F3", 65), ("G4", 79), ("F5", 89))]),
    ("GLOCK", "ring", "BARS GLOCK: a glockenspiel",
     dict(ms=60, loop_ms=30), [(*vcsl(f"{_ST}Glockenspiel/glock_medium_{n}_01.wav"), k) for n, k in (("G4", 79), ("C6", 96))]),
    ("XYLO", "ring", "BARS XYLO: a xylophone",
     dict(ms=60, loop_ms=20), [(*vcsl(f"{_ST}Xylophone/Medium Mallets/Xylo_Medium_{n}_ff_01_far.wav"), k) for n, k in (("G3", 67), ("G4", 79), ("G5", 91))]),
    ("TUBES", "ring", "BARS TUBES: tubular bells",
     dict(ms=120, loop_ms=130, rate=16000, named=1), [(*vcsl(f"{_ST}Tubular Bells 1/chimes_{n}_ff_{r}.wav"), k) for n, r, k in (("E3", "rr2", 64), ("D4", "rr2", 74))]),
    ("THUMB", "ring", "BARS THUMB: a Tanzanian kalimba",
     dict(ms=90, loop_ms=30, rate=16000), [(*vcsl(f"Idiophones/Plucked Idiophones/Kalimba, Tanzania/MBira3_pluck_Main_{n}_50_100_rr2.wav"), k) for n, k in (("C#3_k16", 61), ("G3_k6", 67), ("F4_k21", 77))]),
    ("GLASS", "loop", "BARS GLASS: wine glasses, rubbed round the rim",
     dict(attack_ms=90, loop_ms=90, rate=16000), [(*vcsl(f"Idiophones/Friction Idiophones/Wine Glasses/Sustains/{n}"), k) for n, k in (("Slow/glass1_D#4_Slow_1_Main.wav", 75), ("Slow/glass4_D5_Slow_2_Main.wav", 86))]),

    ("FLUTE", "loop", "BREATH FLUTE, and half of KEYS TAPES",
     dict(attack_ms=90, loop_ms=90, rate=16000), [(*vsco(f"Woodwinds/Flute/susNV/LDFlute_susNV_{n}_v1_1.wav"), k) for n, k in (("C3", 60), ("C4", 72), ("A4", 81))]),
    ("OCARINA", "loop", "BREATH OCARINA: a clay ocarina",
     dict(attack_ms=80, loop_ms=80, rate=16000), [(*vcsl(f"{_EB}Ocarina, Typical/Sustains/Sus/StdOcarina_Sus_{n}.wav"), k) for n, k in (("A3", 69), ("E4", 76), ("C5", 84))]),
    ("CLARINET", "loop", "BREATH CLARINET",
     dict(attack_ms=70, loop_ms=80, rate=16000), [(*vsco(f"Woodwinds/Clarinet/susLong/DCClar_susLong_{n}_v2_rr1_sum.wav"), k) for n, k in (("D2", 50), ("D3", 62), ("A#4", 82))]),
    ("OBOE", "loop", "BREATH OBOE",
     dict(attack_ms=70, loop_ms=80), [(*vsco(f"Woodwinds/Oboe/Sus/Oboe_Sus_{n}_v3_Main.wav"), k) for n, k in (("A#2", 58), ("F3", 65), ("D4", 74))]),
    ("SAX", "loop", "BREATH SAX: a tenor saxophone",
     dict(attack_ms=80, loop_ms=80), [(*vcsl(f"Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato/BrettTenor_NV_Main_{n}_vl2_rr1.wav"), k) for n, k in (("C2", 48), ("A#2", 58), ("C4", 72))]),
    ("TRUMPET", "loop", "BREATH TRUMPET",
     dict(attack_ms=70, loop_ms=75), [(*vsco(f"Brass/Trumpet/sus/Sum_SHTrumpet_sus_{n}_v3_rr1.wav"), k) for n, k in (("F2", 53), ("D#3", 63), ("D4", 74))]),
    ("MUTED", "loop", "BREATH MUTED: a trumpet with a harmon mute",
     dict(attack_ms=60, loop_ms=70), [(*vsco(f"Brass/Trumpet/harmonM-sus/Sum_SHTrumpet_harmonM-sus_{n}_v3_rr1.wav"), k) for n, k in (("C3", 60), ("D4", 74))]),
    ("HORN", "loop", "BREATH HORN: a French horn",
     dict(attack_ms=90, loop_ms=90, rate=11025), [(*vsco(f"Brass/F Horn/sus/MOHorn_sus_{n}_v2_1.wav"), k) for n, k in (("G1", 43), ("F2", 53), ("C3", 60))]),
]


# KIT's hits: (C name, what it is, options, source). One recording each (or, from "own", one
# synthesized by drums.py), kept short, stored as 4-bit ADPCM
# by tools/samples/drums.py. Options: rate (Hz it is stored at: as low as the recording's top allows),
# ms (how much of the hit is kept), loop_ms (a ringing thing: a stretch after that which repeats, while the
# player lets it die away), ring (seconds that takes), f0 (a pitched ring's note in Hz, so the stretch is
# whole periods), hp (only what is above that many Hz), sat (driven that hard), dust (driven that hard, its top
# taken off and a small room put round it). The kicks and toms that are sines are not here: KIT makes them as it
# plays (core/inst_kit.c), which costs no room and has no noise.
def perc(folder, name):
    return vcsl(f"{folder}/{name}.wav")


_ID = "Idiophones/Struck Idiophones/"
_ME = "Membranophones/Struck Membranophones/"

DRUMS = [
    ("KICK", "a drum kit's kick, beater click and all", dict(rate=16000, ms=230), perc(_ME + "Bass Drum 3 - Legacy", "bdrum_muted_ff_rr1")),
    ("SNAP", "a modern snare drum", dict(rate=22050, ms=200), perc(_ME + "Snare Drum, Modern 2", "Snare3M_HitSN_v4_rr1_Mid")),
    ("DUSTY", "the same snare, squashed, in a small room", dict(rate=22050, ms=230, dust=3.0), perc(_ME + "Snare Drum, Modern 2", "Snare3M_HitSN_v4_rr1_Mid")),
    ("CROSS", "the same drum's cross-stick", dict(rate=22050, ms=60), perc(_ME + "Snare Drum, Modern 2", "Snare3M_Xstick_v2_rr1_Mid")),
    ("TOM", "a floor tom, sticks", dict(rate=16000, ms=260), perc(_ME + "Tom 2/Stick", "TomL_HitS_v4_rr2_Mid")),
    ("RACK", "a rack tom, sticks", dict(rate=16000, ms=220), perc(_ME + "Tom 1/Stick", "TomH_HitS_v3_rr2_Mid")),
    ("OPEN", "a hi-hat, open", dict(rate=32000, ms=60, loop_ms=200, ring=0.9), perc(_ID + "Hi-Hat Cymbal", "HiHat_HitOC_rr5_Mid")),
    ("CRISP", "a hi-hat, closed, only its top, driven", dict(rate=32000, ms=60, hp=5500, sat=2.5), perc(_ID + "Hi-Hat Cymbal", "HiHat_HitC_v4_rr1_Mid")),
    ("AIR", "a hi-hat, open, only its top, driven", dict(rate=32000, ms=50, loop_ms=190, ring=1.0, hp=5000, sat=2.5), perc(_ID + "Hi-Hat Cymbal", "HiHat_HitO_rr1_Mid")),
    ("NINE", "a house snare", dict(rate=22050, ms=190), ("own", "nine")),
    ("CRACK", "an electronic snare", dict(rate=22050, ms=150), ("own", "crack")),
    ("BURST", "an electronic clap, and the room after it", dict(rate=22050, ms=230), ("own", "burst")),
    ("TICK", "an electronic hat", dict(rate=32000, ms=50), ("own", "tick")),
    ("SIZZLE", "an electronic open hat", dict(rate=32000, ms=50, loop_ms=130, ring=0.7), ("own", "sizzle")),
    ("RIMSHOT", "an electronic rim", dict(rate=22050, ms=45), ("own", "rimshot")),
    ("BLOCK", "an electronic cowbell", dict(rate=22050, ms=120), ("own", "block")),
    ("TUMBA", "a tumba, the low conga", dict(rate=11025, ms=220), perc(_ME + "Conga", "Tumba_HitN_v4_rr1_Sum")),
    ("QUINTO", "a quinto, the high conga", dict(rate=16000, ms=170), perc(_ME + "Conga", "Quinto_HitN_v3_rr1_Sum")),
    ("BONGO", "a bongo", dict(rate=16000, ms=120), perc(_ME + "Bongos", "BongoH_Hit1_v2_rr1_Mid")),
    ("CAJON", "a cajon", dict(rate=16000, ms=140), perc(_ID + "Cajon", "Cajon_hit1_f_rr1")),
    ("CLAP", "hands clapping", dict(rate=22050, ms=140), perc(_ID + "Claps", "Clap_rr1")),
    ("CABASA", "a cabasa", dict(rate=22050, ms=60), perc(_ID + "Cabasa", "Cabasa1_Hit_rr1_Mid")),
    ("CLAVE", "claves", dict(rate=22050, ms=50), perc(_ID + "Claves", "Claves1_Hit_v3_rr1_Mid")),
    ("COWBELL", "a cowbell", dict(rate=22050, ms=100), perc(_ID + "Cowbells", "Cowbell2_Normal_v3_rr1_Mid")),
    ("TAMB", "a tambourine", dict(rate=22050, ms=130), perc(_ID + "Tambourine 1", "Tamb1_Hit_v2_rr1_Mid")),
    ("SHAKER", "a shaker", dict(rate=22050, ms=90), perc(_ID + "Shaker, Small", "Mid_ShakerHighFaster_Down_rr1")),
    ("TIMP", "a kettledrum", dict(rate=11025, ms=120, loop_ms=56, ring=1.6, f0=212.6), perc(_ME + "Timpani 1/Hit", "Timpani3_Hit_v3_rr2_Sum")),
    ("BASSDRUM", "a concert bass drum", dict(rate=8000, ms=380), perc(_ME + "Bass Drum 2", "bassdrum_hit_ff")),
    ("SNARE", "a rope-tension snare drum", dict(rate=22050, ms=150), perc(_ME + "Snare Drum, Rope Tension/Hi", "RopeSnare_hi_sn_Main_vl4_rr1")),
    ("STICK", "the same drum's rim", dict(rate=22050, ms=45), perc(_ME + "Snare Drum, Rope Tension", "RopeSnare_sidestick_Main_vl2_rr1")),
    ("CYMBAL", "a suspended cymbal", dict(rate=22050, ms=140, loop_ms=240, ring=2.0), perc(_ID + "Suspended Cymbal 1", "susCymb1_hit_fff1")),
    ("TRIANGLE", "a triangle", dict(rate=22050, ms=30, loop_ms=16, ring=1.0), perc(_ID + "Triangles", "Triangle3_HitM_v1_rr2_Mid")),
    ("WOODBLOCK", "a woodblock", dict(rate=22050, ms=45), perc(_ID + "Woodblock", "wood_click_ff")),
    ("SLAP", "a slapstick", dict(rate=22050, ms=55), perc(_ID + "Slapstick", "slapstick_rr1")),
    ("BRAKE", "a brake drum, hammered", dict(rate=16000, ms=60, loop_ms=30, ring=0.5), perc(_ID + "Brake Drum", "BrakeDrum1_Hammer_v3_rr1_Mid")),
    ("ANVIL", "an anvil", dict(rate=22050, ms=45, loop_ms=20, ring=0.6), perc(_ID + "Anvil", "Anvil_Hit2_v3_rr1_Mid")),
    ("HAT", "a hi-hat, closed", dict(rate=32000, ms=60), perc(_ID + "Hi-Hat Cymbal", "HiHat_HitC_v3_rr1_Mid")),
]
