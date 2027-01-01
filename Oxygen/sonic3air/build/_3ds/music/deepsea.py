# "Deep Sea Zone, Act 2" from Sonic Robo Blast 2 (Sonic Team Junior; music by Arrow and Shane Strife, mixed by CobaltBW), arranged the way Sonic 3 would have played it, and calmly: a round, soft lead
# (the one of Mushroom Hill), an electric piano that answers it, Hydrocity's bass and bells, and soft chords above it, where they don't get in its way. Wish by heccfluffin, for the Act Machine's acts under water. E minor.
# Writes a file for the game's own sound driver: python3 deepsea.py deepsea.smps
import sys
from songkit import *
import songkit
s = Song(15.625, 56); s.BAR = 125		# 115 beats per minute
BASS, BELLS = s.voice(SHARED, 0x15), s.voice(SHARED, 0x10)
LEAD, KEYS, SOFT = s.voice(0xe90a2, 2, True), s.voice(0xee1bf, 1), s.voice(0x2de0c7, 3)
PAD, ROUND = s.voice(SHARED, 1), s.voice(0x2de0c7, 3, True)
SNARE2 = 0x93
A0, B0, A1, C0 = 8, 20, 28, 40

# ----- Bass: a slow question at first, straight eighths for the tune, and long steps down into the dark
Q = '0E2,.5 .5B1,.5 1D2,.5 1.5E2,.5 2A2,.5 2.5G2,1 3.5E2,1 4.5B1,.5 5D2,.5 5.5E2,.5 6B1,.5 6.5A1,.5 7G1,.5 7.5D1,.5'
def bass(b, line, short=.9): s.play(1, b, {0: line}, BASS, 3, 0, 0, short)
def steps(b, n, last=None):
    # Two bars of it, high and low by turns
    for k in range(10):
        s.fm(1, b + k * 3 // 16, (k * 1.5) % 8, 1.4, p(n) + (0 if k % 2 else 12), BASS, 3)
    s.fm(1, b + 1, 7, .9, p(last) if last else p(n) + 12, BASS, 3)
def eighths(b, n):
    for k in range(31 if n != 'A1' else 31):
        low = p(n) + (12 if k < 4 and n != 'A1' else 0) - (0 if n != 'A1' or k < 4 else 0)
        s.fm(1, b + k // 16, (k % 16) / 2, .42, low, BASS, 3 if k % 4 == 0 else 6)
for b in (0, 1, 2, 3, 4, 5, 20, 21, 22, 23, 24, 25): bass(b, Q)
for b in (6, 26, 40): steps(b, 'C1', 'D2' if b != 40 else 'C2')
for b, n in ((8, 'E1'), (10, 'C1'), (12, 'E1'), (14, 'C1'), (16, 'A1'), (18, 'D1'), (28, 'E1'), (30, 'C1'), (32, 'E1'), (34, 'C1'), (36, 'A1'), (38, 'D1')): eighths(b, n)
def halves(b, n, end=None):
    # Here it stays low
    for k in range(5): s.fm(1, b + k * 3 // 8, (k * 3) % 8, 1.4, p(n), BASS, 3); s.fm(1, b + k * 3 // 8, (k * 3) % 8 + 1.5, .7, p(n) + 12, BASS, 8)
    for a, n in end or [(7, n)]: s.fm(1, b + 1, a, .9, p(n), BASS, 3)
halves(42, 'B1'); halves(44, 'Bb1', [(5.5, 'D2'), (7, 'F2')])
for b, n in ((46, 'A1'), (48, 'Ab1'), (50, 'G1'), (52, 'A1'), (54, 'D1')): steps(b, n)

# ----- The tune
T1 = {0: '1.5B3,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1 7.5D4,.5', 1: '0B4,1 1A4,.5 1.5B4,1 2.5D5,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5D4,1 7.5D4,1.5', 2: '1E4,6.5'}
T2 = {0: '1.5B3,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1 7.5A4,.5', 1: '0B4,1 1A4,.5 1.5B4,1 2.5D5,1 3.5G5,1 4.5F#5,1 5.5D5,1 6.5B4,1 7.5D5,1.5', 2: '1E5,6.5'}
T3 = {0: '1.5C4,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1.5', 1: '0C4,1 1E4,.5 1.5G4,1 2.5B4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5D4,1 7.5F#4,1.5', 2: '1D4,6.5'}
for start, echoes in ((A0, True), (A1, False)):
    for k, t in ((0, T1), (4, T2), (8, T3)):
        s.play(2, start + k, t, LEAD, 3, 0, 0, .97)
        if echoes or k == 0:
            # Like under water, everything comes back a little later
            s.play(5, start + k, {b: ' '.join('%g%s' % (float(re.match(r'[\d.]+', n).group()) + .75, n[re.match(r'[\d.]+', n).end():]) for n in l.split()) for b, l in t.items()}, KEYS, 15, 1, 0, .9)
# Somebody else joins in the second time
DUET = {0: '2G4,.5 2.5F#4,.5 3E4,.5 3.5F#4,1 4.5B3,.5 5D4,.5 5.5E4,.5 6F#4,.5 6.5A4,.5 7F#4,.5 7.5D4,.5', 1: '0E4,.5 .5F#4,.5 1G4,.5 1.5B4,.5 2A4,.5 2.5F#4,.5 3D4,.5 3.5E4,1 4.5D4,.5 5E4,.5 5.5G4,.5 6A4,.5 6.5G4,.5 7F#4,.5 7.5E4,.5',
        2: '0G4,.5 .5F#4,.5 1E4,.5 1.5B3,.5 2D4,.5 2.5E4,.5 3A4,.5 3.5G4,1 4.5B4,.5 5G4,.5 5.5E4,1 6.5B3,.5 7D4,.5 7.5E4,.5', 3: '0C4,.5 .5D4,.5 1E4,.5 1.5C4,.5 2G4,.5 2.5F#4,.5 3E4,.5 3.5D4,.5 4F#4,.5 4.5B3,.5 5D4,.5 5.5E4,.5 6F#4,.5 6.5A4,.5 7F#4,.5 7.5D4,.5',
        4: '1A3,1.5 2.5B3,1.5 4C4,1.5 5.5D4,1.5 7E4,1.5', 5: '.5G4,1.5 2B4,1.5 3.5A4,1.5 5F#4,1.5 6.5D4,1.5', 6: '0A3,1.5 1.5D4,1.5 3F#4,1.5 4.5D4,1.5 6F#4,1.5 7.5D4,1.5', 7: '1F#4,1.5 2.5D4,1.5 4F#4,1.5 5.5A4,1.5 7F#4,1'}
s.play(5, 32, DUET, KEYS, 8, 1)

# ----- Bells: four beats between them, always off the bar's own ones
B1 = '2D6,4 6B6,4|2A6,4 6G6,4|2F#6,4 6E6,4|2B5,4 6A6,4|2D6,4 6B6,4|2A6,4 6G6,4|2F#6,4 6E6,4|2B5,4 6A6,2'.split('|')
B2 = '2D6,4 6B6,4|2A6,4 6G6,4|2F#6,4 6E6,4|2D6,4 6A6,4|2D6,4 6A6,4|2G6,4 6F6,4|2E6,4 6D6,4|2C6,4 6G6,4|2C6,4 6Ab6,4|2G6,4 6F6,4|2Eb6,4 6D6,4|2C6,4 6Bb5,4|2A5,4 6A6,4|2G6,4 6A6,4|2F#6,4 6E6,4|2D6,4 6A6,2'.split('|')
def ring(ch, start, lines, vol, pan, late=0):
    for b, l in enumerate(lines):
        for a, n, d in notes(l): s.fm(ch, start + b, a + late, d * .95, n - 12, BELLS, vol, pan)
ring(2, 0, B1, 11, 0); ring(5, 0, B1, 22, 1, 1.5)
ring(5, B0, B1, 13, 1)
ring(2, C0, B2, 11, 0)

# The call in the middle
HOOK = {0: '0F#3,2 2G3,1 3B3,9', 1: '4F#3,2 6G3,1 7E3,13', 3: '4F#3,2 6G3,1 7D4,5', 4: '4F#3,2 6G3,1 7C4,5', 5: '4F#3,2 6G3,1 7B3,8', 6: '0F#3,2 2G3,1 3B3,9', 7: '4B2,2 6D3,1 7E3,1'}
s.play(2, B0, HOOK, ROUND, 7, 0, 12)

# ----- Chords, wide as the sea
INTRO = (('F#4', 'C5', 0, 0, 3), ('G4', 'D5', 0, 3, 1), ('E4', 'B4', 0, 4, 12), ('E4', 'A4', 2, 0, 16))
for b in (0, 4, 20, 24):
    for low, high, k, a, l in INTRO:
        s.fm(3, b + k, a, l * .97, p(low) + 12, PAD, 28, 1); s.fm(4, b + k, a, l * .97, p(high) + 12, PAD, 28, -1)
LONG = [(8, 'E4', 'B4', 'A4'), (10, 'E4', 'A4', 'G4'), (12, 'E4', 'B4', 'A4'), (14, 'E4', 'G4', 'B4'), (16, 'E4', 'G4', 'C5'), (18, 'F#4', 'A4', 'D5')]
LONG += [(b + 20, x, y, z) for b, x, y, z in LONG] + [(40, 'E4', 'G4', 'C5'), (42, 'D4', 'F#4', 'B4'), (44, 'D4', 'F4', 'Bb4'), (46, 'E4', 'G4', 'C5'), (48, 'Eb4', 'G4', 'C5'), (50, 'D4', 'F4', 'Bb4'), (52, 'E4', 'G4', 'C5'), (54, 'F#4', 'A4', 'D5')]
for b, x, y, z in LONG:
    s.fm(3, b, 0, 15.6, p(x) + 12, PAD, 23, 1); s.fm(4, b, 0, 15.6, p(y) + 12, PAD, 23, -1)

# ----- A pulse that fades, later the currents
for b, n in ((4, 'E3'), (6, 'C3'), (8, 'E3'), (10, 'C3'), (12, 'E3'), (14, 'C3'), (16, 'A2'), (18, 'D3'), (28, 'E3'), (30, 'C3'), (32, 'E3'), (34, 'C3'), (36, 'A2'), (38, 'D3')):
    for c in (b, b + 1):
        for k, a in enumerate((0, .5, 1.5, 2.5, 3.5, 4.5, 5.5)): s.psg(1, c, a, .4, p(n) + 12, 0, min(8 + k, 14)); s.psg(2, c, a + .25, .25, p(n) + 24, 0, min(11 + k, 15))
ARPS = [('E3', 'B3', 'B4', 'G4', 'E4')] * 2 + [('D3', 'A3', 'A4', 'F#4', 'D4')] * 2 + [('D3', 'A3', 'A4', 'F4', 'D4')] * 2 + [('C3', 'G3', 'G4', 'E4', 'C4')] * 2 + [('C3', 'G3', 'G4', 'Eb4', 'C4')] * 2 + [('Eb3', 'Bb3', 'Bb4', 'F4', 'D4')] * 2 + [('D3', 'A3', 'A4', 'E4', 'D4')] * 2 + [('D3', 'A3', 'A4', 'G4', 'D4'), ('D3', 'A3', 'A4', 'F#4', 'D4')]
for k, (r, f, o, t, u) in enumerate(ARPS):
    for j, n in enumerate((r, f, o, r, f, t, r, f, o, r, f, t, r, f, u, t)):
        # Round ones here, and the squares are only what comes back from far away
        s.fm(5, C0 + k, j / 2, .46, p(n) + 12, SOFT, 11 if j % 3 == 0 and j < 12 else 14, 1)
        s.psg(1, C0 + k, j / 2 + .75, .3, p(n) + 12, 0, 10); s.psg(2, C0 + k, j / 2 + 1.5, .3, p(n) + 12, 0, 12)

# ----- Drums: one hit that rolls away through the water at first, then the beat
def beat(b, line):
    for k, c in enumerate(line.replace(' ', '')):
        if c != '.': s.drum(b, k / 2, {'K': KICK, 'S': SNARE2, 's': SNARE, 'B': BOOM, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'C': CRASH}[c])
DEEP = ('S... K... .... ..K.', '.... .... ...1 .2.3')
HALF = ('K... ..K. S... .K..', 'K..K ..K. S... ..K.')
FULL = ('K... S.K. ..K. S...', 'K..K S... .K.. S..s')
WIDE = ('K... S.K. ..K. S..K', '..K. S... K..K S...')
for b in range(0, A0): beat(b, DEEP[b % 2] if b < 7 else 'K... 1.1. 2.2. 3.34')
for b in range(A0, B0): beat(b, HALF[b % 2] if b < 19 else 'K..K ..K. S.1. 2.3.')
for b in range(B0, A1): beat(b, DEEP[b % 2] if b < 27 else 'K... 1.1. 2.2. sSsS')
for b in range(A1, C0): beat(b, FULL[b % 2] if b not in (31, 39) else 'K..K S... .K.. S1.2' if b == 31 else 'K..K S.1. 1.2. 3.4S')
for b in range(C0, 56): beat(b, WIDE[b % 2] if b not in (47, 55) else '..K. S... K..K S.ss' if b == 47 else 'K..K S... 1.1. 2.34')
for b in (A0, A1, C0, 48): s.DAC = [d for d in s.DAC if d[0] != b * s.BAR]; s.drum(b, 0, CRASH)
HATS = ('o...xxxo.xo.xxxx', 'o.o.xxxo.xo.xxxx')
for b in range(56):
    for k, c in enumerate(HATS[b % 2]):
        if c != '.': s.psg(3, b, k / 2, .9 if c == 'o' else .4, p('B5'), 1 if c == 'o' else 2, 7 if c == 'o' else 8 - (k % 4 == 0))
s.finish(sys.argv[1])
