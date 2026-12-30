# Wawario takes over from the very last machines. This time it's serious, or he thinks it is.
# It's built on the game's final boss theme, with that theme's instruments: a bass that hammers and never lets go, three voices in a chord that creeps down in half steps
# in its crooked rhythm, runs upwards, and a line that falls in big steps, all of it reworked. On top of that, his four knocks, and at the end his own song
# (wawario.py), twice as slow and ten times as big. G minor, 200 beats per minute.
# Writes a file for the game's own sound driver: python3 wawafinal.py wawafinal.smps
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import sys
import songkit as kit
from songkit import *
FINAL, BOSS = 0x0e7c61, 0x0ed315          # Where the final boss theme has its instruments, and the other boss theme
song = s = Song(9, 60)
BLADE, HAMMER, CREEP, SCREAM, TOWER = [s.voice(FINAL, k, k in (0, 2, 3, 4)) for k in range(5)]
HORNS, GRUNT, BRASS = s.voice(BOSS, 3, True), s.voice(BOSS, 4), s.voice(BOSS, 5, True)
BITE = s.voice(0x0ef7c6, 6, True)
STOMP, SLAM, WOO, GO, COMEON, HEY, SNAP, BIG = 0xc3, 0xc0, 0xa9, 0xaa, 0xa5, 0xb6, 0x93, 0x9f
NAMES = 'C C# D Eb E F F# G G# A Bb B'.split()
def nn(k): return NAMES[k % 12] + str(k // 12 - 1)
def tune(b, text, ins=BLADE, vol=-1, up=0, short=.93, ch=2, pan=0):
    for a, n, l in notes(text): s.fm(ch, b, a, l * short, n + up, ins, vol, pan)
def three(b, a, l, ns, ins, vol, third=True):
    # Three voices, one on each side and one that's square
    n = [p(x) if isinstance(x, str) else x for x in ns.split()] if isinstance(ns, str) else list(ns)
    s.fm(4, b, a, l * .95, n[0], ins, vol, -1); s.fm(5, b, a, l * .95, n[1], ins, vol, 1)
    if third: s.psg(1, b, a, l * .92, n[2], 3, 3)
    return n

# ----- What creeps: a whole bar on the first chord, and then down in half steps, three and three and two. Everybody goes there together
CREEPS = ((0, 8, 'Bb4 G4 D4', 'G1'), (8, 3, 'C#5 A4 E4', 'A1'), (11, 3, 'C5 G#4 Eb4', 'Ab1'), (14, 2, 'C5 A4 F#4', 'F#1'))
def creep(b, up=0, ins=CREEP, vol=-2):
    for a, l, c, _ in CREEPS: three(b, a, l, [p(x) + up for x in c.split()], ins, vol)
def hammer(b, bars, up=0):
    # The root, over and over, and an octave where it's about to move
    for k in range(bars * 8):
        a = k % 16; r = next(p(x) for s, l, _, x in CREEPS if s <= a < s + l) + up; s.fm(1, b, k, .88, r + 12 + (12 if a in (3, 6, 10, 13, 15) else 0), HAMMER, -3 if a in (0, 4, 8, 11, 14) else -1)

# ----- Something enormous walks up to the door
for b in (0, 2, 4, 6):
    creep(b, 0, CREEP, -3)
    for a, l, _, r in CREEPS: s.fm(1, b, a, l * .95, p(r) + 12, HAMMER, -4); s.fm(3, b, a, l * .95, p(r) + 24, GRUNT, -2)
tune(1, '4F#4,.45 4.5G4,.45 5A4,.45 5.5C5,.45 6Bb4,.45 6.5C5,.45 7D5,.45 7.5F#5,.45', short=1); tune(3, '4F#4,.45 4.5G4,.45 5A4,.45 5.5Bb4,.45 6C5,.45 6.5D5,.45 7Eb5,.45 7.5F#5,.45', short=1)
tune(4, '0G5,.8 1G5,.8 2G5,.8 3G5,.8 4Bb5,1 5G5,2.8', BITE, -3); tune(5, '0A5,2.8 3G#5,2.8 6F#5,1.8', BITE, -3)
tune(6, '0G5,.8 1G5,.8 2G5,.8 3G5,.8 4Bb5,1 5D6,2.8', BITE, -3); tune(7, '0C#6,2.8 3C6,2.8 6D5,.45 6.5Eb5,.45 7F#5,.45 7.5A5,.45', BITE, -3)

# ----- The hammer never stops, the chords creep, and above it something falls in big steps. He answers it with his fist on the door
for b in range(8, 24, 2): creep(b, 0, CREEP, -2); hammer(b, 2)
FALLS = {8: '0G5,1.9 2D5,1.9 4Bb5,1.9 6G5,1.9', 9: '0A5,2.8 3G#5,2.8 6F#5,1.8', 10: '0G5,.8 1G5,.8 2G5,.8 3G5,.8 4Bb5,1 5G5,2.6', 11: '0C#6,2.8 3C6,2.8 6A5,1.8',
         12: '0Bb5,1.9 2G5,1.9 4D6,1.9 6Bb5,1.9', 13: '0C#6,2.8 3C6,2.8 6A5,1.8', 14: '0D6,.8 1D6,.8 2D6,.8 3D6,.8 4F6,1 5D6,2.6', 15: '0E6,2.8 3Eb6,2.8 6D6,1.8'}
for b, text in FALLS.items():
    knocks = b % 4 >= 2
    tune(b, text, SCREAM if knocks else BLADE, -2); tune(b + 8, text, BITE if knocks else BLADE, -3 if knocks else -2)

# ----- He tries to break the door. Run, bang, bang. One step higher each time
STAIRS = (('G1', 'G4 D4 Bb3', 'G4 A4 Bb4 C5 D5 C5 D5 Eb5'), ('Ab1', 'G#4 Eb4 C4', 'G#4 Bb4 C5 C#5 Eb5 C#5 Eb5 F5'), ('Bb1', 'Bb4 F4 D4', 'Bb4 C5 D5 Eb5 F5 Eb5 F5 G5'), ('C2', 'C5 G4 Eb4', 'C5 D5 Eb5 F5 G5 F5 G5 A5'),
          ('D2', 'D5 A4 F4', 'D5 E5 F5 G5 A5 G5 A5 Bb5'), ('Eb2', 'Eb5 Bb4 G4', 'Eb5 F5 G5 A5 Bb5 A5 Bb5 C6'), ('F2', 'F5 C5 A4', 'F5 G5 A5 Bb5 C6 Bb5 C6 D6'), ('F#2', 'F#5 C5 A4', 'F#5 G5 A5 Bb5 C6 Bb5 C6 D6'))
for k, (r, c, run) in enumerate(STAIRS):
    b = 24 + k; r = p(r); r -= 12 if r >= p('D2') else 0
    for j, n in enumerate(run.split()): s.fm(2, b, j / 2, .47, p(n), BLADE, -1)
    top = p(c.split()[0]) + (12 if k < 5 else 0)
    for a, l in ((4, .8), (5, 1.6)): s.fm(2, b, a, l, top, SCREAM, -3); three(b, a, l, c, HORNS, -4)
    if k == 7:
        for a in (6, 6.5, 7, 7.5): s.fm(2, b, a, .45, p('D6'), SCREAM, -3); three(b, a, .45, c, HORNS, -4)
    three(b, 0, 3.4, c, CREEP, 1)
    for a in range(8): s.fm(1, b, a, .88, r + 12 + (12 if a in (1, 3, 7) else 0), HAMMER, -3 if a in (0, 4, 5) else -1)

# ----- The door is open. His song, twice as slow and ten times as big, and everybody has to sing along
CH = {'Gm': 'G4 D4 Bb3', 'Eb': 'G4 Eb4 Bb3', 'Bb': 'F4 D4 Bb3', 'F': 'A4 F4 C4', 'Cm': 'G4 Eb4 C4', 'D7': 'F#4 D4 C4', 'Ab': 'G#4 Eb4 C4', 'A7': 'G4 E4 C#4'}
LOW = {'Gm': 'G1', 'Eb': 'Eb2', 'Bb': 'Bb1', 'F': 'F1', 'Cm': 'C2', 'D7': 'D2', 'Ab': 'Ab1', 'A7': 'A1'}
CHORUS = 'Gm Gm Eb F Gm Bb A7 D7 Gm Gm Eb Bb Ab Cm D7 D7'.split()
BIGSONG = {32: '0G4,1.8 2G4,1.8 4G4,1.8 6G4,1.8', 33: '0Bb4,1.9 2G4,4 6D5,.9 7F5,.9', 34: '0G5,1.8 2G5,1.8 4F5,1.8 6Eb5,1.8', 35: '0F5,2.8 3C5,.9 4A4,1.8 6C5,1.8', 36: '0Bb4,1.8 2Bb4,1.8 4C5,1.8 6D5,1.8', 37: '0F5,2.8 3D5,.9 4Bb4,1.8 6D5,1.8', 38: '0E5,2.8 3C#5,.9 4G5,1.8 6E5,1.8', 39: '0F#5,1.8 2D5,1.8 4A5,1.8 6C6,1.8',
           40: '0G5,1.8 2G5,1.8 4G5,1.8 6G5,1.8', 41: '0Bb5,1.9 2G5,4 6A5,.9 7Bb5,.9', 42: '0C6,1.8 2Bb5,1.8 4G5,1.8 6Bb5,1.8', 43: '0F5,2.8 3G5,.9 4Bb5,1.8 6D6,1.8', 44: '0C6,2.8 3Bb5,.9 4G#5,1.8 6Eb5,1.8', 45: '0G5,2.8 3F5,.9 4Eb5,1.8 6C5,1.8', 46: '0D5,.8 1D5,.8 2D5,.8 3D5,.8 4F#5,1 5D5,2.6', 47: '0D6,.8 1D6,.8 2D6,.8 3D6,.8 4F#6,1 5D6,2.6'}
for b, text in BIGSONG.items():
    tune(b, text, BRASS if b < 40 else SCREAM, -5 if b < 40 else -4, 12 if b < 40 else 0)
    c = CHORUS[b - 32]; r = p(LOW[c]); r += 12 if r < p('F1') else 0; nx = p(LOW[CHORUS[min(b - 31, 15)]])
    for a, l in ((0, 2.8), (3, 2.8), (6, 1.9)): three(b, a, l, CH[c], TOWER if b % 2 == 0 and a == 0 else HORNS, -4)
    for a, k in enumerate((0, 0, 12, 0, 0, 12, 0, 12)): s.fm(1, b, a, .88, r + 12 + (k if a < 7 else 10), HAMMER, -3 if a in (0, 3, 6) else -1)

# ----- The last fight on the roof: the falling line and the knocks at the same time, and it all goes up
for k, b in enumerate((48, 50)): creep(b, k * 2, TOWER, -4)
for b in (52, 54): creep(b, 5 if b == 52 else 7, HORNS, -4)
hammer(48, 2); hammer(50, 2, 2); hammer(52, 2, 5); hammer(54, 2, -5)
for b, up in ((48, 0), (50, 2), (52, 5), (54, 7)):
    tune(b, '0G5,.45 .5D5,.45 1Bb4,.45 1.5D5,.45 2G5,.45 2.5D5,.45 3Bb4,.45 3.5D5,.45 4Bb5,.45 4.5F5,.45 5D5,.45 5.5F5,.45 6Bb5,.45 6.5F5,.45 7D5,.45 7.5F5,.45', BLADE, -2, up)
    tune(b + 1, '0A5,.45 .5E5,.45 1C#5,.45 1.5E5,.45 2A5,.9 3G#5,.45 3.5Eb5,.45 4C5,.45 4.5Eb5,.45 5G#5,.9 6F#5,.45 6.5F#5,.45 7F#5,.9', BLADE, -2, up)
for b in (56, 58):
    for a, l, c in ((0, 1, 'G4 D4 Bb3'), (1.5, .5, 'G4 D4 Bb3'), (2, 1, 'G4 D4 Bb3'), (3.5, .5, 'A4 E4 C#4'), (4, 1, 'Bb4 F4 D4'), (5, 1, 'C5 G#4 Eb4'), (6, 2, 'C#5 A4 E4')): three(b, a, l * .9, c, HORNS, -5); s.fm(1, b, a, l * .9, p('G1') + 12 + {0: 0, 1.5: 0, 2: 0, 3.5: 2, 4: 3, 5: 5, 6: 6}[a], HAMMER, -4); s.fm(2, b, a, l * .9, p(c.split()[0]) + 12, SCREAM, -4)
    for a in range(8): three(b + 1, a, .8, 'F#4 D4 C4' if a < 6 or b == 56 else 'A4 F#4 C4', HORNS, -4); s.fm(1, b + 1, a, .85, p('D2') + 12 - (12 if a % 2 == 0 else 0) + 0, HAMMER, -3)
tune(57, '0D5,.8 1D5,.8 2D5,.8 3D5,.8 4F#5,1 5D5,1.8 7F#5,.9', BITE, -4); tune(59, '0D5,.45 .5Eb5,.45 1F#5,.45 1.5G5,.45 2A5,.45 2.5Bb5,.45 3C6,.45 3.5D6,.45 4F#6,.9 5D6,.9 6F#5,1.8', BITE, -4)

# ----- That third horn hasn't got a day off either: it gallops along low, or repeats the tune, or both
GALLOP = [b for b in range(s.BARS) if 16 <= b < 24 or 48 <= b < 56]
for b in GALLOP:
    up = 0 if b < 24 else (0, 2, 5, -5)[(b - 48) // 2]
    for a, l in ((0, .9), (1, .45), (1.5, .45), (2, .9), (3, .9), (4, .45), (4.5, .45), (5, .9), (6, .9), (7, .45), (7.5, .45)):
        r = next(p(x) for t, m, _, x in CREEPS if t <= a + b % 2 * 8 < t + m) + up; s.fm(3, b, a, l * .92, r + 24 + (12 if r + 24 < p('D3') else 0), GRUNT, -1)
# Where it's the first time, only one long low note
for b in range(8, 16, 2):
    for a, l, _, r in CREEPS: s.fm(3, b, a, l * .95, p(r) + 24, GRUNT, -1)
s.FM[3] += [(t + 9, l, n, ins, vol + 9, 1 if (t // s.BAR) % 2 else -1, 0) for t, l, n, ins, vol, pan, x in sorted(s.FM[2]) if t // s.BAR >= 32 and t // s.BAR not in GALLOP]
# And the other square sprinkles sixteenths over all of it
for b in range(s.BARS):
    if b < 12 or b >= 56: continue
    if 32 <= b < 48: t = CH[CHORUS[b - 32]].split()
    elif 24 <= b < 32: t = STAIRS[b - 24][1].split()
    else: t = None
    for k in range(16):
        if t is None: q = [p(x) + (0 if b < 24 else (0, 2, 5, 7)[(b - 48) // 2]) for x in next(c for a, l, c, _ in CREEPS if a <= k / 2 + b % 2 * 8 < a + l).split()]
        else: q = [p(x) for x in t]
        q = sorted(q); q.append(q[0] + 12)
        if b < 16 and k % 2: continue
        s.psg(2, b, k / 2, .42 if b >= 16 else .8, q[(0, 1, 2, 3, 2, 1, 2, 3)[k % 8 if b >= 16 else k // 2]] + 12, 2, 5 if k % 4 == 0 else 7)

# ----- Drums
for b in range(s.BARS):
    if b < 8: hits = [(0, SLAM if b % 2 == 0 else STOMP)] + ([(3, STOMP), (6, STOMP)] if b % 2 else [(4, STOMP)]) + ([(k / 2, SNARE) for k in range(8, 16)] if b in (3, 7) else [(7, WOO)] if b == 5 else [])
    elif b >= 56: hits = [(0, SLAM), (1.5, SNARE), (2, BIG), (3.5, SNARE), (4, STOMP), (5, STOMP), (6, BIG)] if b % 2 == 0 else [(k / 2, BIG if k % 4 == 0 else SNARE) for k in range(12)] + [(6, COMEON if b == 57 else GO)]
    elif 24 <= b < 32: hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (3.5, SNARE), (4, SLAM), (5, SLAM), (6, KICK), (6.5, KICK), (7, SNARE)] if b < 31 else [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, SLAM), (5, SLAM), (6, BIG), (6.5, SNARE), (7, BIG), (7.5, SNARE)]
    elif 32 <= b < 48: hits = [(0, STOMP), (1, KICK), (2, BIG), (3, KICK), (3.5, KICK), (4, KICK), (5, KICK), (6, BIG), (7, SNARE if b % 2 else KICK)] + ([(7.5, SNARE)] if b % 4 == 3 else [])
    else: hits = [(0, STOMP), (1, KICK), (2, SNARE), (3, KICK), (4, STOMP), (4.5, KICK), (5, KICK), (6, BIG), (7, KICK)] + ([(7.5, SNARE)] if b % 2 else [])
    if b in (8, 16, 32, 40, 48): hits[0] = (0, SLAM)
    if b in (15, 23, 39, 47, 55): hits = [h for h in hits if h[0] < 4] + [(4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, TOM3), (7, HEY if b in (23, 47) else BIG)]
    done = {}
    for a, n in hits: done[a] = n
    for a, n in sorted(done.items()): s.drum(b, a, n)
    if b >= 8:
        for a in range(16): s.psg(3, b, a / 2, .45, 0, 2 if a % 8 == 4 else 1, 1 if a % 8 == 4 else 3 if a % 2 == 0 else 6)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + 6, pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
if __name__ == '__main__': s.finish(sys.argv[1])
