# "Deep Sea Zone, Act 2" from Sonic Robo Blast 2 (Sonic Team Junior; music by Arrow and Shane Strife, mixed by CobaltBW), arranged the way Sonic 3 would have played it. Wish by heccfluffin, for the Act Machine's acts
# that are partly under water. The tune, the call, the bass figure at the start and the chords that go down step by step are theirs. The fifth version, after celi's notes and heccfluffin's idea to learn from Hydrocity and
# Knuckles' Chaotix. What those do, and this one now as well:
#   - a slow beat that swings (Hydrocity 1: 103 beats per minute, each second sixteenth comes late)
#   - the bass plays a riff with holes in it, and the kick goes along
#   - the chords are part of the rhythm. They keep the same notes while the bass moves below them, that's what changes the color
#   - the tune has long notes and short ways between them, and its echo follows one sixteenth later
#   - somebody else only talks while the tune holds its breath
# intro (4), tune (8), tune with answers (8), call (8), descent (12), deep (4), tune and call together (12)
# Writes a file for the game's own sound driver: python3 deepsea.py deepsea.smps
import sys
from songkit import *
import songkit
s = Song(17.5, 56); s.BAR = 140
s.at = lambda a: a // 1 + (a % 1 * 4 / 3 if a % 1 <= .5 else 2 / 3 + (a % 1 - .5) * 2 / 3)		# The swing. All times are in eighths, and ".5" is the late sixteenth
BASS, LEAD, STAB, SECOND, BELLS = s.voice(SHARED, 0x15), s.voice(SHARED, 0x1c, True), s.voice(SHARED, 0x06), s.voice(SHARED, 0x21), s.voice(SHARED, 0x10)
songkit.UP.update({LEAD: -12})
SNARE2 = 0x93
A, B, C, D, E, F, END = 4, 12, 20, 28, 40, 44, 56

# ----- Bass: the figure from the start of their song, with air in it. Every chord has its own version
RIFF = {
    'Em': '0E2,1.3 1.5D2,.4 2E2,.9 3.5A2,.4 4G2,1.3 6.5B1,.4 7D2,.9', 'Em2': '0E2,1.3 1.5D2,.4 2E2,.9 3.5A2,.4 4G2,.9 5.5E2,.4 6D2,.4 6.5B1,1.3',
    'C': '0C2,1.3 1.5B1,.4 2C2,.9 3.5G2,.4 4E2,1.3 6.5G1,.4 7B1,.9', 'Am': '0A1,1.3 1.5G1,.4 2A1,.9 3.5E2,.4 4C2,1.3 6.5E2,.4 7A#1,.9', 'G': '0G1,1.3 1.5F#1,.4 2G1,.9 3.5D2,.4 4B1,1.3 6.5G1,.4 7B1,.9',
    'B': '0B1,1.3 1.5A1,.4 2B1,.9 3.5F#2,.4 4B1,1.3 5.5A1,.4 6B1,.4 6.5C#2,.4 7D#2,.9',
    'D': '0D2,1.3 1.5C2,.4 2D2,.9 3.5A2,.4 4F#2,1.3 6.5A1,.4 7D2,.9', 'F': '0F1,1.3 1.5E1,.4 2F1,.9 3.5C2,.4 4A1,1.3 6.5C2,.4 7A#1,.9'}
# And the long one, for the slow parts: down, a little step up to the octave, and a way to the next chord
def slow(b, root, way):
    r = p(root); s.fm(1, b, 0, 2.9, r, BASS, 4); s.fm(1, b, 3.5, .4, r + 12, BASS, 7); s.fm(1, b, 4, 1.8, r, BASS, 5)
    for a, n in zip((6.5, 7), way.split()): s.fm(1, b, a, .4 if a == 6.5 else .9, p(n), BASS, 6)
def riff(start, names):
    for k, n in enumerate(names.split()): s.play(1, start + k, {0: RIFF[n]}, BASS, 4, short=1)

# ----- Chords: two notes, short, always in the same place. The bass makes them change
HITS = (((1, .45), (2.5, .9), (4, 1.3), (7, .45)), ((1, .45), (2.5, .45), (3.5, .45), (4.5, 1.9)))
def chops(start, names, vol=10):
    for k, two in enumerate(names.split()):
        for half in two.split('|')[:1]:
            low, high = half.split('+')
            other = two.split('|')[1].split('+') if '|' in two else (low, high)
            for a, l in HITS[k % 2]:
                x, y = (low, high) if a < 4 else other
                s.fm(4, start + k, a, l, p(x), STAB, vol, 0); s.fm(5, start + k, a, l, p(y), STAB, vol, 0)
def pads(start, names, vol=15):
    for k, line in enumerate(names.split()):
        parts = line.split('|')
        for j, two in enumerate(parts):
            x, y = two.split('+'); l = 8 / len(parts)
            s.fm(4, start + k, j * l, l - .25, p(x), STAB, vol, 0); s.fm(5, start + k, j * l, l - .25, p(y), STAB, vol, 0)
# A muted little string, two strokes on each "and", as in Chaotix
def strokes(start, names, vol=11):
    for k, line in enumerate(names.split()):
        parts = line.split('|')
        for a in (1, 1.5, 3, 3.5, 5, 5.5, 7, 7.5): s.psg(2, start + k, a, .3, p(parts[int(a * len(parts) / 8)]), 0, vol + (a % 1 > 0))

def sing(ch, start, part, ins, vol, pan=0, up=0):
    for k, line in part.items():
        for a, n, l in notes(line): s.fm(ch, start + k, a, l * (.97 if l >= 1.5 else .9), n + up, ins, vol + (0 if l >= 1.5 else 1 if l >= 1 else 2), pan)
def square(start, part, vol=6, up=0):
    for k, line in part.items():
        for a, n, l in notes(line): s.psg(1, start + k, a, l * .9, n + up, 0, vol)

# ----- Intro: the riff alone, then the chords, then the call from far away
riff(0, 'Em Em2 Em Em2'); chops(1, 'G3+D4 G3+D4 G3+D4', 13); strokes(2, 'B4 B4', 12)
s.play(2, 0, {2: '0F#5,3 3G5,1 4E5,3.5'}, BELLS, 15); s.play(3, 0, {2: '0C6,3 3D6,1 4B5,3.5'}, BELLS, 17, 1)

# ----- The tune: a question (4 bars), and an answer that climbs higher (4 bars)
PICKUP = {-1: '6.5B4,.5 7E5,.5 7.5G5,.5'}
TUNE = {**PICKUP, 0: '0A5,1 1G5,.5 1.5F#5,.5 2G5,1.5 3.5D5,2.5 6.5D5,.5 7G5,.5 7.5A5,.5', 1: '0B5,1.5 1.5A5,.5 2B5,1.5 3.5D6,2 5.5A5,.5 6G5,1 7F#5,.5 7.5D5,.5', 2: '0E5,4', 3: '0C6,1.5 1.5B5,.5 2G5,1.5 3.5A5,2.5 6.5B4,.5 7E5,.5 7.5G5,.5',
    4: '0A5,1 1G5,.5 1.5F#5,.5 2G5,1.5 3.5B5,2.5 6.5A5,.5 7B5,.5 7.5D6,.5', 5: '0G6,2 2F#6,1 3D6,.5 3.5B5,2 5.5A5,.5 6B5,1 7D6,.5 7.5F#6,.5', 6: '0E6,4', 7: '0B5,1.5 1.5A5,.5 2F#5,1.5 3.5A5,2.5'}
sing(2, A, TUNE, LEAD, 11)
riff(A, 'Em Em2 C Am Em G C B'); chops(A, 'G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 A3+E4|A3+D#4'); strokes(A, 'B4 B4 B4 B4 B4 B4 B4 B4')

# ----- Once more, and now somebody answers whenever the tune stops to breathe. Its long notes learn to run
TUNE2 = {**TUNE, 2: '0E5,1.5 1.5G5,.5 2B5,.5 2.5D6,.5 3E6,.5 3.5D6,.5 4B5,.5 4.5G5,.5 5A5,1.5', 6: '0E6,1.5 1.5D6,.5 2B5,.5 2.5G5,.5 3A5,.5 3.5B5,.5 4D6,2', 7: '0C6,1.5 1.5B5,.5 2A5,1.5 3.5F#5,1 4.5D#5,1.5'}
sing(2, B, TUNE2, LEAD, 11)
ANSWERS = {0: '4E5,.5 4.5G5,.5 5B5,.5 5.5D6,1', 1: '4.5D6,.5 5B5,.5 5.5G5,.5', 3: '4.5G5,.5 5C6,.5 5.5E6,1', 4: '4.5E6,.5 5D6,.5 5.5B5,1', 5: '4D6,.5 4.5B5,.5 5G5,1', 6: '4.5G6,.5 5E6,.5 5.5D6,.5 6B5,.5 6.5G5,1', 7: '5.5F#6,.5 6D#6,.5 6.5A5,1'}
square(B, ANSWERS)
riff(B, 'Em Em2 C Am Em G C B'); chops(B, 'G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 A3+E4|A3+D#4'); strokes(B, 'B4 B4 B4 B4 B4 B4 B4 B4')

# ----- The call: three notes for two voices, as in their song, over four different chords. Half the drums, lots of water
CALL, HIGH = {0: '0F#5,3 3G5,1 4E5,4', 1: '0E5,5.5', 2: '0F#5,3 3G5,1 4E5,4', 3: '0D5,5.5'}, {0: '0C6,3 3D6,1 4B5,4', 1: '0A5,5.5', 2: '0C6,3 3D6,1 4B5,4', 3: '0A5,5.5'}
for k, v in ((0, 0), (4, 0)): s.play(2, C + k, CALL, SECOND, 9, short=.97); s.play(3, C + k, HIGH, SECOND, 11, 1, short=.97)
s.FM[2] = [e for e in s.FM[2] if e[0] < (C + 6) * s.BAR]; s.FM[3] = [e for e in s.FM[3] if e[0] < (C + 6) * s.BAR]
# The second time it ends somewhere it has never been, and then it finds the way home
s.play(2, C, {6: '0G5,3 3A5,1 4E5,4', 7: '0E5,3.5 4D#5,2.9'}, SECOND, 9, short=.97); s.play(3, C, {6: '0B5,3 3C6,1 4A5,4', 7: '0B5,3.5 4A5,2.9'}, SECOND, 11, 1, short=.97)
for k, (root, way) in enumerate((('C2', 'B1 A#1'), ('A1', 'C2 C#2'), ('D2', 'C2 B1'), ('G1', 'B1 C2'), ('C2', 'B1 A#1'), ('A1', 'G1 F#1'), ('F1', 'G1 A1'), ('B1', 'A1 B1'))): slow(C + k, root, way)
pads(C, 'G3+E4 G3+C4 F#3+C4 G3+B3 G3+E4 G3+C4 A3+E4 A3+E4|A3+D#4', 13)
square(C, {1: '5.5E5,.5 6G5,.5 6.5A5,.5 7C6,.5 7.5E6,.5', 3: '5.5D5,.5 6G5,.5 6.5A5,.5 7B5,.5 7.5D6,.5', 5: '5.5E6,.5 6C6,.5 6.5A5,.5 7G5,.5 7.5E5,.5'}, 7)
for k, line in enumerate(('E5 G5 B5 G5', 'E5 G5 C6 G5', 'F#5 A5 C6 A5', 'D5 G5 B5 G5', 'E5 G5 B5 G5', 'E5 G5 C6 G5', 'E5 A5 C6 A5', 'E5 A5 B5 A5')):
    c = line.split()
    for j in range(16): s.psg(2, C + k, j / 2, .4, p(c[(j * 3) % 4]), 0, 12 if j % 3 == 0 else 14)

# ----- The descent: one short thought, and each chord takes it a step further down. Then it starts higher, and lands softer
DOWN = {-1: '7B5,.5 7.5D6,.5', 0: '0E6,1.5 1.5D6,.5 2E6,1 3G6,2.5 6F#6,.5 6.5E6,.5 7D6,.5 7.5B5,.5', 1: '0D6,1.5 1.5B5,.5 2D6,1 3F#6,2.5 6E6,.5 6.5D6,.5 7C6,.5 7.5A5,.5', 2: '0C6,1.5 1.5A5,.5 2C6,1 3F6,2.5 6D6,.5 6.5C6,.5 7A5,.5 7.5G5,.5', 3: '0A5,1.5 1.5G5,.5 2A5,1 3C6,1 4E6,2.5 7B5,.5 7.5D6,.5',
    4: '0G6,3 3E6,.5 3.5D6,.5 4E6,2.5 7D6,.5 7.5E6,.5', 5: '0F#6,3 3D6,.5 3.5B5,.5 4D6,2.5 7C6,.5 7.5D6,.5', 6: '0F6,3 3D6,.5 3.5C6,.5 4A5,2.5 7A5,.5 7.5C6,.5', 7: '0E6,2 2D6,.5 2.5C6,.5 3A5,.5 3.5G5,1.5 5A5,.5 5.5C6,.5 6D6,1 7E6,.5 7.5D6,.5',
    8: '0Eb6,3 3C6,.5 3.5Ab5,.5 4C6,2.5 7C6,.5 7.5Eb6,.5', 9: '0D6,3 3Bb5,.5 3.5G5,.5 4Bb5,2.5 7A5,.5 7.5B5,.5', 10: '0C6,1.5 1.5A5,.5 2C6,1 3E6,1.5 4.5F6,.5 5E6,1 6D6,1 7C6,1', 11: '0B5,3.5 3.5A5,.5 4F#5,3'}
sing(2, D, DOWN, LEAD, 11)
for k, (root, way) in enumerate((('C2', 'D2 C2'), ('B1', 'D2 B1'), ('A#1', 'D2 A#1'), ('A1', 'E2 B1'), ('C2', 'D2 C2'), ('B1', 'D2 B1'), ('A#1', 'D2 A#1'), ('A1', 'E2 A1'), ('G#1', 'C2 G#1'), ('G1', 'A#1 G1'), ('F1', 'A1 A#1'), ('B1', 'F#1 D#2'))): slow(D + k, root, way)
chops(D, 'B3+E4 A3+D4 A3+D4 G3+C4 B3+E4 A3+D4 A3+D4 G3+C4 G3+C4 F3+Bb3 A3+E4 A3+E4|A3+D#4', 10)
strokes(D, 'G4 F#4 F4 E4 G5 F#5 F5 E5 Eb5 D5 C5 F#4', 11)
square(D, {3: '5G5,.5 5.5E5,.5 6C5,1', 7: '5E5,.5 5.5A5,.5 6B5,1', 11: '4.5D#5,.5 5F#5,.5 5.5A5,.5 6B5,.5 6.5D#6,1'}, 6)

# ----- The deep: everybody leaves but the riff. The call, and its own echo
riff(E, 'Em Em2 Em'); s.play(1, E + 3, {0: '0C2,2.9 3.5G1,.4 4B1,2 6B1,.4 6.5C#2,.4 7D#2,.9'}, BASS, 4)
s.play(2, E, {0: '0F#5,3 3G5,1 4E5,4', 2: '0B5,3 3A5,1 4G5,4'}, BELLS, 11); s.play(3, E, {0: '1.5C6,3 4.5D6,1 5.5B5,2.5', 2: '1.5F#5,3 4.5E5,1 5.5D5,2.5'}, BELLS, 15, 1)
s.play(4, E, {1: '0G3,7.5', 3: '0G3,3.8 4A3,3.5'}, STAB, 16); s.play(5, E, {1: '0D4,7.5', 3: '0E4,3.8 4D#4,3.5'}, STAB, 16)
square(E, {1: '4B4,.5 4.5D5,.5 5E5,.5 5.5G5,.5 6A5,.5 6.5B5,1', 3: '2B5,.5 2.5A5,.5 3G5,.5 3.5E5,.5 4F#5,.5 4.5A5,.5 5B5,.5 5.5D#6,1'}, 7)

# ----- The tune again, and the call belongs to it: both at once. Then the end, which goes up instead of home
TUNE3 = {**TUNE2, **{8 + k: v for k, v in TUNE.items() if k in (0, 1)}, -1: PICKUP[-1], 7: '0B5,1.5 1.5A5,.5 2F#5,1.5 3.5A5,2.5 6.5B4,.5 7E5,.5 7.5G5,.5', 10: '0E6,1.5 1.5D6,.5 2B5,.5 2.5A5,.5 3G5,1 4A5,1.5 5.5B5,.5 6D6,1 7E6,1', 11: '0F#6,3 3E6,.5 3.5D#6,.5 4B5,3.5'}
sing(2, F, TUNE3, LEAD, 11)
riff(F, 'Em Em2 C Am Em G C B Em G C B'); chops(F, 'G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 G3+D4 A3+E4|A3+D#4 G3+D4 G3+D4 G3+E4 A3+E4|A3+D#4'); strokes(F, 'B4 B4 B4 B4 B4 B4 B4 B4 B4 B4 B4 B4')
square(F, {0: '0F#6,3 3G6,1 4E6,4', 1: '0B5,3 3A5,1 4G5,3', 2: '5.5D6,.5 6B5,.5 6.5G5,1', 3: '4.5G5,.5 5C6,.5 5.5E6,1', 4: '0F#6,3 3G6,1 4E6,4', 5: '0D6,3 3B5,1 4G5,3', 6: '6E6,.5 6.5D6,.5 7B5,1', 7: '4D#6,.5 4.5F#6,.5 5A6,1', 8: '0F#6,3 3G6,1 4E6,4', 9: '0D6,3 3B5,1 4G5,3', 11: '4F#6,.5 4.5D#6,.5 5B5,.5 5.5A5,.5 6F#5,.5 6.5D#5,1'}, 7, -12)

# ----- The tune's echo, one sixteenth behind, from the other side
late = [(round(e[0] + s.E8 * .67), e[1], e[2], e[3], e[4] + 7, 1 if int(e[0] / s.BAR) % 2 else -1, 0) for e in s.FM[2] if e[3] == LEAD]
s.FM[3] += late

# ----- Drums
def beat(b, line):
    for k, c in enumerate(line.replace(' ', '')):
        if c != '.': s.drum(b, k / 2, {'K': KICK, 'S': SNARE2, 's': SNARE, 'B': BOOM, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'C': CRASH}[c])
TIGHT = ('K... S..K K... S..s', 'K..K S... K..K S.s.')
HALF = ('K... .... S... ..K.', 'K..K .... S... ....')
WIDE = ('K... S..K K... S...', 'K... S..K KK.. S..s')
LINES = {0: 'K... .... K... ....', 1: 'K... S... K... S...', 3: 'K..K S... K.ss 1234', 11: 'K..K S... K.11 2.34', 15: 'K..K S... K.ss S.s.', 19: 'K..K S... 1.1. 2.34', 23: 'K..K .... S... .ss.', 27: 'K... .... S.11 2234', 31: 'K... S..K K.ss S...', 35: 'K... S..K K.11 2.4.', 39: 'K... S... K.ss SS34',
    40: 'K... .... .... ....', 41: 'K... .... .... ..K.', 42: 'K... .... S... ....', 43: 'K... S... K.ss SsSS', 47: 'K..K S... K.ss S.s.', 51: 'K..K S... K.11 2.34', 55: 'K... S... K.ss 1.34'}
for b in range(END):
    kind = HALF if C <= b < D else WIDE if D <= b < E else TIGHT
    beat(b, LINES.get(b, kind[b % 2]))
for b in (A, C, D, 32, F, 52): s.DAC = [d for d in s.DAC if d[0] != b * s.BAR]; s.drum(b, 0, CRASH)
HATS = {TIGHT: ('x.xxo.x.x.xxo.xx', 'x.xxo.xxx.x.o.x.'), HALF: ('x...x..xx...x.x.', 'x...x...x..xx...'), WIDE: ('x.xxx.xxx.xxo.x.', 'x.xxx.x.x.xxo.xx')}
for b in range(1, END):
    kind = HALF if C <= b < D or E <= b < F else WIDE if D <= b < E else TIGHT
    for k, c in enumerate(HATS[kind][b % 2]):
        if c != '.': s.psg(3, b, k / 2, .8 if c == 'o' else .35, p('B5'), 1 if c == 'o' else 2, 8 if c == 'o' else 11 - 2 * (k % 4 == 0))
s.finish(sys.argv[1])
