# "Deep Sea Zone, Act 2" from Sonic Robo Blast 2 (Sonic Team Junior; music by Arrow and Shane Strife, mixed by CobaltBW), arranged the way Sonic 3 would have played it. Wish by heccfluffin, for the Act Machine's acts
# that are partly under water. The tune, the three notes of the call, the bass figure at the start and the chords that go down step by step are theirs. The fourth version, after celi's notes. What's new is what happens to them:
#   intro (4)   the bass figure, and the call from far away
#   tune (12)   theirs, over chords that move with every bar, and a second voice that answers
#   call (8)    at half speed: three notes, and each time another chord below the last one
#   descent (16) their chords, one long melody over them. It gets faster, misses its goal on purpose and climbs out again: E flat, F, G
#   deep (8)    nearly nothing left: the call twice as slow. Then the tune's first notes chase each other, closer and closer, over one held note
#   tune (12)   and the call goes along with it, both at the same time. The end goes somewhere else
#   coda (2)
# Writes a file for the game's own sound driver: python3 deepsea.py deepsea.smps
import sys
from songkit import *
import songkit
s = Song(15.625, 62); s.BAR = 125		# 115 beats per minute
BASS, BELLS = s.voice(SHARED, 0x15), s.voice(SHARED, 0x10)
LEAD, KEYS, SOFT = s.voice(0xe90a2, 2, True), s.voice(0xee1bf, 1), s.voice(0x2de0c7, 3)
SNARE2 = 0x93
A0, B0, C0, D0, A1, CODA, END = 4, 16, 24, 40, 48, 60, 62

# ----- The chords: bar, and eighth in it | the bass, and its fifth and seventh (or what's there instead) | two notes for the keys, one for the square
TABLE = '''
4 0 E1 7 10 G4 D5 F#5/5 0 D2 -3 5 G4 B4 E5/6 0 C2 7 11 E4 B4 D5/7 0 A1 7 10 G4 C5 E5/7 4 B1 7 10 A4 E5 F#5/8 0 E1 7 10 G4 D5 F#5/9 0 B1 3 8 G4 D5 G5/10 0 C2 7 11 G4 B4 D5/11 0 F#1 3 8 F#4 D5 A5/11 4 G#1 3 8 G#4 D5 E5
12 0 A1 7 10 G4 C5 E5/13 0 G1 5 9 G4 E5 C5/13 4 F#1 6 8 F#4 C5 D5/14 0 D2 7 10 F#4 C5 E5/15 0 B1 7 10 E4 A4 F#5/15 4 B1 7 10 D#4 A4 F#5
16 0 E1 7 10 E4 B4 D5/17 0 C2 7 11 E4 B4 G5/18 0 A1 7 10 G4 C5 E5/18 4 D2 7 10 F#4 A4 E5/19 0 B1 3 8 D4 B4 G5/20 0 C2 7 11 E4 B4 G5/20 4 C2 7 9 E4 A4 F#5/21 0 B1 5 10 E4 A4 E5/22 0 A1 7 10 E4 G4 C5/22 4 D2 7 10 G4 C5 E5/23 0 D2 5 10 G4 C5 E5/23 4 B1 3 8 G4 D5 G5
24 0 C2 7 11 G4 B4 E5/25 0 C2 7 9 G4 B4 E5/26 0 B1 7 10 F#4 D5 A5/27 0 B1 7 10 F#4 A4 D5/28 0 Bb1 7 11 F4 D5 A5/29 0 Bb1 7 11 F4 A4 D5/30 0 A1 7 10 G4 C5 E5/31 0 A1 7 10 E4 G4 C5
32 0 Ab1 7 11 G4 C5 Eb5/33 0 G1 7 10 F4 Bb4 D5/34 0 A1 7 10 G4 D5 E5/34 3 A1 7 10 G4 C#5 E5/35 0 D2 7 10 G4 C5 A5/35 4 D2 7 10 F#4 C5 A5/36 0 Eb2 7 11 G4 D5 Bb5/37 0 F1 7 9 F4 C5 A5/38 0 G1 7 11 G4 D5 B5/39 0 F#1 6 10 A4 C5 E5/39 4 B1 7 10 A4 D#5 F#5
40 0 E1 7 10 G4 D5 B5/41 0 C2 7 11 E4 B4 G5/42 0 A1 7 10 G4 C5 E5/43 0 B1 7 10 F#4 A4 D5/44 0 B1 5 8 G4 B4 E5/44 4 B1 10 13 A4 C5 E5/45 0 B1 3 8 G4 D5 G5/45 4 B1 1 5 G4 C5 E5/46 0 B1 7 10 F#4 B4 D5/46 4 B1 3 7 A4 D5 F#5
48 0 E1 7 10 G4 D5 F#5/49 0 D2 -3 5 G4 B4 E5/50 0 C2 7 11 E4 B4 D5/51 0 A1 7 10 G4 C5 E5/51 4 B1 7 10 A4 E5 F#5/52 0 E1 7 10 G4 D5 F#5/53 0 B1 3 8 G4 D5 G5/54 0 C2 7 11 G4 B4 D5/55 0 F#1 3 8 F#4 D5 A5/55 4 G#1 3 8 G#4 D5 E5
56 0 A1 7 10 G4 C5 E5/57 0 G1 5 9 G4 E5 C5/57 4 F#1 6 8 F#4 C5 D5/58 0 F1 7 11 A4 C5 E5/59 0 F#1 6 10 A4 C5 E5/59 4 B1 7 10 A4 D#5 F#5'''
HARMONY = []
for entry in TABLE.replace('\n', '/').split('/'):
    if entry: b, a, root, x, y, low, high, top = entry.split(); HARMONY.append([int(b), int(a), 0, p(root), int(x), int(y), p(low), p(high), p(top)])
for k, h in enumerate(HARMONY):
    after = HARMONY[k + 1] if k + 1 < len(HARMONY) else [CODA, 0]
    h[2] = 8 - h[1] if after[0] != h[0] else after[1] - h[1]

# ----- Bass
RIFF = '0E2,.9 1D2,.5 1.5E2,.5 2A2,.5 2.5G2,.9 3.5E2,1.2 5D2,.5 5.5E2,.5 6B1,.9 7G1,.5 7.5D2,.5'
TAIL = '0E2,.9 1D2,.5 1.5E2,.5 2A2,.5 2.5G2,.9 3.5E2,1.2 5G1,.5 5.5A1,.5 6B1,.9 7D2,.9'
s.play(1, 0, {0: RIFF, 1: TAIL, 2: RIFF, 3: '0E2,.9 1D2,.5 1.5E2,.5 2A2,.5 2.5G2,.9 3.5E2,.5 4F#2,.9 5B1,.5 5.5C#2,.5 6D#2,.9 7B1,.9'}, BASS, 3, 0, 0, .9)
# "r" is the root, "o" the octave, "x" and "y" the other two; "n" leads to whatever comes next, by half a step
FULL = {'tune': ('0r1.3 1.5r.45 2.5o.45 3.5x.9 4.5y.45 5o.9 6.5x.45 7.5n.45', '0r1.3 1.5r.45 2.5y.45 3o.9 4.5r.9 5.5x.9 7x.45 7.5n.45', '0r.9 1.5o.45 2x.45 2.5r.9 4r.45 4.5y.9 6o.45 6.5y.45 7x.45 7.5n.45'),
    'call': ('0r2.8 3x.9 4o2.8 7n.9', '0r2.8 3y.9 4x1.9 6o.9 7n.9'), 'down': ('0r.9 1r.45 1.5x.9 2.5o.9 3.5r.45 4r.9 5x.45 5.5o.9 6.5x.45 7n.9', '0r.9 1r.45 1.5x.9 2.5y.9 3.5r.45 4r.9 5o.45 5.5y.9 6.5x.45 7n.9'), 'deep': ('0r5.8 6x1.8', '0r6.8 7n.9')}
HALF = {'tune': '0r1.3 1.5r.45 2.5x.45 3.5n.45', 'call': '0r2.8 3n.9', 'down': '0r.9 1r.45 1.5x.9 2.5o.45 3n.9', 'deep': '0r3.9'}
def section(b): return 'call' if B0 <= b < C0 else 'down' if C0 <= b < D0 else 'deep' if D0 <= b < A1 else 'tune'
def lowest(n):
    while n < p('E1'): n += 12
    return n
for k, (b, a, l, root, x, y, _, _, _) in enumerate(HARMONY):
    goal = HARMONY[k + 1][3] if k + 1 < len(HARMONY) else p('E1')
    if 44 <= b < 47:
        for j in range(8 if l == 8 else 4): s.fm(1, b, a + j, .7, root + (12 if (a + j) % 8 in (3, 6) else 0), BASS, 7 - (b - 44) * 2)
        continue
    kind = section(b)
    line = FULL[kind][b % len(FULL[kind])] if l >= 8 else HALF[kind] if l >= 4 else '0r.9 1.5r.45 2o.9'
    for hit in line.split():
        j = next(i for i, c in enumerate(hit) if c in 'roxyn')
        n = {'r': root, 'o': root + 12, 'x': lowest(root + x), 'y': lowest(root + y), 'n': lowest(goal - 1 if goal > root else goal + 1 if goal < root else root + x)}[hit[j]]
        s.fm(1, b, a + float(hit[:j]), float(hit[j + 1:]), n, BASS, 3 if hit[j] in 'rn' else 5)

# ----- The tune. Long notes sing, short ones only lead there
def sing(ch, start, part, ins, vol, pan=0, up=0):
    for k, line in part.items():
        for a, n, l in notes(line): s.fm(ch, start + k, a, l * (.98 if l >= 1.5 else .86 if l >= 1 else .8), n + up, ins, vol + (0 if l >= 1.5 else 2 if l >= 1 else 4), pan)
TUNE = {
    0: '1.5B3,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1 7.5D4,.5', 1: '0B4,1 1A4,.5 1.5B4,1 2.5D5,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5D4,1 7.5D4,.5', 2: '0E4,5.5 6D4,.5 6.5E4,.5 7G4,1', 3: '0A4,1.5 1.5G4,.5 2E4,4',
    4: '1.5B3,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1 7.5A4,.5', 5: '0B4,1 1A4,.5 1.5B4,1 2.5D5,1 3.5G5,1 4.5F#5,1 5.5D5,1 6.5B4,1 7.5D5,.5', 6: '0E5,5.5 6D5,.5 6.5E5,.5 7G5,1', 7: '0F#5,1.5 1.5D5,.5 2B4,4',
    8: '1.5C4,.5 2E4,.5 2.5G4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5G4,1.5', 9: '0C5,1 1B4,.5 1.5G4,1 2.5B4,1 3.5A4,1 4.5G4,1 5.5F#4,1 6.5D4,1 7.5F#4,.5'}
sing(2, A0, TUNE, LEAD, 1); sing(2, A1, TUNE, LEAD, 1)
# The same tune, and two different ends: the first one asks, and the second one goes up to a chord that doesn't belong here
sing(2, A0, {10: '0D4,2.5 2.5F#4,.5 3A4,1 4C5,2 6B4,.5 6.5A4,.5 7F#4,1', 11: '0A4,3 3B4,.5 3.5C5,.5 4B4,1 5F#4,1 6D#5,1.8'}, LEAD, 1)
sing(2, A1, {10: '0E5,2.5 2.5C5,.5 3E5,1 4A5,2 6G5,.5 6.5E5,.5 7C5,1', 11: '0E5,3 3C5,1 4B4,2 6D#5,1 7F#5,1'}, LEAD, 1)

# ----- The second voice. First it only speaks when the tune holds a note, and it always wants to go the other way
sing(5, A0, {2: '1G4,.5 1.5B4,.5 2D5,1.5 3.5C5,.5 4B4,1 5G4,.9', 3: '2C5,.5 2.5B4,.5 3A4,.9 4.5A4,.5 5B4,.5 5.5F#5,.5 6.5D#5,1.4', 4: '0E5,1.4', 6: '1G4,.5 1.5B4,.5 2D5,1 3G5,1.5 4.5D5,.5 5B4,.9', 7: '2A4,.5 2.5D5,.5 3F#5,.9 4.5G#4,.5 5B4,.5 5.5D5,.5 6E5,.5 6.5G#5,1.4'}, KEYS, 7, 1)
sing(5, A0, {8: '0C6,2 2B5,1 3G5,3', 9: '0E5,3 4D5,3', 10: '0C6,2 2A5,1 3F#5,1', 11: '0F#5,3 4D#5,3'}, BELLS, 15, -1)
# And when the tune's back, it has the call, as if the two had always belonged together
sing(5, A1, {0: '0F#5,2 2G5,1 3B5,4', 1: '0G5,2 2F#5,1 3E5,4', 2: '1G4,.5 1.5B4,.5 2E5,1 3D5,.5 3.5B4,.5 4G4,1 5A4,.5 5.5B4,.5 6E5,.9', 3: '0C5,2 2B4,1 3A4,.8 4.5E5,.5 5F#5,.5 5.5A5,.5 6.5D#5,1.4', 4: '0B5,2 2A5,1 3G5,2 5F#5,1 6E5,1.8',
    5: '0G4,2 2A4,1 3B4,1 4D5,1.5 5.5B4,1 6.5G4,1.4', 6: '1G4,.5 1.5B4,.5 2D5,1.5 3.5G5,2 5.5D5,.5 6B4,.9', 7: '0A4,2 2.5D5,.5 3F#5,.9 4.5G#4,.5 5B4,.5 5.5D5,.5 6E5,.5 6.5G#5,1.4', 8: '0E5,2 2D5,1 3C5,4', 9: '0E5,3 4D5,3', 10: '0A4,2 2B4,1 3C5,4', 11: '0C5,2 2A4,1 3F#4,.9 4A4,2 6B4,1.8'}, KEYS, 6, 1)

# ----- The call: three notes, and another place to go each time. Somebody answers
sing(2, 0, {1: '4F#4,2 6G4,1 7B4,3.8', 3: '4F#4,2 6G4,1 7D5,.9'}, LEAD, 3)
s.play(5, 0, {0: '0B5,2 3D6,2 6A5,2', 1: '0G5,3', 2: '4B5,1 5D6,1 6E6,2'}, BELLS, 13, 1)
sing(2, B0, {0: '0F#4,2 2G4,1 3B4,2.5 5.5A4,.5 6G4,1 7A4,1', 1: '0B4,1.5 1.5G4,.5 2E4,1.8 4F#4,2 6G4,1 7E4,3.8', 2: '3D4,.5 3.5E4,.5 4G4,1 5A4,.5 5.5B4,1.5 7D5,1', 3: '0B4,2 2A4,1 3G4,.8 4F#4,2 6G4,1 7D5,3.8',
    4: '3C5,.5 3.5B4,.5 4F#4,2 6G4,1 7C5,3.8', 5: '3B4,.5 3.5A4,.5 4F#4,2 6G4,1 7B4,3.8', 6: '3D5,.5 3.5E5,.5 4G5,1.5 5.5F#5,.5 6D5,1 7E5,1', 7: '0D5,1.5 1.5C5,.5 2A4,1.8 4B4,2 6D5,1 7G5,1'}, LEAD, 1)
sing(5, B0, {0: '3.5D5,.5 4E5,.5 4.5G5,1.5', 2: '0E5,.5 .5D5,.5 1C5,.5 1.5A4,.5 2C5,.9', 4: '0G5,.5 .5F#5,.5 1D5,.5 1.5B4,.5 2E5,.9', 5: '0B5,.5 .5G5,.5 1E5,.5 1.5D5,.5 2G5,.9', 6: '0G5,.5 .5E5,.5 1D5,.5 1.5C5,.5 2A5,.9', 7: '4D5,.5 4.5G5,.5 5B5,2.8'}, KEYS, 7, 1)

# ----- The descent: one line from beginning to end
sing(2, C0, {0: '0E5,3 3D5,.5 3.5E5,.5 4G5,2 6F#5,1 7E5,1', 1: '0D5,2.5 2.5B4,.5 3D5,1 4G4,3 7A4,1', 2: '0B4,3 3A4,.5 3.5B4,.5 4D5,2 6C#5,1 7B4,1', 3: '0A4,2.5 2.5F#4,.5 3A4,1 4D4,2 6F#4,.5 6.5A4,.5 7D5,1',
    4: '0F5,1.5 1.5D5,.5 2F5,1 3A5,2.5 5.5G5,.5 6F5,1 7G5,1', 5: '0A5,1 1G5,.5 1.5F5,1 2.5D5,1 3.5F5,1 4.5C5,1 5.5D5,2.4', 6: '0E5,2 2C5,.5 2.5D5,.5 3E5,1.5 4.5G5,1.5 6E5,1 7D5,1', 7: '0C5,1.5 1.5A4,.5 2G4,2 4A4,1 5C5,1 6D5,1 7E5,1',
    8: '0Eb5,1.5 1.5C5,.5 2Eb5,1 3G5,3 6F5,.5 6.5Eb5,.5 7F5,1', 9: '0D5,1.5 1.5Bb4,.5 2D5,1 3F5,3 6D5,.5 6.5C5,.5 7D5,1', 10: '0E5,2 2D5,1 3C#5,2 5E5,1 6G5,1 7A5,1', 11: '0A5,3 3G5,1 4F#5,2 6E5,1 7D5,1',
    12: '0G5,3 3F5,.5 3.5G5,.5 4Bb5,2 6A5,1 7G5,1', 13: '0A5,3 3G5,.5 3.5A5,.5 4C6,2 6A5,1 7F5,1', 14: '0B5,4 4A5,1 5G5,1 6F#5,1 7D5,1', 15: '0E5,2 2C5,1 3A4,1 4D#5,2 6F#5,1.8'}, LEAD, 1)
# Below it the original's broken chords, until the second voice has something to say as well
for k, line in enumerate(('C4 G4 B4 E5', 'C4 G4 B4 D5', 'B3 F#4 A4 D5', 'B3 F#4 A4 D5', 'Bb3 F4 A4 D5', 'Bb3 F4 A4 C5')):
    c = line.split()
    for j, i in enumerate((0, 1, 2, 3, 2, 1, 2, 3, 0, 1, 2, 3, 2, 1, 3, 2)): s.fm(5, C0 + k, j / 2, .44, p(c[i]), SOFT, 11 if j % 3 == 0 else 14, 1)
sing(5, C0, {6: '0A4,3 3G4,1 4C5,3 7B4,1', 7: '0A4,1.5 2C5,.5 2.5D5,.5 3E5,3 6.5D5,.5 7C5,1', 8: '0C5,3 3Bb4,.5 3.5Ab4,.5 4C5,3 7Ab4,1', 9: '0Bb4,3 3A4,.5 3.5G4,.5 4Bb4,3 7G4,1', 10: '0G4,3 3G4,2 5C#5,1 6E5,1 7C#5,1', 11: '0C5,4 4A4,2 6C5,1.8',
    12: '0Bb4,4 4D5,2 6F5,1 7D5,1', 13: '0C5,4 4F5,2 6C5,1.8', 14: '0D5,2 2G5,1 3F#5,1 4D5,2 6B4,1.8', 15: '0C5,2 2A4,1 3F#4,1 4A4,2 6B4,1.8'}, KEYS, 8, 1)

# ----- The deep: the call, twice as slow, and the beginning of the tune somewhere below
s.play(2, D0, {0: '0F#5,4 4G5,2 6B5,2', 1: '0B5,4 4A5,2 6G5,2', 2: '0F#5,4 4G5,2 6E5,2', 3: '0E5,3 4D5,2 6F#5,2'}, BELLS, 9, 0, 0, .97)
sing(5, D0, {0: '4.5B3,.5 5E4,.5 5.5G4,1 6.5A4,1.4', 1: '0G4,2 4.5B3,.5 5E4,.5 5.5G4,1 6.5B4,1.4', 2: '0A4,2 4.5C4,.5 5E4,.5 5.5G4,1 6.5C5,1.4', 3: '0B4,1.5 1.5A4,.5 2F#4,1.8 4D4,.5 4.5F#4,.5 5A4,1 6B4,1.8'}, SOFT, 6, 1)
# Who's first?
sing(2, D0, {4: '0B3,.5 .5E4,.5 1G4,1 2A4,1 3G4,1', 5: '0D4,.5 .5G4,.5 1B4,1 2C5,1 3B4,1', 6: '0F#4,.5 .5B4,.5 1D5,1 4A4,.5 4.5D5,.5 5F#5,1'}, LEAD, 2)
sing(5, D0, {4: '4E4,.5 4.5A4,.5 5C5,1 6D5,1 7C5,1', 5: '4G4,.5 4.5C5,.5 5E5,1 6F#5,1 7E5,1', 6: '2A4,.5 2.5D5,.5 3F#5,1 6B4,.5 6.5E5,.5 7G5,1'}, KEYS, 4, 1)

# ----- Everybody at once, three against two
def together(b, hits, run):
    for a, low, mid, high, top in hits:
        l = 1.2
        s.fm(1, b, a, l, p(low), BASS, 2); s.fm(3, b, a, l, p(mid), KEYS, 8, 1); s.fm(4, b, a, l, p(high), KEYS, 8, -1); s.fm(5, b, a, l, p(high) - 12, SOFT, 11); s.fm(2, b, a, l, p(top), LEAD, 1)
    sing(2, b, {0: run}, LEAD, 2); sing(5, b, {0: run}, SOFT, 11, 0, -12)
together(47, ((0, 'B1', 'D#4', 'A4', 'F#4'), (1.5, 'A1', 'D#4', 'B4', 'A4'), (3, 'F#1', 'F#4', 'A4', 'B4'), (4.5, 'B1', 'F#4', 'A4', 'D#5')), '6F#5,.5 6.5E5,.5 7D#5,.5 7.5B4,.5')
s.play(1, 47, {0: '6B1,.9 7D#2,.9'}, BASS, 3)
together(CODA, ((0, 'E1', 'G4', 'D5', 'G5'), (1.5, 'E2', 'G4', 'D5', 'F#5'), (3, 'D2', 'F#4', 'C5', 'E5'), (4.5, 'C2', 'E4', 'B4', 'D5')), '6B4,.5 6.5D5,.5 7E5,.5 7.5G5,.5')
s.play(1, CODA, {0: '6C2,.9 7B1,.9'}, BASS, 3)
together(CODA + 1, ((0, 'A1', 'G4', 'C5', 'A5'), (1.5, 'A1', 'G4', 'C5', 'G5'), (3, 'B1', 'A4', 'E5', 'F#5'), (4.5, 'B1', 'A4', 'D#5', 'D#5')), '6B4,1.8')
s.play(1, CODA + 1, {0: '6B1,.9 7D2,.9'}, BASS, 3)

# ----- Keys
COMP = {'tune': (((0, 1.2), (3.5, .8), (5.5, 1.6)), ((.5, .5), (2.5, 1.2), (5, .5), (6.5, 1))), 'call': (((0, 3.8), (4, 3.6)),) * 2, 'down': (((0, 2.6), (3.5, 1.6), (5.5, 2.2)), ((0, 1.2), (1.5, 1.7), (3.5, 1.6), (5.5, 2.2))), 'deep': (((0, 7.7),),) * 2}
for b, a, l, _, _, _, low, high, top in HARMONY:
    kind = section(b)
    for at, length in COMP[kind][b % 2]:
        if not a <= at < a + l:
            if at < a and at + length > a + .5: at, length = a, at + length - a
            else: continue
        length = min(length, a + l - at - .05)
        quiet = 13 if kind in ('call', 'deep') else 11 if at == a else 14
        s.fm(3, b, at, length, low, KEYS, quiet, 1); s.fm(4, b, at, length, high, KEYS, quiet, -1)
    if kind == 'tune' or 32 <= b < D0:
        # A square in between, never on the beat
        for at, up in ((1, 0), (2.5, 1), (3, 0), (4.5, 0), (5, 1), (7, 0)):
            if a <= at < a + l: s.psg(2, b, at, .4, (high + 12 if up else top), 0, 11)
    elif 44 <= b < 47:
        for j in range(2 * l): s.psg(2, b, a + j / 2, .4, (low, high, top, high)[j % 4] + 12, 0, 14 - (b - 44) * 2)
for low, high, k, a, l in (('F#4', 'C5', 0, 0, 2.9), ('G4', 'D5', 0, 3, 1), ('E4', 'B4', 0, 4, 11.5), ('E4', 'A4', 2, 0, 3.4), ('E4', 'A4', 2, 3.5, 2), ('G4', 'B4', 2, 5.5, 4), ('F#4', 'A4', 3, 3.5, 4)): s.fm(3, k, a, l, p(low), KEYS, 13, 1); s.fm(4, k, a, l, p(high), KEYS, 13, -1)

# ----- As in Sonic 3, a quiet square repeats the melody a moment later
for start, l, n, ins, vol, pan, x in sorted(s.FM[2]):
    late, bar = start + round(1.5 * s.E8), start / s.BAR
    if late + l < END * s.BAR and not 44 <= bar < 48 and bar < CODA: s.PSG[1].append((late, l, n, 0, 8 + (vol > 7), 0, 0))

# ----- Drums: the kick and the bass belong together
def beat(b, line):
    for k, c in enumerate(line.replace(' ', '')):
        if c != '.': s.drum(b, k / 2, {'K': KICK, 'S': SNARE2, 's': SNARE, 'B': BOOM, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'C': CRASH}[c])
MAIN = {'tune': ('K..K S..K .K.K S...', 'K..K S..K ..K. S..s', 'K..K S... KK.. S.K.'), 'call': ('K... .... S... ..K.', 'K... ..K. S... .K..'), 'down': ('K.K. S..K ..K. S...', 'K.K. S..K K..K S..s'), 'deep': ('K... .... .... ..K.',) * 2}
LINES = {0: 'K... .... .... ..K.', 1: 'K... S..K ..K. S...', 2: 'K... S..K ..K. S.K.', 3: 'K.ss S... 1.12 2.34', 7: 'K..K S..K K.ss S...', 11: 'K..K S..K K..K S.ss', 15: 'K..K S... KSss 1234', 19: 'K... ..K. S... .ss.', 23: 'K... ..ss S.11 2234', 27: 'K.K. S..K K.ss S.1.', 31: 'K.K. S.ss K..K S.S.',
    35: 'K..K ..K. S.ss S.S.', 38: 'K.K. S..K ..K. SsSs', 39: 'K.ss S... S.1. 2.4.', 43: 'K... .... .... 1.24', 44: 'K... K... K... K...', 45: 'K.s. K.s. K.s. K.s.', 46: 'KsKs KsKs SsSs SSSS', 47: 'K..K ..K. .K.. S.S.', 51: 'K..K S..K K.ss S...', 55: 'K..K S..K K..K S.ss', 59: 'K..K S... KSss 1234', 60: 'K..K ..K. .K.. S.S.', 61: 'K..K ..K. .S.. 1234'}
for b in range(END): beat(b, LINES.get(b, MAIN[section(b)][b % len(MAIN[section(b)])]))
for b in (A0, B0, C0, 32, 36, A1, 56, CODA): s.DAC = [d for d in s.DAC if d[0] != b * s.BAR]; s.drum(b, 0, CRASH)
HATS = {'tune': ('x.x.o.x.x.x.o.xx', 'x.x.o.x.x.xxo.x.'), 'call': ('x...x...x...x.x.',) * 2, 'down': ('x.xxx.xxx.xxo.x.', 'x.xxx.xxx.xxx.o.'), 'deep': ('....x.......x...',) * 2}
for b in range(1, END):
    line = HATS[section(b)][b % 2] if b not in (44, 45, 46) else 'x.x.x.x.x.x.x.x.' if b == 44 else 'x' * 16
    for k, c in enumerate(line):
        if c != '.': s.psg(3, b, k / 2, .9 if c == 'o' else .4, p('B5'), 1 if c == 'o' else 2, 7 if c == 'o' else 9 - 2 * (k % 4 == 0))
s.finish(sys.argv[1])
