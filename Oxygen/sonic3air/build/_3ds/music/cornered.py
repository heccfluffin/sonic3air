# "Cornered!", what Eggspionage's meetings switch to when nearly everybody accuses the same one. D minor, and in a hurry.
# It's the tune of "Who's the spy?" (meeting.py), chased.
# In the middle, the song of this very game's mini-bosses joins the chase: its creeping half steps, and the tune that breaks out of them, both reworked.
# And before the end, the detectives arrive: a verse and the chorus of "Team Chaotix" (Sonic Heroes), reworked as well.
# Writes a file for the game's own sound driver: python3 cornered.py cornered.smps
# There's no sound in here, only numbers: the driver takes the instruments that most of the game's songs share, and the drums, from the player's ROM.
import re, sys

E8 = 11                                   # Frames of an eighth note: 164 beats per minute
BAR = 8 * E8
BARS = 60
N = {n: i for i, n in enumerate('C C# D Eb E F F# G G# A Bb B'.split())}; N.update({'Db': 1, 'D#': 3, 'Gb': 6, 'Ab': 8, 'A#': 10})
def p(s): return N[s[:-1]] + 12 * (int(s[-1]) + 1)
def notes(s): return [(float(a), p(n), float(l)) for a, n, l in re.findall(r'([\d.]+)([A-G][#b]?\d),([\d.]+)', s)]

# ----- The game's instruments
# Where they are in the ROM. The song only has their addresses, whoever plays it puts them in there (see N3DS_VOICE_MARK)
SHARED, CARNIVAL = 0x2e77d8, 0x2ceb5b     # What most songs share, and Carnival Night's own set
VOICES = []
def rom(bank, k): VOICES.append(bank + k * 25); return len(VOICES) - 1
BASS, POP, STAB, LEAD, BRASS = [rom(SHARED, k) for k in (0x15, 0x14, 0x06, 0x03, 0x0a)]
FLUTE, PLUCK, ORGAN, STRINGS, BELLS = [rom(SHARED, k) for k in (0x0f, 0x12, 0x18, 0x19, 0x10)]
CITY, LIGHTS = rom(SHARED, 0x1c), rom(SHARED, 0x21)                      # Hydrocity's lead, and what answers it there
FAIR, SLAP, PIPE, WHISTLE = [rom(CARNIVAL, k) for k in (0, 1, 3, 4)]      # Carnival Night's lead, bass, second lead and whistle
SINGS = (LEAD, BRASS, FLUTE, STRINGS, ORGAN, CITY, FAIR, PIPE, WHISTLE)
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
BOOM = 0x9d                               # Carnival Night's kick, the biggest one there is, for the start of a bar

# Chords: the bass, its seventh, and what's on top of it. With a | there are two in a bar
CH = {'G7': ('G1', 10, 'G3 B3 D4'), 'A': ('A1', 12, 'A3 C#4 E4'), 'Ab': ('Ab1', 12, 'Ab3 C4 Eb4'), 'Dm': ('D2', 10, 'A3 D4 F4'), 'Bb': ('Bb1', 9, 'Bb3 D4 F4'), 'C': ('C2', 10, 'G3 C4 E4'), 'Am': ('A1', 10, 'A3 C4 E4'), 'Gm': ('G1', 10, 'Bb3 D4 G4'), 'A7': ('A1', 10, 'G3 C#4 E4'),
      'F': ('F1', 9, 'A3 C4 F4'), 'Bo': ('B1', 9, 'B3 D4 F4'), 'C#o': ('C#2', 9, 'G3 C#4 E4'), 'Dm6b': ('D2', 9, 'Bb3 D4 F4'), 'Dm6': ('D2', 9, 'B3 D4 F4')}
PROG = ('Dm Dm|C Bb A7 ' + 'Dm Dm Bb C Dm Dm Gm A7 ' + 'Dm Bb C Am Dm Bb Gm A7 ' + 'Bb C Dm Dm|C Bb C F A7 ' + 'Dm Dm6b Dm6 Dm6b Dm Gm|Dm Dm|Bb A7 ' + 'Gm A7 Dm Bb Gm C A7 A7 ' + 'Dm|F Dm|Gm Dm|Bb Gm ' + 'Dm F G7 A Dm F G7 A7 ' + 'Bb Bo C C#o').split()
assert len(PROG) == BARS
def chord(b, a): c = PROG[b % BARS].split('|'); return CH[c[-1] if a >= 4 else c[0]]
def tones(b, a, octaves): return sorted(p(x) + o for x in chord(b, a)[2].split() for o in octaves)

def play(ch, start, part, ins, vol, pan=0, up=0, short=.95):
    for k, s in part.items():
        for a, n, l in notes(s): fm(ch, start + k, a, l * short, n + up, ins, vol, pan)
def lead(start, part, ins, vol, up=0, short=.95): play(2, start, part, ins, vol, 0, up, short)
def second(start, part, ins, vol):
    # A third or more below the melody, always from the chord
    for k, s in part.items():
        for a, n, l in notes(s): fm(5, start + k, a, l * .95, max(x for x in tones(start + k, a, (-12, 0, 12, 24)) if x <= n - 3), ins, vol, 1)

# ----- All eyes on one of them
lead(0, {0: '0D5,.9 1.5D5,.9 3D5,.9 4F5,.9 5E5,.9 6D5,1.8', 1: '0D5,.9 1.5D5,.9 3D5,.9 4G5,.9 5E5,.9 6C5,1.8', 2: '0F5,.9 1.5F5,.9 3F5,.9 4Bb5,.9 5A5,.9 6F5,1.8', 3: '0E5,.5 .5G5,.5 1A5,.5 1.5G5,.5 2E5,.5 2.5C#5,.5 3A4,1 4C#5,.9 5E5,.9'}, BRASS, 0x05)

# ----- The tune, chased
CHASE = {-1: '6A4,1 7C5,1', 0: '0D5,1.9 2D5,.5 2.5E5,.5 3F5,.9 4E5,.9 5D5,.9 6C5,.9 7A4,.9', 1: '0D5,3.5 5A4,.5 5.5C5,.5 6D5,.9 7F5,.9', 2: '0G5,1.4 1.5F5,1.4 3D5,1 4Bb4,1.9 6D5,.9 7F5,.9', 3: '0E5,3.5 5G4,.5 5.5Bb4,.5 6C5,.9 7E5,.9',
         4: '0F5,1.9 2F5,.5 2.5G5,.5 3A5,.9 4G5,.9 5F5,.9 6E5,.9 7C5,.9', 5: '0D5,3.5 5F5,.5 5.5G5,.5 6A5,.9 7C6,.9', 6: '0Bb5,1.4 1.5A5,1.4 3G5,1 4D5,1.9 6G5,.9 7Bb5,.9', 7: '0A5,1.4 1.5G5,1.4 3E5,1 4C#5,1.4 5.5E5,.5 6G5,.9 7A5,.9'}
lead(4, CHASE, CITY, 0x04)

# ----- And louder, higher, by two of them
HUNT = {0: '0A5,3 3F5,1 4D5,1 5E5,1 6F5,1 7A5,1', 1: '0Bb5,1.4 1.5A5,1.4 3F5,1 4D5,2.9 7F5,1', 2: '0G5,3 3E5,1 4C5,1 5D5,1 6E5,1 7G5,1', 3: '0A5,1.4 1.5G5,1.4 3E5,1 4C5,2.9 7E5,1',
        4: '0D6,3 3A5,1 4F5,1 5G5,1 6A5,1 7D6,1', 5: '0C6,1.4 1.5Bb5,1.4 3F5,1 4D5,2.9 7F5,1', 6: '0Bb5,1 1A5,1 2G5,1 3Bb5,1 4A5,1 5G5,1 6F5,1 7D5,1', 7: '0E5,1.4 1.5C#5,1.4 3E5,1 4G5,1 5A5,1 6C#6,1.8'}
lead(12, HUNT, LEAD, 0x03); second(12, HUNT, STAB, 0x06)

# ----- Long notes over the gallop, three against four
PLEA = {0: '0D5,3 3F5,3 6Bb5,2', 1: '0G5,3 3E5,3 6C5,2', 2: '0F5,3 3A5,3 6D6,2', 3: '0A5,3.8 4G5,2 6E5,2', 4: '0D5,3 3F5,3 6Bb5,2', 5: '0C6,3 3G5,3 6E5,2', 6: '0F5,3 3C6,3 6A5,2', 7: '0A5,1 1G5,1 2E5,1 3C#5,1 4E5,1 5G5,1 6A5,1 7C#6,1'}
lead(20, PLEA, PIPE, 0x02); second(20, PLEA, STRINGS, 0x07)

# ----- Look who's behind them: half a step up, another one, and back again. And then it breaks out
CREEP = {0: '0A5,2.9 3A5,.9 4A5,.9 5A5,.45 5.5A5,.45 6A5,1.8', 1: '0Bb5,2.9 3Bb5,.9 4Bb5,.9 5Bb5,.45 5.5Bb5,.45 6Bb5,1.8', 2: '0B5,2.9 3B5,.9 4B5,.9 5B5,.45 5.5B5,.45 6B5,1.8', 3: '0Bb5,2.9 3Bb5,.9 4A5,.45 4.5Bb5,.45 5A5,.45 5.5F5,.45 6D5,1.8',
         4: '2D5,1.9 4C6,1.9 6Bb5,.95 7A5,2.9', 5: '2G5,1.9 4Bb5,1.9 6A5,.95 7F5,3.8', 6: '3D5,.45 3.5E5,.45 4F5,.9 5G5,.95 6F5,.95 7A5,4.8', 7: '4G5,.45 4.5A5,.45 5C#6,.9 6E6,1.8'}
lead(28, CREEP, BRASS, 0x01); second(28, CREEP, STAB, 0x05)

# ----- No way out: runs up and down
TRAP = {0: '0G5,.5 .5A5,.5 1Bb5,1 2D5,1 3G5,1 4Bb5,.5 4.5A5,.5 5G5,1 6D5,1.8', 1: '0A5,.5 .5G5,.5 1E5,1 2C#5,1 3E5,1 4G5,.5 4.5E5,.5 5C#5,1 6A4,1.8', 2: '0D5,.5 .5E5,.5 1F5,1 2A4,1 3D5,1 4F5,.5 4.5G5,.5 5A5,1 6D5,1.8', 3: '0F5,1.4 1.5D5,1.4 3Bb4,1 4D5,1 5F5,1 6Bb5,1.8',
        4: '0Bb5,.5 .5A5,.5 1G5,1 2D5,1 3G5,1 4A5,.5 4.5Bb5,.5 5D6,1 6Bb5,1.8', 5: '0C6,.5 .5Bb5,.5 1G5,1 2E5,1 3G5,1 4E5,.5 4.5G5,.5 5C6,1 6G5,1.8', 6: '0A5,1.4 1.5C#6,1.4 3E6,1 4C#6,1.4 5.5A5,1.4 7G5,1', 7: '0A5,.5 .5G5,.5 1E5,.5 1.5C#5,.5 2G5,.5 2.5E5,.5 3C#5,.5 3.5A4,.5 4C#5,.5 4.5E5,.5 5G5,.5 5.5A5,.5 6C#6,1.8'}
lead(36, TRAP, FAIR, 0x02); second(36, TRAP, STAB, 0x07)

# ----- The detectives are on the case: questions with a pause after each of them, a riff that everybody plays together...
CASE = {0: '1D5,.9 2D5,.9 3C5,.9 4D5,1.9 6D5,.9 7C5,.9', 1: '0D5,1.4 2D5,1.9 4F5,.45 4.5G5,.45 5F5,.9 6A5,.9 7A5,.95', 2: '0A5,.9 1D5,.9 2D5,.9 3C5,.9 4F5,1.4 5.5F5,1.4 7G5,.95', 3: '0G5,.9 1F5,.9 2G5,.9 3Ab5,1.9 5G5,.9 6D5,.9 7F5,.9'}
lead(44, CASE, LEAD, 0x01); second(44, CASE, STAB, 0x06)
# ... and the verdict
VERDICT = {0: '0D6,3.8 4F6,1.9 6E6,1.9', 1: '0G5,1.9 2A5,.9 3G5,1.9 5F5,2.8', 2: '0G5,.9 1F5,1.9 3G5,1.9 5F5,1.9 7A5,1', 3: '0A5,4.8 5C#6,.9 6E6,.9 7C#6,.9',
           4: '0D6,1.9 2F6,1.9 4E6,.9 5D6,.9 6C6,.9 7Bb5,.9', 5: '0G5,1.9 2A5,.9 3G5,1.9 5F5,.9 6A5,.9 7C6,.9', 6: '0D6,.9 1B5,1.9 3D6,1.9 5C6,1.9 7E6,1', 7: '0E6,2.8 3C#6,.9 4A5,.45 4.5Bb5,.45 5B5,.45 5.5C6,.45 6C#6,1.8'}
lead(48, VERDICT, BRASS, 0x00); second(48, VERDICT, STAB, 0x05)

# ----- And the walls come closer, half a step at a time
WALLS = {0: '0Bb4,1.4 1.5D5,1.4 3F5,1 4Bb4,1.4 5.5D5,1.4 7F5,1', 1: '0B4,1.4 1.5D5,1.4 3F5,1 4B4,1.4 5.5D5,1.4 7Ab5,1', 2: '0C5,1.4 1.5E5,1.4 3G5,1 4C5,1.4 5.5E5,1.4 7Bb5,1', 3: '0C#5,1 1E5,1 2G5,1 3Bb5,1 4A5,3.6'}
lead(56, WALLS, BRASS, 0x03); second(56, WALLS, STAB, 0x05)

# ----- The echo: a second player, a bit late, out of tune by a hair, and further away
for s, l, n, ins, vol, pan, x in sorted(FM[2]): FM[3].append((s + 16, l, n, ins, vol + 0x0b, 1 if (s // BAR) % 2 else -1, 0))

# ----- The bass gallops: what's added to the root, 's' its seventh, 'n' right next to the one that follows
RIDE = [[(0, 0), (1, 0), (1.5, 0), (2, 12), (3, 0), (3.5, 0), (4, 's'), (5, 0), (5.5, 0), (6, 7), (7, 0), (7.5, 'n')],
        [(0, 0), (1, 0), (1.5, 0), (2, 12), (2.5, 's'), (3, 7), (3.5, 0), (4, 0), (4.5, 12), (5, 0), (6, 's'), (6.5, 7), (7, 0), (7.5, 'n')]]
UNISON = [(0, 0), (.5, 0), (1, -2), (2, 0), (3, 1), (4, 1), (5, 0), (6, 7), (7, -2), (7.5, -2)]
for b in range(BARS):
    g = [(0, 0), (1.5, 0), (3, 0), (4, 0), (5, 7), (6, 's'), (7, 0), (7.5, 0)] if b < 3 else [(k * .5, 12 if k % 4 == 2 else 0) for k in range(16)] if b == 3 or b >= 56 else [(0, 0), (.5, 0), (1, 0), (3, 0), (3.5, 0), (4, 0), (4.5, 0), (5, 0), (6, 12), (7, 0), (7.5, 0)] if 44 <= b < 47 else UNISON if b == 47 else [(k * .5, 12 if k in (4, 6) else 0) for k in range(14)] + [(7, 's'), (7.5, 'n')] if b >= 48 else RIDE[b % 2]
    for a, i in g:
        root, seventh, _ = chord(b, a); r = p(root); r += 12 if r < p('F1') else 0
        nx = p(chord(b + 1, 0)[0]); nx += 12 if nx < p('F1') else 0
        n = (nx - 1 if nx > r else nx + 1) if i == 'n' else r + (seventh if i == 's' else i)
        fm(1, b, a, .8 if (a + .5) not in [x for x, _ in g] else .42, n + 12, POP if i == 12 else BASS, 0x02 if a in (0, 4) else 0x05)

# ----- The clock: a figure that never stops. And hits together with the intro's melody
FIGURE = [[0, 3, 0, 4, 0, 5, 0, 4, 0, 3, 0, 4, 1, 5, 2, 4], [0, 3, 1, 4, 2, 5, 1, 4, 0, 3, 1, 4, 2, 5, 4, 3]]
for b in range(BARS):
    if b == 47: play(4, b, {0: CASE[3]}, STAB, 0x04, -1, -12)
    elif b < 3 or b >= 56:
        for a in (0, 1.5, 3, 4, 5, 6) if b < 3 else (0, 1.5, 3, 4, 5.5, 7):
            v = tones(b, a, (0,)); fm(4, b, a, .8, v[0], STAB, 0x04, -1)
            if b < 3: fm(5, b, a, .8, v[1], STAB, 0x04, 1)
    else:
        for a in range(16): fm(4, b, a * .5, .47, tones(b, a / 2, (12, 24))[FIGURE[b % 2][a]], PLUCK, 0x09 if a % 4 == 0 else 0x0d, -1)
    if 4 <= b < 12:
        for a, i in ((0, 1), (1.5, 1), (3, 2), (4.5, 1), (6, 2), (7, 1)): fm(5, b, a, .7, tones(b, a, (0,))[i], STAB, 0x05 if a == 0 else 0x08, 1)
    for a in range(16):
        n = tones(b, a / 2, (24,)); n = (n + [n[0] + 12])[[3, 2, 1, 0][a % 4]]
        psg(1, b, a * .5, .45, n, 0x02, 2 if a % 4 == 0 else 4); psg(2, b, a * .5 + .75, .45, n, 0x02, 7)

# ----- The drums don't stop either
def beat(b, s):
    for a, n in s: drum(b, a, BOOM if n == KICK and a == 0 else n)
for b in range(BARS):
    if b < 3: s = [(0, KICK), (1.5, KICK), (3, KICK), (4, SNARE), (5, SNARE), (6, SNARE), (6.5, TOM1), (7, TOM2), (7.5, TOM3)]
    elif b in (3, 59): s = [(k * .5, SNARE) for k in range(12)] + [(6, TOM1), (6.5, TOM2), (7, TOM3), (7.5, TOM4)]
    elif b == 47: s = [(0, SNARE), (1, KICK), (2, SNARE), (3, KICK), (4, SNARE), (5, SNARE), (6, SNARE), (6.5, TOM2), (7, SNARE), (7.5, TOM4)]
    elif b >= 56: s = [(0, KICK), (1, SNARE), (1.5, KICK), (2, SNARE), (3, KICK), (4, KICK), (5, SNARE), (5.5, KICK), (6, SNARE), (7, KICK), (7.5, SNARE)]
    elif b % 8 == 3: s = [(0, KICK), (1, KICK), (2, SNARE), (3, KICK), (4, SNARE), (4.5, SNARE), (5, TOM1), (5.5, TOM1), (6, TOM2), (6.5, TOM2), (7, TOM3), (7.5, TOM4)]
    else: s = [(0, KICK), (1, KICK), (1.5, HIGHHIT), (2, SNARE), (3, KICK), (3.5, LOWHIT), (4, KICK), (5, KICK), (5.5, HIGHHIT), (6, SNARE), (7, KICK if b % 2 else TOM2), (7.5, SNARE if b % 2 else TOM3)]
    beat(b, s)
    if b in (0, 4, 12, 20, 28, 32, 36, 44, 48, 52, 56): DAC[:] = [e for e in DAC if e[0] != b * BAR]; drum(b, 0, CRASH)
    for a in range(16):
        hit = any(x == a * .5 and n == SNARE for x, n in s)
        psg(3, b, a * .5, .48, 0, 0x02 if hit else 0x01, 0 if hit else 2 if a % 2 == 0 else 5)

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
