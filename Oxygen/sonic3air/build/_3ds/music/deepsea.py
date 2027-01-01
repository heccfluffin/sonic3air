# "Deep Sea Zone, Act 2" from Sonic Robo Blast 2 (Sonic Team Junior; music by Arrow and Shane Strife, mixed by CobaltBW), arranged the way Sonic 3 would have played it. Wish by heccfluffin, for the Act Machine's acts
# that are partly under water. The tune, its chords and the call in the middle are theirs. The third version, after celi's notes: there's always a melody, the bass has a groove with room to breathe that the kick goes along with,
# and where the original only has chords at the end, its tune's own figure climbs over them.
# Writes a file for the game's own sound driver: python3 deepsea.py deepsea.smps
import sys
from songkit import *
import songkit
s = Song(15.625, 52); s.BAR = 125		# 115 beats per minute
BASS, BELLS = s.voice(SHARED, 0x15), s.voice(SHARED, 0x10)
LEAD, KEYS, SOFT = s.voice(0xe90a2, 2, True), s.voice(0xee1bf, 1), s.voice(0x2de0c7, 3)
SNARE2 = 0x93
A0, B0, A1, C0, END = 4, 16, 24, 36, 52

# ----- What's played where: two bars each, with the root of the bass, its seventh, and two notes for the keys
EM, C7, AM, D7 = ('E1', 10, 'E4', 'B4'), ('C1', 11, 'E4', 'B4'), ('A1', 10, 'G4', 'C5'), ('D1', 10, 'F#4', 'C5')
PLAN = {4: EM, 6: C7, 8: EM, 10: C7, 12: AM, 14: D7}
PLAN.update({b + 20: c for b, c in list(PLAN.items())})
PLAN.update({36: ('C2', 11, 'E4', 'B4'), 38: ('B1', 10, 'F#4', 'A4'), 40: ('Bb1', 11, 'F4', 'A4'), 42: ('A1', 10, 'E4', 'G4'), 44: ('Ab1', 11, 'Eb4', 'G4'), 46: ('G1', 10, 'F4', 'Bb4'), 48: ('A1', 10, 'G4', 'D5'), 50: ('D2', 10, 'G4', 'C5')})

# ----- Bass: the original's own figure under the call, and for the tune a groove made of it
RIFF = '0E2,.9 1D2,.5 1.5E2,.5 2A2,.5 2.5G2,.9 3.5E2,1.2 5D2,.5 5.5E2,.5 6B1,.9 7G1,.5 7.5D2,.5'
TAIL = '0E2,.9 1D2,.5 1.5E2,.5 2A2,.5 2.5G2,.9 3.5E2,1.2 5B1,.5 5.5D2,.5 6E2,1.4'
def groove(b, root, seventh, then, wide):
    low = p(root)
    one = [(0, 0, 1.3), (1.5, 0, .45), (2.5, 12, .45), (3.5, 0, .9), (4.5, 7, .45), (5, seventh, .45), (5.5, 12, .9), (7, 7, .45), (7.5, seventh, .45)]
    two = [(0, 0, 1.3), (1.5, 0, .45), (2.5, 12, .9), (3.5, 7, .9), (5, 0, .9)]
    if wide:
        one = [(0, 0, 1.4), (1.5, 7, .9), (2.5, 12, 1.4), (4, 0, 1.4), (5.5, 7, .9), (6.5, 12, 1.4)]
        two = [(0, 0, 1.4), (1.5, 7, .9), (2.5, 12, 1.4), (4, 0, 1.4), (5.5, 7, .45)]
    for bar, part in ((b, one), (b + 1, two)):
        for a, n, l in part: s.fm(1, bar, a, l, low + n, BASS, 3 if n == 0 else 6)
    # And it walks over to the next one
    goal = p(then)
    way = [goal + (3 if goal < low else -5), goal + (2 if goal < low else -3), goal + (1 if goal < low else -2)]
    for a, n in zip((6, 6.5, 7), way): s.fm(1, b + 1, a, .9 if a == 7 else .45, n, BASS, 5)
for b in (0, 2, 16, 18, 20, 22): s.play(1, b, {0: RIFF, 1: TAIL if b != 2 else RIFF}, BASS, 3, 0, 0, .9)
for b, (root, seventh, _, _) in PLAN.items(): groove(b, root, seventh, PLAN[b + 2][0] if b + 2 in PLAN else 'E2', b >= C0)

# ----- The tune. Long notes sing, short ones only lead there
def sing(ch, start, part, ins, vol, pan=0, up=0):
    for k, line in part.items():
        for a, n, l in notes(line): s.fm(ch, start + k, a, l * (.98 if l >= 1.5 else .86 if l >= 1 else .8), n + up, ins, vol + (0 if l >= 1.5 else 2 if l >= 1 else 4), pan)
TUNE = {
    0: '1.5B3,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1 7.5D4,.5', 1: '0B4,1 1A4,.5 1.5B4,1 2.5D5,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5D4,1 7.5D4,.5', 2: '0E4,5.5 6D4,.5 6.5E4,.5 7G4,1', 3: '0A4,1.5 1.5G4,.5 2E4,4',
    4: '1.5B3,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1 7.5A4,.5', 5: '0B4,1 1A4,.5 1.5B4,1 2.5D5,1 3.5G5,1 4.5F#5,1 5.5D5,1 6.5B4,1 7.5D5,.5', 6: '0E5,5.5 6D5,.5 6.5E5,.5 7G5,1', 7: '0F#5,1.5 1.5D5,.5 2B4,4',
    8: '1.5C4,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1.5', 9: '0C5,1 1B4,.5 1.5G4,1 2.5B4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5D4,1 7.5F#4,.5', 10: '0D4,2.5 2.5F#4,.5 3A4,1 4C5,2 6B4,.5 6.5A4,.5 7F#4,1'}
LAST = {0: {11: '0A4,4 5B4,.5 5.5C5,.5 6D5,1.8'}, 1: {11: '0D5,2.5 2.5C5,.5 3A4,1 4F#4,1 5A4,1 6B4,1 7D5,1'}}
# What answers it, where it holds a note
ANSWER = {2: '2.5B4,.5 3D5,.5 3.5E5,1.5 5D5,.9', 3: '3D5,.5 3.5B4,.5 4A4,.5 4.5B4,1 5.5G4,1 6.5B4,1', 6: '2.5G4,.5 3B4,.5 3.5D5,1.5 5B4,.9', 7: '3G4,.5 3.5A4,.5 4B4,.5 4.5D5,1 5.5E5,1 6.5B4,1'}
SCALE = [n for n in range(36, 96) if n % 12 in (4, 6, 7, 9, 11, 0, 2)]
def below(n, steps=2): return SCALE[SCALE.index(n) - steps]
for k, start in enumerate((A0, A1)):
    sing(2, start, TUNE, LEAD, 1); sing(2, start, LAST[k], LEAD, 1)
    sing(5, start, ANSWER, KEYS, 7, 1)
    if k == 1:
        # Two of them the second time
        for b in (0, 1, 4, 5, 8, 9, 10, 11):
            for a, n, l in notes((TUNE.get(b) or LAST[1][b])): s.fm(5, start + b, a, l * .86, below(n), SOFT, 9, -1)
    else:
        for b, line in ((8, '0C6,2 4G5,2'), (10, '0A5,2 4F#5,2')): s.play(5, start + b, {0: line}, BELLS, 15, -1)

# ----- The call in the middle, three notes that always end up somewhere else. And what's said in between
CALL = {0: '0F#4,2 2G4,1 3B4,2.5 5.5A4,.5 6G4,1 7A4,1', 1: '0B4,1.5 1.5G4,.5 2E4,1.8 4F#4,2 6G4,1 7E4,3.8', 2: '3D4,.5 3.5E4,.5 4G4,1 5A4,.5 5.5B4,1.5 7D5,1', 3: '0B4,2 2A4,1 3G4,.8 4F#4,2 6G4,1 7D5,3.8',
    4: '3C5,.5 3.5B4,.5 4F#4,2 6G4,1 7C5,3.8', 5: '3B4,.5 3.5A4,.5 4F#4,2 6G4,1 7B4,3.8', 6: '3D5,.5 3.5E5,.5 4G5,1.5 5.5F#5,.5 6D5,1 7E5,1', 7: '0B4,1.5 1.5A4,.5 2G4,1.8 4B4,2 6D5,1 7E5,1'}
sing(2, B0, CALL, LEAD, 1)
s.play(5, B0, {0: '3.5D5,.5 4E5,.5 4.5B4,.5', 2: '0B5,.5 .5G5,.5 1E5,1.5', 4: '0G5,.5 .5E5,.5 1B4,1.5', 5: '0G5,.5 .5E5,.5 1A4,1.5', 6: '0F#5,.5 .5D5,.5 1B4,1.5'}, KEYS, 8, 1)
# It's also how everything begins
sing(2, 0, {1: '4F#4,2 6G4,1 7B4,3.8', 3: '4F#4,2 6G4,1 7D5,.9'}, LEAD, 3)
s.play(5, 0, {0: '0B5,2 3D6,2 6A5,2', 1: '0G5,3', 2: '4B5,1 5D6,1 6E6,2'}, BELLS, 13, 1)

# ----- The chords go down step by step, and the figure climbs up against them
CLIMB = {0: '0G4,1.5 1.5E4,.5 2G4,1 3B4,2 5A4,.5 5.5G4,.5 6A4,1 7B4,1', 1: '0G4,3 3.5E4,.5 4G4,1 5A4,1 6B4,1 7D5,1', 2: '0D5,1.5 1.5B4,.5 2D5,1 3F#5,2 5E5,.5 5.5D5,.5 6E5,1 7F#5,1', 3: '0D5,3 3.5B4,.5 4A4,1 5B4,1 6D5,1 7E5,1',
    4: '0F5,1.5 1.5D5,.5 2F5,1 3A5,2 5G5,.5 5.5F5,.5 6G5,1 7F5,1', 5: '0D5,3 3.5C5,.5 4D5,1 5F5,1 6E5,1 7D5,1', 6: '0E5,1.5 1.5C5,.5 2E5,1 3G5,2 5E5,.5 5.5D5,.5 6E5,1 7G5,1', 7: '0E5,4.5 5.5D5,.5 6C5,1 7D5,1',
    8: '0Eb5,1.5 1.5C5,.5 2Eb5,1 3G5,2 5F5,.5 5.5Eb5,.5 6F5,1 7G5,1', 9: '0C5,3 3.5Bb4,.5 4C5,1 5Eb5,1 6D5,1 7C5,1', 10: '0D5,1.5 1.5Bb4,.5 2D5,1 3F5,2 5Eb5,.5 5.5D5,.5 6Eb5,1 7F5,1', 11: '0D5,3.5 4D5,1 5E5,1 6F5,1 7G5,1',
    12: '0A5,3 3G5,1.5 4.5E5,1.5 6G5,2', 13: '0E5,2.5 2.5D5,.5 3E5,1 4G5,1.5 5.5A5,2.4', 14: '0A5,1.5 1.5G5,.5 2A5,1 3C6,2 5A5,1 6G5,2', 15: '0F#5,4 5D5,1 6E5,1 7F#5,1'}
sing(2, C0, CLIMB, LEAD, 1)
# The original's own broken chords below it
ARPS = ('C3 G3 G4 E4', 'B2 A3 A4 F#4', 'D3 A3 A4 F4', 'C3 G3 G4 E4', 'C3 G3 G4 Eb4', 'D3 Bb3 Bb4 F4', 'D3 A3 A4 E4', 'D3 A3 A4 G4')
for k, line in enumerate(ARPS):
    r, f, o, t = line.split()
    for c in (0, 1):
        if k == 7 and c == 1: t = 'F#4'
        for j, n in enumerate((r, f, o, r, f, t, r, f, o, r, f, t, r, f, o, t)):
            if j % 3 == 2 or j > 12 or j % 6 == 0: s.fm(5, C0 + 2 * k + c, j / 2, .46, p(n) + 12, SOFT, 11 if j % 3 == 2 else 14, 1)

# ----- The keys push: on the first beat, and then always a little early
for b, (_, _, low, high) in PLAN.items():
    for c in (b, b + 1):
        hits = ((0, 1.2), (3.5, .8), (5.5, 1.6)) if b < C0 else ((0, 2.6), (3.5, 1.6), (5.5, 2.2))
        for a, l in hits:
            lo, hi = (('F#4', 'A4') if b == 50 and c == 51 else (low, high))
            s.fm(3, c, a, l, p(lo), KEYS, 14 if a else 11, 1); s.fm(4, c, a, l, p(hi), KEYS, 14 if a else 11, -1)
CHORDS = (('F#4', 'C5', 0, 0, 2.9), ('G4', 'D5', 0, 3, 1), ('E4', 'B4', 0, 4, 11.5), ('E4', 'A4', 2, 0, 3.4), ('E4', 'A4', 2, 3.5, 2), ('G4', 'B4', 2, 5.5, 4), ('G4', 'D5', 3, 3.5, 4))
for b in (0, 16, 20):
    for low, high, k, a, l in CHORDS: s.fm(3, b + k, a, l, p(low), KEYS, 13, 1); s.fm(4, b + k, a, l, p(high), KEYS, 13, -1)

# ----- As in Sonic 3, a quiet square repeats the tune a moment later
for start, l, n, ins, vol, pan, x in sorted(s.FM[2]):
    late = start + round(1.5 * s.E8)
    if late + l < END * s.BAR: s.PSG[1].append((late, l, n, 0, 8 + (vol > 7), 0, 0))
# And another one fills the gaps with sixteenths, never on the beat
for b, (_, _, low, high) in PLAN.items():
    for c in (b, b + 1):
        for a, n in ((1, high), (2.5, low), (3, high), (4.5, high), (5, low), (7, high)): s.psg(2, c, a, .4, p(n) + 12, 0, 11)

# ----- Drums: the kick and the bass belong together
def beat(b, line):
    for k, c in enumerate(line.replace(' ', '')):
        if c != '.': s.drum(b, k / 2, {'K': KICK, 'S': SNARE2, 's': SNARE, 'B': BOOM, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'C': CRASH}[c])
MAIN = ('K..K S..K .K.K S...', 'K..K S..K ..K. S..s')
CALLS = ('K... S..K ..K. S...', 'K... S..K ..K. S.K.')
OPEN = ('K..K .K.. K..K .K..', 'K..K .K.. K..K S...')
FILLS = {1: 'K... S... K..K S.ss', 3: 'K.ss S... 1.12 2.34', 7: 'K..K S... K.ss S...', 11: 'K..K S..K ..K. S.ss', 15: 'K..K S... 1.12 2.34', 19: 'K... S..K ..ss S...', 23: 'K... S.ss 1.12 2.34', 31: 'K..K S..K ..ss S.1.', 35: 'K..K S.ss 1.12 2.34',
    39: 'K..K S... K.ss S...', 43: 'K..K S..K ..K. S.ss', 47: 'K..K S.ss 1.12 2.34', 51: 'K... S.ss S.12 3344'}
for b in range(END):
    part = CALLS if b < A0 or B0 <= b < A1 else MAIN
    if b < 1: line = 'K... .... .... ..K.'
    else: line = FILLS.get(b, part[b % 2])
    beat(b, line)
for b in (0, A0, B0, A1, C0, 44, 48): s.DAC = [d for d in s.DAC if d[0] != b * s.BAR]; s.drum(b, 0, CRASH)
HATS = ('x.x.o.x.x.x.o.xx', 'x.x.o.x.x.xxo.x.')
for b in range(1, END):
    for k, c in enumerate(HATS[b % 2]):
        if c != '.': s.psg(3, b, k / 2, .9 if c == 'o' else .4, p('B5'), 1 if c == 'o' else 2, 7 if c == 'o' else 9 - 2 * (k % 4 == 0))
s.finish(sys.argv[1])
