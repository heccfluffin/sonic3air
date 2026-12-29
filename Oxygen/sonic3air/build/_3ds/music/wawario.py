# What everything stops for when Wawario walks into a round of Eggspionage. G minor, with a strut.
# Its melodies come from the song "Mario, Luigi, Wario, Waluigi, Wawario and Wawaluigi" and its walking bass; the arrangement, the answers and the harmonies are new.
# The groove nods to Knuckles' theme from Sonic & Knuckles: the bass that answers itself, the low toms, and the broken beat.
# Writes a file for the game's own sound driver: python3 wawario.py wawario.smps
# There's no sound in here, only numbers: the driver takes the instruments that most of the game's songs share, and the drums, from the player's ROM.
import re, sys

E8 = 15                                   # Frames of an eighth note: 120 beats per minute
BAR = 8 * E8
BARS = 24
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
BIG = 0x9f                                 # A snare that takes a window with it
STOMP, SLAM, WOO, GO, COMEON, HEY = 0xc3, 0xc0, 0xa9, 0xaa, 0xa5, 0xb6    # The heaviest kick there is, one with a shout on top, and voices. All of them from the game
DROP = 0xbd
BOOM = 0x9d                               # Carnival Night's kick, the biggest one there is, for the start of a bar

# Chords: the bass, its seventh, and what's on top of it. With a | there are two in a bar
CH = {'Gm': ('G1', 10, 'G3 Bb3 D4'), 'D7': ('D2', 10, 'F#3 C4 D4'), 'Eb': ('Eb2', 9, 'G3 Bb3 Eb4'), 'Cm': ('C2', 10, 'G3 C4 Eb4'), 'A7': ('A1', 10, 'G3 C#4 E4'), 'Ab': ('Ab1', 9, 'Ab3 C4 Eb4'), 'Gb': ('F#1', 9, 'F#3 A3 D4')}
PROG = ('Gm Gm ' + 'Gm Gm Gm Gm ' + 'Gm Gm D7 Gm Gm Gm Eb D7 ' + 'Gm Gm Gm Gm ' + 'D7 Gm Cm D7 ' + 'Eb D7').split()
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

# One thing that's his: four knocks, a step up, and back. Everything else waits for it, or laughs at it
HOOK = '0G4,.7 1G4,.7 2G4,.7 3G4,.7 4Bb4,.95 5G4,1.6'
def horns(b, text, vol=0x00): lead(b, {0: text}, BITE, vol - 4); play(5, b, {0: text}, BITE, vol + 2, 1, -12)

# ----- Here he is
horns(0, '0G4,.8 1G4,.8 2G4,.8 3G4,.8 4Bb4,.95 5G4,.9 6Bb4,.45 6.5C5,.45 7D5,.9')
horns(1, '0Bb4,.8 1Bb4,.8 2Bb4,.8 4Bb4,.9 5C5,1.4 7D5,.95')

# ----- The knocks, and somebody at the fair who can't stop laughing about them
def swagger(at, loud):
    for b in (0, 2): horns(at + b, HOOK, 0x00)
    lead(at, {0: '6.5D5,.3 7F5,.3 7.5F#5,.3', 1: '0G5,1.4 2F5,.45 2.5D5,.45 3F5,.9 4D5,.3 4.5C#5,.3 5C5,.3 5.5Bb4,1.2', 2: '6.5G5,.3 7F#5,.3 7.5F5,.3', 3: '0D5,.9 1.5Bb5,.3 2A5,.3 2.5Ab5,.3 3G5,1.4 5D5,.45 5.5F5,.45 6G5,1.3'}, FAIR, loud - 3)
swagger(2, 0x01)

# ----- The song: everybody's name in it, and his own at the end
SONG = {0: '0G4,.8 1G4,.8 2G4,.8 3G4,.8 4Bb4,.95 5G4,1.4', 1: '0G4,.8 1G4,.45 1.5G4,.9 3G4,.45 3.5G4,.45 4Bb4,.95 5G4,1.2 7Bb4,.9', 2: '0A4,.8 1A4,.8 2A4,.8 3A4,.8 4A4,.9 5G4,.9 6A4,.9 7Bb4,.95', 3: '1G4,2.4',
        4: '1G4,.8 2G4,1.4 4G4,.8 5G4,.8 6G4,.8 7G4,.8', 5: '1G4,.45 1.5G4,.45 2G4,.8 3G4,1.4 5G4,.8 6Bb4,.8 7C5,.9', 6: '0Bb4,.95 1Bb4,.8 2C5,.8 3D5,1.4 5Eb5,1.4 7D5,.9', 7: '0C5,.45 .5D5,.45 1C5,.9 2A4,.9 3F#4,.9 4D5,2.4'}
for b, x in SONG.items(): horns(6 + b, x, 0x01)
lead(6, {3: '4D5,.25 4.25C5,.25 4.5Bb4,.25 4.75A4,.25 5G4,.9 6.5D5,.3 7F5,.3 7.5F#5,.3'}, FAIR, 0x01)

# ----- Again, with his chest out
swagger(14, 0x00)

# ----- And off he goes, not in a straight line
STROLL = {0: '0F#5,1.4 2D5,.9 3C6,1.6 5D6,1.6 7C6,.9', 1: '1Bb5,2.4 5D6,2.4', 2: '0Eb6,.9 1D6,.9 2D6,.9 3C6,.9 4C6,1.9 6A5,.9 7D6,.95', 3: '1C6,2.8 4A5,1.9 6Bb5,.9 7A5,.95'}
lead(18, STROLL, PIPE, -0x04)
# Behind that, the horns have a riff of their own, and it doesn't care about the tune
for b in range(18, 22):
    for a, i, l in ((0, 0, .45), (1.5, 1, .45), (2, 0, .45), (3.5, 2, 1.2), (5, 1, .45), (5.5, 0, .45), (6.5, 2, .45), (7, 1, .8)): fm(5, b, a, l, tones(b, a, (0, 12))[i + 1], BITE, 0x05 if a in (0, 3.5) else 0x08, 1)
horns(22, '0G4,.8 1Bb4,.8 2Bb4,.8 4Bb4,.9 5C5,1.4 7D5,.95')
horns(23, '0D5,.25 .25D5,.25 .5D5,.45 1C5,.45 1.5A4,.45 2F#4,.9 4D4,.45 4.5Eb4,.45 5E4,.45 5.5F4,.45 6F#4,1.3')

# ----- The echo: a second player, a bit late, out of tune by a hair, and further away
for s, l, n, ins, vol, pan, x in sorted(FM[2]): FM[3].append((s + 12, l, n, ins, vol + 0x0b, 1 if (s // BAR) % 2 else -1, 0))

# ----- The bass comes in late, climbs down from the fifth, and stays on the floor. It hardly ever does anything else
for b in range(BARS):
    th = 4 if PROG[b] in ('D7', 'Eb') else 3
    if b in (0, 1, 22): g = [(0, 0, .8), (1, 0, .8), (2, 0, .8)] + ([(3, 0, .8)] if b == 0 else []) + [(4, 0, .9), (5, 0, .8), (7, 'n', .8)]
    elif b == 23: g = [(0, 0, .4), (.5, 0, .4), (1, -2, .4), (1.5, 0, .4), (2, 0, .9), (4, 0, .45), (4.5, 1, .45), (5, 2, .45), (5.5, 3, .45), (6, 4, 1.3)]
    elif 18 <= b < 22: g = [(0, 0, .95), (1, 0, .45), (1.5, 0, .45), (2, 12, .45), (2.5, 0, .45), (3, 0, .45), (3.5, 's', .45), (4, 0, .95), (5, 0, .45), (5.5, 0, .45), (6, 12, .45), (6.5, 7, .45), (7, 0, .45), (7.5, 'n', .45)]
    elif b % 2 == 0: g = [(0, 0, .95), (1, 7, .75), (2, 7, .75), (3, 5, .75), (4, th, .75), (5, 0, .5), (6, 0, .5), (7, 0, .5)]
    else: g = [(0, 0, .95), (1, 's', .75), (2, 0, .5), (3, 0, .5), (4, th, .75), (5, 0, .5), (6, 0, .5), (7, 'n', .7)]
    for a, i, l in g:
        root, seventh, _ = chord(b, a); x = p(root); x += 12 if x < p('F1') else 0
        nx = p(chord(b + 1, 0)[0]); nx += 12 if nx < p('F1') else 0
        n = (nx - 1 if nx > x else nx - 2 if nx == x else nx + 1) if i == 'n' else x + (seventh - 12 if i == 's' else i)
        fm(1, b, a, l, n + 12, RIFF, 0x02 if a in (0, 4) else 0x05)
        low = n if n >= p('E1') else n + 12
        fm(4, b, a, l, low + (12 if low < p('C2') and i == 12 else 0), BASS, 0x04)             # And the same again from below, so the floor shakes

# ----- The squares repeat what the horns say, from across the street
for start, part in ((2, {0: HOOK, 2: HOOK}), (6, SONG), (14, {0: HOOK, 2: HOOK})):
    for k, x in part.items():
        for a, n, l in notes(x): psg(1, start + k, a, l * .9, n + 12, 0x02, 3); psg(2, start + k, a + .5, l * .9, n + 12, 0x02, 7)
for b in range(18, 22):
    for a in range(16):
        n = tones(b, a / 2, (12, 24)); n = n[[0, 2, 1, 3, 2, 4, 3, 5, 4, 3, 5, 4, 2, 3, 1, 2][a]]
        psg(1, b, a * .5, .42, n, 0x02, 2 if a % 4 == 0 else 4); psg(2, b, a * .5 + .75, .42, n, 0x02, 7)

# ----- Knuckles' drummer. Whatever's heavy are his feet, and there's one of them at the start of every bar. And people shout at him
for b in range(BARS):
    one = SLAM if b % 2 == 0 else STOMP
    if b in (0, 1, 22): s = [(0, STOMP), (1, SNARE), (2, SNARE)] + ([(3, SNARE)] if b == 0 else [(3, SCRATCH)]) + [(4, SLAM if b else STOMP), (5, TOM3), (6, SCRATCH if b else WOO)] + ([(7.5, SNARE)] if b else [])
    elif b == 23: s = [(0, STOMP), (.5, SNARE), (1, DROP), (2, SNARE), (3, DROP), (4, TOM1), (4.5, TOM2), (5, TOM3), (5.5, TOM4), (6, COMEON)]
    else:
        s = [(0, one), (1, SCRATCH), (2, BIG), (3, SCRATCH), (3.5, DROP), (4, DROP), (6, BIG)]
        s += {3: [(5, WOO), (7, TOM1), (7.5, TOM3)], 1: [(5, HEY), (6.5, BIG), (7, TOM1), (7.5, TOM3)], 0: [(5, DROP), (7, SCRATCH)], 2: [(5, DROP), (7, GO)]}[b % 4]
    for a, n in s: drum(b, a, n)
    # A stamp from the low end under it, and noise on top
    psg(3, b, 0, .9, 0, 0x03, 0)
    for a in range(16):
        hit = any(x == a * .5 and n in (SNARE, BIG) for x, n in s)
        if a < 2 or a % 2 and not hit and a not in (7, 15) or b in (0, 1, 22, 23) and not hit: continue
        psg(3, b, a * .5, .48, 0, 0x02 if hit or a == 14 and b % 2 else 0x01, 0 if hit else 2 if a % 4 == 0 else 4)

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
            held = sings and l >= 18
            flag('mod', held, *((0xf0, 0x0a, 0x01, 0x09, 0x04) if held else (0xfa,)))      # Vibrato, wide and shameless, but only on notes that stay for a while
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
