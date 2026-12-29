# "Who's the spy?", the song of Eggspionage's meetings. D dorian, laid back.
# Writes a file for the game's own sound driver: python3 meeting.py meeting.smps
# The notes and the FM instruments are this port's own. The drums are only numbers in here, the driver takes their sound from the player's ROM.
import math, re, sys

E8 = 16                                   # Frames of an eighth note: 112.5 beats per minute
BAR = 8 * E8
BARS = 40
N = {n: i for i, n in enumerate('C C# D Eb E F F# G G# A Bb B'.split())}
def p(s): return N[s[:-1]] + 12 * (int(s[-1]) + 1)
def notes(s): return [(float(a), p(n), float(l)) for a, n, l in re.findall(r'([\d.]+)([A-G][#b]?\d),([\d.]+)', s)]

# ----- Instruments: algorithm, feedback, and four operators with (multiple, level, attack in seconds, decay in dB/s, sustain in dB, decay after it, release, detune)
VOICES = {
    'bass':    (0, 6, (1, 25, 0, 45, 18, 10, 200, 0), (3, 38, 0, 70, 27, 24, 200, 0), (1, 15, 0, 26, 12, 8, 200, 1), (1, 0, 0, 12, 9, 7, 260, 0)),
    'pop':     (4, 6, (1, 15, 0, 60, 24, 24, 200, 0), (1, 0, 0, 20, 12, 18, 260, 0), (3, 22, 0, 110, 36, 40, 200, 2), (1, 3, 0, 26, 15, 22, 260, 0)),
    'sub':     (4, 3, (1, 34, 0, 20, 21, 8, 200, 0), (1, 0, 0, 5, 9, 5, 160, 0), (2, 40, 0, 60, 39, 30, 200, 0), (1, 12, 0, 30, 30, 20, 200, 0)),
    'epiano':  (4, 2, (14, 40, 0, 90, 36, 30, 90, 0), (1, 5, 0, 16, 24, 9, 90, 0), (1, 33, 0, 22, 21, 12, 90, 0), (1, 2, 0, 13, 21, 8, 90, 2)),
    'vibes':   (4, 1, (4, 34, 0, 50, 24, 20, 60, 0), (1, 0, 0, 14, 21, 10, 60, 0), (10, 40, 0, 120, 39, 40, 60, 0), (1, 10, 0, 20, 21, 14, 60, 3)),
    'voices':  (4, 3, (1, 28, .05, 5, 3, 1, 60, 0), (1, 3, .04, 3, 3, 0, 60, 6), (3, 36, .07, 6, 3, 1, 60, 0), (1, 4, .05, 3, 3, 0, 60, 2)),
    'ocarina': (4, 4, (2, 33, .02, 4, 3, 1, 70, 0), (1, 0, .02, 6, 3, 1, 90, 0), (1, 44, .02, 10, 9, 2, 60, 0), (2, 22, .03, 10, 6, 2, 90, 2)),
    'guitar':  (4, 6, (3, 27, 0, 14, 12, 5, 80, 0), (1, 1, 0, 7, 9, 4, 130, 6), (1, 26, 0, 12, 9, 5, 80, 0), (1, 2, 0, 7, 9, 4, 130, 2)),
    'brass':   (4, 5, (1, 25, .04, 18, 6, 3, 80, 0), (1, 1, .015, 6, 3, 1, 130, 6), (1, 28, .05, 14, 6, 3, 80, 0), (1, 2, .02, 6, 3, 1, 130, 2)),
    'warm':    (4, 4, (1, 27, .03, 6, 6, 1, 70, 0), (1, 0, .03, 4, 3, 1, 90, 2), (2, 34, .04, 8, 6, 2, 70, 0), (1, 5, .03, 4, 3, 1, 90, 6)),
    'clav':    (4, 6, (3, 24, 0, 60, 27, 30, 200, 0), (1, 1, 0, 34, 21, 26, 200, 0), (1, 20, 0, 50, 24, 30, 200, 3), (2, 8, 0, 40, 24, 30, 200, 0)),
    'strings': (4, 4, (1, 28, .10, 4, 3, 0, 50, 0), (1, 3, .12, 3, 3, 0, 40, 7), (1, 36, .12, 4, 3, 0, 50, 0), (1, 3, .12, 3, 3, 0, 40, 3)),
}
ORDER = list(VOICES)
def rate(db): return 0 if db <= 0 else max(1, min(31, round((4 + 4 * math.log2(114 * db / 96)) / 2)))
def attack(t): return 31 if t <= 0 else max(8, min(30, round((4 + 4 * math.log2(8.3 / t)) / 2)))
def voice(v):
    alg, fb, *ops = v
    carriers = {0: (3,), 1: (3,), 2: (3,), 3: (3,), 4: (1, 3), 5: (1, 2, 3), 6: (1, 2, 3), 7: (0, 1, 2, 3)}[alg]
    out = [fb << 3 | alg]
    out += [o[7] << 4 | min(o[0], 15) for o in ops]
    out += [(1 << 6 if o[0] > 1 else 0) | attack(o[2]) for o in ops]
    out += [rate(o[3]) for o in ops]
    out += [rate(o[5]) for o in ops]
    out += [min(15, round(o[4] / 3)) << 4 | max(1, min(15, round((4 + 4 * math.log2(114 * o[6] / 96) - 2) / 4))) for o in ops]
    out += [o[1] | (0x80 if k in carriers else 0) for k, o in enumerate(ops)]
    assert len(out) == 25
    return bytes(out)

# ----- What everybody plays: (first frame, frames, note, instrument, volume, side, from how many halftones away it slides)
FM = {k: [] for k in range(1, 6)}
PSG = {k: [] for k in range(1, 4)}
DAC = []
def fm(ch, b, a, l, n, ins, vol, pan=0, slide=0): FM[ch].append((b * BAR + round(a * E8), max(round(l * E8), 2), n, ins, vol, pan, slide))
def psg(ch, b, a, l, n, env, vol): PSG[ch].append((b * BAR + round(a * E8), max(round(l * E8), 2), n, env, vol, 0, 0))
def drum(b, a, n): DAC.append((b * BAR + round(a * E8), n))
KICK, SNARE, TOM1, TOM2, TOM3, TOM4, LOWHIT, HIT, HIGHHIT, CRASH, CLAP = 0x86, 0x81, 0x82, 0x83, 0x84, 0x85, 0x8a, 0x8b, 0x8c, 0x88, 0x8f

CH = {'Dm7': ('D2', 'F4', 'C5'), 'G9': ('G1', 'F4', 'B4'), 'Bb': ('Bb1', 'F4', 'D5'), 'C': ('C2', 'G4', 'E5'), 'Am7': ('A1', 'G4', 'C5'),
      'Gm9': ('G1', 'F4', 'Bb4'), 'Em': ('E2', 'G4', 'D5'), 'A7': ('A1', 'G4', 'C#5')}
TONES = {'Dm7': 'D F A C', 'G9': 'G B D F', 'Bb': 'Bb D F A', 'C': 'C E G Bb', 'Am7': 'A C E G', 'Gm9': 'G Bb D F', 'Em': 'E G Bb D', 'A7': 'A C# E G'}
A = 'Dm7 G9 Dm7 G9 Dm7 G9 Bb C'
PROG = ('Dm7 G9 Dm7 G9 ' + A + ' ' + A + ' Bb Am7 Gm9 Dm7 Bb C Em A7 Dm7 Dm7 Bb A7 ' + A).split()
assert len(PROG) == BARS

# The theme: a short pickup into a long note, and then it breathes
THEME = {-1: '6A4,1 7C5,1', 0: '0D5,3 3C5,1 4A4,3.5', 1: '0B4,5 6A4,1 7C5,1', 2: '0D5,3 3E5,1 4F5,3.5', 3: '0E5,5 6A4,1 7C5,1', 4: '0D5,3 3C5,1 4A4,3.5', 5: '0B4,5 6C5,1 7D5,1',
         6: '0F5,1.5 1.5E5,1.5 3D5,1 4D5,2 6D5,1 7E5,1', 7: '0G5,1.5 1.5E5,1.5 3D5,3'}
# The second time around with a few turns
THEME2 = {**THEME, 1: '0B4,4.5 5A4,.5 5.5B4,.5 6A4,1 7C5,1', 3: '0E5,4 4F5,.5 4.5E5,.5 5D5,1 6A4,1 7C5,1', 5: '0B4,4 5.5B4,.5 6C5,1 7D5,1'}
# The answer: longer notes, and it ends with a question
ANSWER = {0: '0F5,6 6E5,1 7D5,1', 1: '0E5,1.5 1.5D5,1.5 3C5,4.5', 2: '0D5,6 6C5,1 7Bb4,1', 3: '0A4,5 6D5,1 7E5,1', 4: '0F5,6 6G5,1 7A5,1', 5: '0G5,1.5 1.5E5,1.5 3C5,4.5', 6: '0D5,1.5 1.5E5,1.5 3G5,5', 7: '0C#5,6'}
# The theme's first three notes in triplets, over a beat that's half as fast
SWAP = {0: '0D5,1.3 1.333C5,1.3 2.667A4,1.3 4D5,1.3 5.333E5,1.3 6.667F5,1.3', 1: '0F5,1.3 1.333E5,1.3 2.667D5,4.5', 2: '0D5,1.3 1.333C5,1.3 2.667Bb4,1.3 4D5,1.3 5.333F5,1.3 6.667G5,1.3', 3: '0G5,1.3 1.333F5,1.3 2.667E5,1.3 4C#5,2'}
def sing(ins, start, part, vol, second=None):
    for k, s in part.items():
        b = start + k
        for a, n, l in notes(s):
            fm(2, b, a, l * .97, n, ins, vol + (0 if l >= 1.4 else 3), 0, -2 if ins in ('guitar', 'brass') and l >= 4 else 0)
            if second:
                m = n - 3
                while m % 12 not in [N[x] for x in TONES[PROG[b % BARS]].split()]: m -= 1
                fm(3, b, a, l * .97, m, second, vol + 7, 1)
            else:
                fm(3, b, a + 1.5, l * .97, n, ins, vol + 15, -1 if b & 1 else 1)
sing('voices', 4, THEME, 0x0e)
sing('ocarina', 12, THEME2, 0x0f)
sing('guitar', 20, ANSWER, 0x0e)
sing('vibes', 28, SWAP, 0x0b)
sing('brass', 32, THEME2, 0x0f, 'brass')

# Riffs, while the melody holds a note. They take the place of the echo
RIFFS = []
def riff(ins, b, s, vol, pan=0):
    for a, n, l in notes(s): RIFFS.append((b * BAR + round(a * E8), max(round(l * E8), 2), n, ins, vol, pan, 0))
riff('vibes', 5, '2A5,.5 2.5B5,.5 3D6,1 4B5,.5 4.5A5,1.5', 0x12, 1)
riff('epiano', 7, '2G#5,.5 2.5A5,.5 3E5,.5 3.5D5,.5 4B4,1.5', 0x10, -1)
riff('vibes', 9, '2F5,.5 2.5G5,.5 3A5,.5 3.5B5,.5 4D6,1.5', 0x12, 1)
riff('brass', 11, '5D5,.5 5.5E5,.5 6G5,.5 6.5A5,1', 0x18, -1)
riff('epiano', 13, '2F5,.5 2.5E5,.5 3D5,1 4F5,1.5', 0x0e, -1)
riff('guitar', 15, '2B4,.5 2.5D5,.5 3G5,.5 3.5F5,.5 4D5,1.5', 0x18, 1)
riff('epiano', 17, '2D5,.5 2.5F5,.5 3G5,.5 3.5G#5,.5 4A5,1.5', 0x0e, -1)
riff('brass', 19, '5G4,.5 5.5Bb4,.5 6C5,.5 6.5E5,1', 0x16, 1)
riff('vibes', 20, '3A5,.5 3.5Bb5,.5 4D6,2', 0x13, 1); riff('vibes', 22, '3A5,.5 3.5Bb5,.5 4G5,2', 0x13, -1)
riff('epiano', 23, '2D5,.5 2.5E5,.5 3F5,.5 3.5A5,.5 4C6,1.5', 0x10, 1); riff('vibes', 24, '3D5,.5 3.5F5,.5 4A5,2', 0x13, -1)
riff('guitar', 27, '2A4,.5 2.5C#5,.5 3E5,.5 3.5G5,.5 4Bb5,.5 4.5A5,.5 5G5,.5 5.5E5,.5 6C#5,1.5', 0x14, 1)
riff('ocarina', 31, '5A4,.667 5.667C5,.667 6.333D5,.667 7E5,1', 0x14, -1)
SWAPPED = [(s, s + l) for s, l, *_ in RIFFS]
FM[3] = [e for e in FM[3] if not any(e[0] < z and e[0] + e[1] > a for a, z in SWAPPED)] + RIFFS

# The bass: pops, runs and slides
for b, c in enumerate(PROG):
    r = p(CH[c][0]); nx = p(CH[PROG[(b + 1) % BARS]][0]); q = .5
    if 28 <= b < 32:
        s = r if r >= p('C2') else r + 12
        line = [(0, s, 5, 0), (6, s, 1, 0), (8, s, 3, 0), (11, s + 12, 3, 7), (14, s + 10, 2, 0)] if b % 2 == 0 else [(0, s, 5, 0), (6, s, 1, 0), (8, s + 3, 3, 0), (11, s + 12, 2, 5), (13, s + 7, 1, 0), (14, s + 5, 2, 0)]
        for a, n, l, g in line: fm(1, b, a * q, l * q * .95, n, 'sub', 0x07, 0, -g)
        continue
    up = nx if nx >= r - 2 else nx + 12                            # Climbs into the next chord
    run = [(up - 5, 0), (up - 3, 0), (up - 2, 0), (up - 1, 0)]
    if b < 4 and b % 2 == 0: line = [(0, r, 3, 0), (3, r + 12, 1, 0), (6, r, 1, 0), (8, r, 2, 0), (11, r + 12, 1, 0), (12, r + 10, 2, 0), (14, r + 7, 2, 0)]
    elif 20 <= b < 24: line = [(0, r, 5, 0), (6, r + 7, 2, 0), (8, r + 12, 3, 2), (11, r + 10, 1, 0), (12, r + 7, 2, 0), (14, up - 2, 1, 0), (15, up - 1, 1, 0)]
    elif 24 <= b < 28: line = [(k * 4 + a, r + d, l, 0) for k in range(4) for a, d, l in ((0, 0, 2), (2, 12, 1), (3, 12, 1))][:9] + [(12, run[0][0], 1, 0), (13, run[1][0], 1, 0), (14, run[2][0], 1, 0), (15, run[3][0], 1, 0)]
    elif b % 8 == 3 and b >= 11: line = [(0, r, 2, 0), (2, r + 12, 1, 0), (3, r, 1, 0), (4, r + 12, 1, 0), (6, r + 10, 1, 0), (7, r + 7, 1, 0), (8, r + 5, 1, 0), (9, r + 6, 1, 0), (10, r + 7, 1, 0), (11, r + 10, 1, 0), (12, r + 12, 2, 3), (14, up - 2, 1, 0), (15, up - 1, 1, 0)]
    elif b % 4 == 0: line = [(0, r, 3, 0), (3, r + 12, 1, 0), (6, r, 1, 0), (7, r + 12, 1, 0), (8, r, 2, 0), (10, r + 7, 1, 0), (12, r + 10, 2, 0), (14, r + 12, 1, 0), (15, r + 10, 1, 0)]
    elif b % 4 == 2: line = [(0, r, 3, 0), (3, r + 12, 1, 0), (5, r + 12, 1, 0), (6, r + 10, 1, 0), (7, r + 7, 1, 0), (8, r, 2, 0), (11, r, 1, 0), (12, r + 12, 2, 5), (14, r + 7, 2, 0)]
    elif b % 4 == 1: line = [(0, r, 3, 0), (3, r + 12, 1, 0), (6, r + 7, 1, 0), (7, r + 12, 1, 0), (8, r, 2, 0)] + [(10, run[0][0], 2, 0), (12, run[1][0], 2, 0), (14, run[2][0], 1, 0), (15, run[3][0], 1, 0)]
    else: line = [(0, r, 2, 0), (2, r + 12, 1, 0), (4, r, 1, 0), (6, r + 7, 1, 0), (7, r + 9, 1, 0), (8, r + 12, 3, 4), (11, r + 10, 1, 0), (12, r + 7, 1, 0), (13, r + 5, 1, 0), (14, up - 2, 1, 0), (15, up - 1, 1, 0)]
    for a, n, l, g in line:
        high = n >= r + 12 and l == 1
        fm(1, b, a * q, l * q * (.7 if high else .92), n, 'pop' if high or g else 'bass', 0x05 if a == 0 else 0x08, 0, -g)

# The middle: a warm second tune that moves while the melody holds its notes, and little stabs between the beats
WARM = {0: '0F4,2 2G4,2 4A4,2.5 6.5G4,1.5', 1: '0F4,2 2D4,2 4G4,2.5 6.5F4,1.5', 2: '0F4,2 2E4,2 4A4,2.5 6.5C5,1.5', 3: '0B4,2 2A4,2 4G4,2.5 6.5F4,1.5',
        4: '0F4,2 2G4,2 4A4,2.5 6.5G4,1.5', 5: '0F4,2 2D4,2 4G4,2.5 6.5A4,1.5', 6: '0Bb4,2 2G4,2 4F4,2.5 6.5G4,1.5', 7: '0E4,2 2G4,2 4Bb4,2.5 6.5G4,1.5'}
HIGH = {0: '0F4,4 4D4,3 7G4,1', 1: '0G4,4 4E4,3 7F4,1', 2: '0F4,4 4D4,3 7E4,1', 3: '0F4,4 4A4,3 7G4,1', 4: '0D4,4 4F4,3 7A4,1', 5: '0G4,4 4E4,3 7F4,1', 6: '0G4,4 4D4,3 7E4,1', 7: '0E4,4 4G4,4'}
for b, c in enumerate(PROG):
    v = [p(x) for x in CH[c][1:]]
    if 28 <= b < 32:
        for a in (0, 4):
            for k in (0, 1): fm(4 + k, b, a, 1.5, v[k], 'epiano', 0x0a, 1 if k else -1)
        continue
    for a, n, l in notes(HIGH[b - 20] if 20 <= b < 28 else WARM[b % 4 if b < 4 else (b - (32 if b >= 32 else 4)) % 8]):
        fm(4, b, a, l * .97, n, 'strings' if 20 <= b < 28 else 'warm', 0x0a if b >= 4 else 0x0e, -1)
    # Between the beats: chord notes in turns
    tones = sorted({p(CH[c][0]) % 12, v[0] % 12, v[1] % 12} | {N[TONES[c].split()[1]]})
    low = [60 + t if 60 + t <= 67 else 48 + t for t in tones]; low = sorted(low)
    stabs = [(2, 2), (3, 3), (6, 1), (10, 2), (11, 3), (14, 1)] if b % 2 == 0 else [(2, 1), (5, 2), (6, 3), (10, 2), (13, 1), (14, 3)]
    for a, k in stabs: fm(5, b, a * .5, .42, low[k % len(low)], 'clav', 0x09 if a % 4 == 2 else 0x0d, 1)

# The bells that never stop, and their echo
for b, c in enumerate(PROG):
    o = ('E6 A5 C#6 G6 A5 C#6 E6 A5' if c == 'A7' else 'D6 A5 C6 E6 A5 C6 D6 A5').split()
    for a, x in enumerate(o):
        if 24 <= b < 28:          # Twice as fast there
            for k in (0, .5): psg(1, b, a + k, .45, p(x) + (0 if k == 0 else 12 if a % 2 else -12), 0x02, 5); psg(2, b, a + k + .75, .45, p(x), 0x02, 9)
        else:
            psg(1, b, a, .95, p(x), 0x08, 2 if a in (0, 3, 6) else 4); psg(2, b, a + 1.5, .95, p(x), 0x08, 7 if a in (0, 3, 6) else 9)

# Drums, all in 16ths
def beat(b, s):
    for a, n in s: drum(b, a * .5, n)
for b in range(BARS):
    last = b % 8 == 3 and b > 4
    if b < 2: beat(b, [(0, KICK), (6, HIGHHIT), (7, LOWHIT), (10, KICK), (14, HIGHHIT), (15, LOWHIT)])
    elif 28 <= b < 32:
        beat(b, [(0, KICK), (6, KICK), (8, SNARE), (11, KICK), (14, HIGHHIT), (15, LOWHIT)] if b % 2 == 0 else [(0, KICK), (3, HIGHHIT), (8, SNARE), (10, KICK)] + ([(12, TOM1), (13.333, TOM2), (14.667, TOM3)] if b == 31 else [(14, KICK)]))
    elif last or b == 3:
        beat(b, [(0, KICK), (3, KICK), (4, SNARE), (6, KICK), (7, SNARE)] + ([(8, TOM1), (9, TOM1), (10, TOM2), (11, TOM2), (12, TOM3), (13, TOM3), (14, TOM4), (15, TOM4)] if b in (19, 39) else [(8, KICK), (10, SNARE), (11, TOM1), (12, TOM2), (13, TOM2), (14, TOM3), (15, TOM4)]))
    elif b % 4 == 3: beat(b, [(0, KICK), (4, SNARE), (6, KICK), (8, KICK), (10, KICK), (12, SNARE), (13, TOM2), (14, SNARE), (15, SNARE)])
    elif b % 2 == 0: beat(b, [(0, KICK), (3, HIGHHIT), (4, SNARE), (7, KICK), (10, KICK), (12, SNARE), (14, HIGHHIT), (15, LOWHIT)])
    else: beat(b, [(0, KICK), (2, LOWHIT), (3, KICK), (4, SNARE), (8, KICK), (10, KICK), (12, SNARE), (15, KICK)])
    for a in range(16):
        if b < 2 and a % 4 != 0: continue
        if 28 <= b < 32 and a % 2: continue
        if a % 2 and not (b >= 12 and a % 8 in (3, 7)): continue
        opened = (a % 16 == 14 and b % 2 == 0 and b >= 4) or a % 8 == 4 and 24 <= b < 28
        psg(3, b, a * .5, .48, 0, 0x02 if opened else 0x01, 1 if a % 4 == 2 else 3 if a % 2 == 0 else 5)

# ----- And all of it as bytes
HEADER = 6 + 6 * 4 + 3 * 6
def track(events, kind, at):
    out = bytearray(); now = 0; state = {}
    def flag(name, value, *data):
        if state.get(name) != value:
            state[name] = value; out.extend(data)
    def rest(frames):
        while frames > 0:
            out.extend((0x80, min(frames, 0x7f))); frames -= min(frames, 0x7f)
    if kind == 'psg3': out.extend((0xf3, 0xe7))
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
            flag('ins', ins, 0xef, ORDER.index(ins))
            flag('vol', vol, 0xe4, 0x7f - vol)
            flag('pan', pan, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan])
            sings = ins in ('voices', 'ocarina', 'guitar', 'brass', 'strings', 'warm')
            flag('mod', sings, *((0xf0, 0x14, 0x01, 0x02, 0x06) if sings else (0xfa,)))
            base = 0x81 - 12
        else:
            flag('ins', ins, 0xf5, ins); flag('vol', vol, 0xe4, (15 - vol) << 3); base = 0x81 - 36
        left = end - start
        steps = []
        if slide and left > 8:
            for d in range(abs(slide), 0, -1): steps.append((n + (d if slide > 0 else -d), 1 if abs(slide) > 4 else 2))
        for m, l in steps:
            out.extend((base + m, l)); out.append(0xe7); left -= l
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
voices = len(data)
for name in ORDER: data.extend(voice(VOICES[name]))
word = lambda v: bytes((v + 0x8000 & 0xff, v + 0x8000 >> 8))
head = word(voices) + bytes((6, 3, 1, 0)) + b''.join(word(q) + bytes(2) for q in places[:6]) + b''.join(word(q) + bytes(4) for q in places[6:])
assert len(head) == HEADER and len(data) < 0x8000
data[:HEADER] = head
if __name__ == '__main__':
    open(sys.argv[1], 'wb').write(data)
    print(len(data), 'bytes,', BARS * BAR / 60, 'seconds')
