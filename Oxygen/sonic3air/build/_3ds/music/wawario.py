# What everything stops for when Wawario walks into a round of Eggspionage. G minor, with a strut.
# Its melodies come from the song "Mario, Luigi, Wario, Waluigi, Wawario and Wawaluigi" and its walking bass; the arrangement, the answers and the harmonies are new.
# The groove nods to Knuckles' theme from Sonic & Knuckles: the bass that answers itself, the low toms, and the broken beat.
# Writes a file for the game's own sound driver: python3 wawario.py wawario.smps
# There's no sound in here, only numbers: the driver takes the instruments that most of the game's songs share, and the drums, from the player's ROM.
import re, sys

E8 = 13                                   # Frames of an eighth note: 138 beats per minute
BAR = 8 * E8
BARS = 32
N = {n: i for i, n in enumerate('C C# D Eb E F F# G G# A Bb B'.split())}; N.update({'Db': 1, 'D#': 3, 'Gb': 6, 'Ab': 8, 'A#': 10})
def p(s): return N[s[:-1]] + 12 * (int(s[-1]) + 1)
def notes(s): return [(float(a), p(n), float(l)) for a, n, l in re.findall(r'([\d.]+)([A-G][#b]?\d),([\d.]+)', s)]

# ----- The game's instruments
# Where they are in the ROM. The song only has their addresses, whoever plays it puts them in there (see N3DS_VOICE_MARK)
SHARED, CARNIVAL, KNUCKLES = 0x2e77d8, 0x2ceb5b, 0x0ef7c6     # What most songs share, and Carnival Night's own set
VOICES = []
def rom(bank, k): VOICES.append(bank + k * 25); return len(VOICES) - 1
BASS, POP, STAB, LEAD, BRASS = [rom(SHARED, k) for k in (0x15, 0x14, 0x06, 0x03, 0x0a)]
FLUTE, PLUCK, ORGAN, STRINGS, BELLS = [rom(SHARED, k) for k in (0x0f, 0x12, 0x18, 0x19, 0x10)]
CITY, LIGHTS = rom(SHARED, 0x1c), rom(SHARED, 0x21)                      # Hydrocity's lead, and what answers it there
FAIR, SLAP, PIPE, WHISTLE = [rom(CARNIVAL, k) for k in (0, 1, 3, 4)]      # Carnival Night's lead, bass, second lead and whistle
THUD, RIFF, BITE = [rom(KNUCKLES, k) for k in (4, 5, 6)]                  # The band of Knuckles' theme: low drum, the bass that talks, and the horns
SINGS = (BITE, LEAD, BRASS, FLUTE, STRINGS, CITY, FAIR, PIPE, WHISTLE)
UP = {CITY: -12, PIPE: -12, WHISTLE: -12}                                # Those sound an octave higher than they're written

# ----- What everybody plays: (first frame, frames, note, instrument, volume, side)
FM = {k: [] for k in range(1, 6)}
PSG = {k: [] for k in range(1, 4)}
DAC = []
QUIETER = 4                               # Room for the drums
def fm(ch, b, a, l, n, ins, vol, pan=0): FM[ch].append((b * BAR + round(a * E8), max(round(l * E8), 2), n + UP.get(ins, 0), ins, vol + QUIETER, pan, 0))
def psg(ch, b, a, l, n, env, vol): PSG[ch].append((b * BAR + round(a * E8), max(round(l * E8), 2), n, env, vol + (1 if ch < 3 else 0), 0, 0))
def drum(b, a, n): DAC.append((b * BAR + round(a * E8), n))
KICK, SNARE, TOM1, TOM2, TOM3, TOM4, LOWHIT, HIT, HIGHHIT, CRASH = 0x86, 0x81, 0x82, 0x83, 0x84, 0x85, 0x8a, 0x8b, 0x8c, 0x88
KICK, SNARE, SCRATCH = 0x97, 0x93, 0xb2    # And its drummer
BOOM = 0x9d                               # Carnival Night's kick, the biggest one there is, for the start of a bar

# Chords: the bass, its seventh, and what's on top of it. With a | there are two in a bar
CH = {'Gm': ('G1', 10, 'G3 Bb3 D4'), 'D7': ('D2', 10, 'F#3 C4 D4'), 'Eb': ('Eb2', 9, 'G3 Bb3 Eb4'), 'Cm': ('C2', 10, 'G3 C4 Eb4'), 'A7': ('A1', 10, 'G3 C#4 E4'), 'Ab': ('Ab1', 9, 'Ab3 C4 Eb4'), 'Gb': ('F#1', 9, 'F#3 A3 D4')}
PROG = ('Gm Gm ' + 'Gm Gm Gm Gm ' + 'Gm Gm D7 Gm Eb Cm A7|D7 Gm ' + 'D7 Gm Cm D7 Gm|Eb Cm Ab|D7 Gm ' + 'Gm Gm Cm Gm Eb D7 ' + 'Eb Eb D7 D7').split()
assert len(PROG) == BARS
def chord(b, a): c = PROG[b % BARS].split('|'); return CH[c[-1] if a >= 4 else c[0]]
def tones(b, a, octaves): return sorted(p(x) + o for x in chord(b, a)[2].split() for o in octaves)

def play(ch, start, part, ins, vol, pan=0, up=0, short=.95):
    for k, s in part.items():
        for a, n, l in notes(s): fm(ch, start + k, a, l * short, n + up, ins, vol, pan)
def lead(start, part, ins, vol, up=0, short=.95): play(2, start, part, ins, vol, 0, up, short)
def second(start, part, ins, vol, up=0):
    for k, s in part.items():
        for a, n, l in notes(s): fm(5, start + k, a, l * .95, max(x for x in tones(start + k, a, (-12, 0, 12, 24)) if x <= n + up - 3), ins, vol, 1)

# ----- THUMP. Everybody looks. And there he stands
lead(0, {0: '0G4,.25 .25G4,.25 .5D5,.25 .75Bb5,.25 1D6,1.4', 1: '0G5,.25 .25G5,.25 .5G5,.25 .75G5,.4 1.75A5,.45 2.75Bb5,.25 3C6,.25 3.25Bb5,.25 3.5A5,1.4 5.5D5,.4 6F#5,.4 6.5A5,.4 7C6,.9'}, BRASS, 0x00)
lead(0, {0: '4G4,.25 4.25G4,.25 4.5D5,.25 4.75Bb5,.25 5D6,.9 6.5C#6,.45 7D6,.9'}, FAIR, 0x02)

# ----- He walks, with his fists swinging. The bass has the floor, and a whistle makes fun of it
lead(2, {1: '4D5,.45 4.5G5,.45 5Bb5,.9 6A5,.45 6.5Bb5,.45 7G5,.45', 3: '4D5,.45 4.5G5,.45 5C6,.9 6Bb5,.45 6.5A5,.45 7F5,.45'}, FAIR, 0x02)
lead(2, {0: '1.5D6,.3 2D6,.8 5.5C6,.3 6D6,.8', 2: '1.5D6,.3 2D6,.8 5.5F6,.3 6D6,.8'}, BITE, 0x02)

# ----- The break: a horn with too much confidence, sliding down on its nose, and the fair laughs back
SWAGGER = {0: '0D5,.45 .5F5,.45 1G5,1.4 3G5,.45 3.5Bb5,.45 4G5,.45 4.5F#5,.45 5F5,.45 5.5D5,1.2', 2: '0G5,.45 .5Bb5,.45 1C6,1.4 3C6,.45 3.5Eb6,.45 4C6,.45 4.5B5,.45 5Bb5,.45 5.5G5,1.2',
           4: '0Bb5,.9 1G5,.45 1.5Bb5,.9 3Eb6,.9 4D6,.45 4.5C#6,.45 5C6,.45 5.5Bb5,1.2', 5: '0A5,.45 .5C6,.45 1D6,1.4 3A5,.45 3.5C6,.45 4F#5,.45 4.5A5,.45 5D5,.45 5.5F#5,.45 6A5,.45 6.5C6,.45 7D6,.9'}
lead(22, SWAGGER, BITE, 0x00); second(22, {k: v for k, v in SWAGGER.items() if k > 1}, STAB, 0x06)
lead(22, {1: '0D6,.25 .5D6,.25 1Bb5,.25 1.5D6,.25 2G6,.9 4F6,.45 4.5D6,.45 5Bb5,.45 5.5G5,1.2', 3: '0D6,.25 .5D6,.25 1Bb5,.25 1.5D6,.25 2G6,.9 4Bb5,.25 4.5C6,.25 5C#6,.25 5.5D6,.9 7G6,.4'}, FAIR, 0x01)

# ----- The song, and an answer whenever it takes a breath
NAMES = {0: '0G5,.9 1G5,.9 2G5,.9 3G5,.9 4Bb5,.95 5G5,1.4', 1: '0G5,.9 1G5,.45 1.5G5,.9 3G5,.45 3.5G5,.45 4Bb5,.95 5G5,1.4 7Bb5,.9', 2: '0A5,.9 1A5,.9 2A5,.9 3A5,.9 4A5,.9 5G5,.9 6A5,.9 7Bb5,.9', 3: '0A5,.45 .5Bb5,.45 1G5,2.4',
         4: '0G5,.9 1G5,.9 2Bb5,.9 3G5,.9 4Eb6,.95 5D6,.45 5.5C6,.45 6Bb5,.9 7G5,.9', 5: '0C6,.9 1C6,.45 1.5Bb5,.9 3G5,.9 4Eb5,.9 5G5,1.4', 6: '0A5,.9 1A5,.45 1.5G5,.45 2E5,.9 3A5,.9 4C6,.95 5A5,.45 5.5F#5,.45 6D5,.9 7F#5,.9', 7: '0A5,.45 .5Bb5,.45 1G5,2.4'}
lead(6, NAMES, BITE, 0x02); second(6, NAMES, STAB, 0x08)
lead(6, {0: '6.5D5,.3 7F5,.3 7.5F#5,.3', 3: '4D5,.25 4.25C5,.25 4.5Bb4,.25 4.75A4,.25 5G4,.9 6G4,.25 6.25A4,.25 6.5Bb4,.25 6.75C5,.25 7D5,.9', 7: '4D6,.25 4.25C6,.25 4.5Bb5,.25 4.75A5,.25 5G5,.45 5.5D5,.45 6Eb5,.45 6.5E5,.45 7F5,.45 7.5F#5,.45'}, FAIR, 0x02)

# ----- And now with feeling
STRUT = {0: '0F#5,1.9 2D5,.9 3C6,1.9 5D6,1.9 7C6,.9', 1: '1Bb5,2.8 5D6,1.9 7D6,.9', 2: '0Eb6,.9 1D6,.9 2D6,.9 3C6,.9 4C6,.9 5Bb5,.9 6A5,.9 7D6,.9', 3: '1C6,2.8 4A5,1.9 6Bb5,.9 7A5,.9',
         4: '0G5,.95 1G5,.45 1.5A5,.45 2Bb5,.95 3D6,.95 4Eb6,1.9 6D6,.9 7Bb5,.9', 5: '0Eb6,.9 1D6,.45 1.5Eb6,.45 2D6,.9 3C6,.9 4G5,1.9 6Bb5,.9 7C6,.9', 6: '0Eb6,.9 1C6,.9 2Ab5,.9 3C6,.9 4D6,.95 5C6,.45 5.5A5,.45 6Bb5,.45 6.5A5,.45 7F#5,.9', 7: '0G5,2.4'}
lead(14, STRUT, BRASS, 0x00); second(14, STRUT, STAB, 0x06)
lead(14, {1: '4G5,.25 4.25A5,.25 4.5Bb5,.25 4.75C6,.25', 3: '0F#5,.25 .25G5,.25 .5A5,.25 .75Bb5,.25', 7: '3D6,.25 3.25C6,.25 3.5Bb5,.25 3.75A5,.25 4G5,.45 4.5Bb5,.45 5D6,.45 5.5C#6,.45 6D6,1.4'}, FAIR, 0x02)

# ----- He gets bigger, and bigger, and he laughs
RISE = {0: '0Bb5,.95 1Bb5,.95 2Bb5,.95 4Bb5,.95 5C6,1.4 7D6,.9', 1: '0Eb6,.95 1D6,.45 1.5C6,.45 2Bb5,.95 4Bb5,.95 5C6,.95 6D6,.95 7Eb6,.9', 2: '0D6,.25 .25D6,.25 .5D6,.25 .75D6,.25 1D6,.25 1.25D6,.25 1.75D6,.25 2.25D6,.25 3D6,.45 4D6,.45 5C#6,.45 6C#6,.45 7C#6,.25 7.25D6,.6',
        3: '0D6,.45 .5C6,.45 1A5,.45 1.5F#5,.45 2D6,.45 2.5C6,.45 3A5,.45 3.5F#5,.45 4D5,.25 4.25Eb5,.25 4.5E5,.25 4.75F5,.25 5F#5,.25 5.25G5,.25 5.5G#5,.25 5.75A5,.25 6D6,1.4'}
lead(28, RISE, PIPE, 0x00); second(28, RISE, STAB, 0x05)

# ----- The echo: a second player, a bit late, out of tune by a hair, and further away
for s, l, n, ins, vol, pan, x in sorted(FM[2]): FM[3].append((s + 12, l, n, ins, vol + 0x0b, 1 if (s // BAR) % 2 else -1, 0))

# ----- The bass comes in late, climbs down from the fifth, and stays on the floor with a kick now and then. In every second bar it turns around
MAJOR = {'D7': 1, 'A7': 1, 'Eb': 1, 'Ab': 1, 'Gb': 1}
for b in range(BARS):
    c = chord(b, 0); th = 4 if PROG[b].split('|')[0] in MAJOR else 3
    if b == 0: g = [(0, 0, .25), (.25, 0, .25), (.5, 7, .25), (.75, 12, .25), (1, 0, 2), (4, 0, .25), (4.25, 0, .25), (4.5, 7, .25), (4.75, 12, .25), (5, 0, 1.2), (6.5, 7, .45), (7, 0, .8)]
    elif b == 1: g = [(0, 0, .25), (.25, 0, .25), (.5, 0, .25), (.75, 0, .4), (1.75, 2, .45), (2.75, 3, .25), (3, 5, .25), (3.25, 3, .25), (3.5, 2, 1.4), (5.5, 7, .4), (6, 5, .4), (6.5, 3, .4), (7, 2, .8)]
    elif b == 30: g = [(k * .25, 0, .22) for k in range(6)] + [(1.75, 0, .22), (2.25, 0, .22), (3, 0, .45), (4, 0, .45), (5, -1, .45), (6, -1, .45), (7, 0, .8)]
    elif b == 31: g = [(k * .5, 0 if k % 2 == 0 else 12, .4) for k in range(12)] + [(6, 0, 1.4)]
    elif '|' in PROG[b]: g = [(0, 0, .6), (1, 7, .6), (2, 5, .6), (3, 3, .6), (4, 0, .6), (5, 7, .6), (6, 0, .6), (6.5, 12, .3), (7, 'n', .8)]
    elif b % 2 == 0: g = [(0, 0, .35), (1, 7, .75), (2, 7, .75), (3, 5, .75), (4, th, .75), (5, 0, .6), (6, 0, .6), (6.5, 12, .3), (7, 0, .6)]
    else: g = [(0, 's', .6), (1, 0, .6), (1.5, 12, .3), (2, 0, .6), (3, 0, .6), (4, th, .75), (5, 0, .6), (6, 0, .6), (7, 'n', .8)]
    for a, i, l in g:
        root, seventh, _ = chord(b, a); r = p(root); r += 12 if r < p('F1') else 0
        nx = p(chord(b + 1, 0)[0]); nx += 12 if nx < p('F1') else 0
        n = (nx - 1 if nx > r else nx + 1) if i == 'n' else r + (seventh if i == 's' else i)
        fm(1, b, a, l, n + 12, RIFF, 0x04 if a in (0, 4) else 0x06)

# ----- Underneath: a drum that knows two notes, and says them three times
for b in range(2, 30):
    for h in (0, 4):
        root = p(chord(b, h)[0]); root += 12 if root < p('C2') else 0
        for a, i, l in ((h, 0, .7), (h + 1.5, 0, .4), (h + 2, -5, .9)): fm(4, b, a, l, root + 12 + i, THUD, 0x00)

# ----- Chords off the beat, short, like an accordion that's in on the joke
for b in range(2, 30):
    for a in ((1, 3, 5, 6.5) if b % 2 == 0 else (1, 2.5, 3, 5, 6)):
        v = tones(b, a, (0, 12))
        if b < 6 or 22 <= b < 24 or b == 25: fm(5, b, a, .38, v[3 if a in (3, 6, 6.5) else 2], ORGAN, 0x06, 1)
play(4, 30, {0: '0F#4,3 3F#4,.9 4F#4,.9 5G4,.9 6G4,.9 7F#4,.9', 1: '0C5,1.8 2A4,1.8 4F#4,1.8 6F#4,1.4'}, STAB, 0x05, -1)
# Lights around him
for start, part in ((6, NAMES), (14, STRUT)):
    for k, x in part.items():
        for a, n, l in notes(x): psg(1, start + k, a, l * .95, n, 0x02, 2); psg(2, start + k, a + .5, l * .95, n, 0x02, 6)
for b in range(22, BARS):
    for a in range(16):
        if b < 28 and a % 2 == 0 or b in (30, 31) and a > 11: continue
        n = tones(b, a / 2, (24,)); n = (n + [n[0] + 12])[[0, 1, 2, 3, 2, 1, 2, 3][a % 8]]
        psg(1, b, a * .5, .42, n, 0x02, 3 if a % 4 == 0 else 5); psg(2, b, a * .5 + .75, .42, n, 0x02, 8)

# ----- Drums. The heavy ones are his feet
def beat(b, s):
    for a, n in s: drum(b, a, BOOM if n == KICK and a in (0, 4) else n)
for b in range(BARS):
    if b == 0: s = [(0, KICK), (1, CRASH), (3, TOM1), (3.25, TOM2), (3.5, TOM3), (4, KICK), (5, SNARE), (6.5, SNARE), (7, KICK), (7.5, SNARE)]
    elif b == 1: s = [(0, SNARE), (.25, SNARE), (.5, SNARE), (.75, KICK), (1.75, KICK), (2.75, SNARE), (3.5, KICK), (4.5, HIGHHIT), (5, LOWHIT), (5.5, SNARE), (6, SNARE), (6.5, TOM1), (6.75, TOM1), (7, TOM2), (7.25, TOM2), (7.5, TOM3), (7.75, TOM4)]
    elif b == 30: s = [(k * .25, SNARE) for k in range(6)] + [(1.75, SNARE), (2.25, SNARE), (3, KICK), (4, KICK), (5, KICK), (6, KICK), (7, SNARE), (7.25, SNARE), (7.5, SNARE)]
    elif b == 31: s = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, TOM1), (4.25, TOM1), (4.5, TOM2), (4.75, TOM2), (5, TOM3), (5.25, TOM3), (5.5, TOM4), (6, CRASH), (7, SNARE), (7.5, SNARE)]
    else:
        # Broken: the kick stumbles, the snare doesn't. And the toms from the low end of the room, always three
        s = [(0, KICK), (1, SCRATCH), (1.5, SCRATCH), (2, SNARE), (3, SCRATCH), (3.25, SCRATCH), (3.5, KICK), (4, KICK), (5, SCRATCH), (5.5, KICK), (6, SNARE)]
        s += [(6.5, SNARE), (6.75, SNARE), (7, TOM1), (7.25, TOM2), (7.5, TOM3), (7.75, TOM4)] if b % 4 == 1 else [(6.75, KICK), (7, SCRATCH), (7.25, SCRATCH), (7.5, SNARE)] if b % 2 else [(7, SCRATCH), (7.25, SCRATCH), (7.5, KICK)]
    beat(b, s)
    if b in (2, 6, 14, 22, 28): DAC[:] = [e for e in DAC if e[0] != b * BAR]; drum(b, 0, CRASH)
    if b < 2: continue
    for a in range(16):
        hit = any(x == a * .5 and n == SNARE for x, n in s)
        if b >= 30 and a % 2: continue
        psg(3, b, a * .5, .48, 0, 0x02 if hit or a == 6 else 0x01, 0 if hit else 2 if a % 2 == 0 else 5)

# ----- And all of it as bytes
HEADER = 6 + 6 * 4 + 3 * 6
def at_echo(kind, at): return kind == 'fm' and len(places) == 4
def track(events, kind, at):
    out = bytearray(); now = 0; state = {}
    def flag(name, value, *data):
        if state.get(name) != value:
            state[name] = value; out.extend(data)
    def rest(frames):
        while frames > 0:
            out.extend((0x80, min(frames, 0x7f))); frames -= min(frames, 0x7f)
    if kind == 'psg3': out.extend((0xf3, 0xe7))
    if at_echo(kind, at): out.extend((0xe1, 0x03))
    begin = len(out)
    events = sorted(events, key=lambda e: e[0])
    total = BARS * BAR
    events = [(e[0] % total,) + tuple(e[1:]) for e in events]; events.sort(key=lambda e: e[0])
    for k, e in enumerate(events):
        start, length, n, ins, vol, pan, slide = e
        end = min(start + length, events[k + 1][0] if k + 1 < len(events) else total)
        if end <= start: continue
        rest(start - now)
        if kind == 'fm':
            flag('ins', ins, 0xef, ins)
            flag('vol', vol, 0xe4, 0x7f - vol)
            flag('pan', pan, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan])
            sings = ins in SINGS
            flag('mod', sings, *((0xf0, 0x0d, 0x01, 0x05, 0x04) if sings else (0xfa,)))      # Vibrato, once a note has been there for a moment
            base = 0x81 - 12
        else:
            flag('ins', ins, 0xf5, ins); flag('vol', vol, 0xe4, (15 - vol) << 3); base = 0x81 - 36
        left = end - start
        note = 0xc6 if kind == 'psg3' else base + n
        assert 0x81 <= note < 0xe0, (kind, n)
        out.extend((note, min(left, 0x7f))); left -= min(left, 0x7f)
        while left > 0:
            out.extend((0xe7, min(left, 0x7f))); left -= min(left, 0x7f)
        now = end
    rest(total - now)
    target = 0x8000 + at + begin
    out.extend((0xf6, target & 0xff, target >> 8))
    return bytes(out)
def drums(at):
    out = bytearray(); now = 0
    hits = sorted(DAC) + [(BARS * BAR, None)]
    def wait(first, frames):
        out.extend((first, min(frames, 0x7f))); frames -= min(frames, 0x7f)
        while frames > 0: out.extend((0x80, min(frames, 0x7f))); frames -= min(frames, 0x7f)
    if hits[0][0] > 0: wait(0x80, hits[0][0])
    for (s, n), (e, _) in zip(hits, hits[1:]):
        if e > s: wait(n, e - s)
    target = 0x8000 + at
    out.extend((0xf6, target & 0xff, target >> 8))
    return bytes(out)
data = bytearray(HEADER)
places = []
def add(make):
    places.append(len(data)); data.extend(make(len(data)))
add(drums)
for k in range(1, 6): add(lambda at: track(FM[k], 'fm', at))
for k in range(1, 4): add(lambda at: track(PSG[k], 'psg%d' % k, at))
word = lambda v: bytes((v + 0x8000 & 0xff, v + 0x8000 >> 8))
voices = len(data)
for at in VOICES: data.extend(b'FROM' + at.to_bytes(3, 'big') + bytes(18))
head = word(voices) + bytes((6, 3, 1, 0)) + b''.join(word(q) + bytes(2) for q in places[:6]) + b''.join(word(q) + bytes(4) for q in places[6:])
assert len(head) == HEADER and len(data) < 0x8000
data[:HEADER] = head
if __name__ == '__main__':
    open(sys.argv[1], 'wb').write(data)
    print(len(data), 'bytes,', BARS * BAR / 60, 'seconds')
