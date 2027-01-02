# Before the bell: what plays while the lights go on and two names are called. It never lets go, it only gets closer.
# Wawario's theme (from "Mario, Luigi, Wario, Waluigi, Wawario and Wawaluigi") on the ground of "Giga Size" from Deltarune Chapter 2 by Toby Fox (MIDI brought by heccfluffin):
# its bass, its harpsichord, its guitars and its key are down there, and up here it's all about him. For the instruments of Sonic 3 & Knuckles.
# Its last three chords are A, B and C: the next step is the F that the fight's song stands on. The pictures change with its bars, see N3DSBoxingIntro
# Writes a file for the game's own sound driver: python3 weighin.py weighin.smps
import sys
from songkit import *

s = Song(14, 24)

# ----- The instruments: the fight's own, and the one that was closest to the original's harpsichord
HORNS = s.voice(0x0ef7c6, 6, True)                 # His voice, here and in the ring
PLUCK = s.voice(0xe6764, 1, True)                  # The harpsichord
PAD = s.voice(0xee1bf, 0, True)                    # Soft, and it swells
FUZZ = s.voice(0xe8a81, 0)
BASS = s.voice(SHARED, 0x15)
BRASS = s.voice(SHARED, 0x0a, True)

# ----- The ground. Root and fifth in sixteenths, the riff on it, and the harpsichord that circles around two notes a half tone apart
#          bass          guitar         harpsichord: its top, and the two notes
CHORDS = {'C#m': ('C#2', 'G#2', 'C#3', 'G#3', 'G#3', 'C#4', 'C4'), 'A': ('A1', 'E2', 'A2', 'E3', 'A3', 'C#4', 'C4'), 'F#m': ('F#1', 'C#2', 'F#2', 'C#3', 'F#3', 'C#4', 'C4'),
          'B': ('B1', 'F#2', 'B2', 'F#3', 'F#3', 'D#4', 'D4'), 'G#': ('G#1', 'D#2', 'G#2', 'D#3', 'F#3', 'C4', 'B3')}
def chord_at(names, a): return CHORDS[names[0] if a < 4 or len(names) == 1 else names[1]]
def floor(b, names, vol):
    for k in range(16): c = chord_at(names, k / 2); s.fm(1, b, k / 2, .46, p(c[1] if k in (4, 6, 8, 9, 12, 15) else c[0]), BASS, vol)
def pluck(b, names, vol, soft=4):
    for k, n in enumerate('T . , . T - T . T . , . T - T -'.split()):
        if n == '-': continue
        c = chord_at(names, k / 2); n = p({'T': c[4], '.': c[5], ',': c[6]}[n])
        s.fm(5, b, k / 2, .8 if k in (4, 12) else .46, n, PLUCK, vol, 1 if k % 4 else 0); s.psg(1, b, k / 2, .42, n + 12, 3, soft)
def riff(b, names, vol, long=False):
    # A real power chord: two guitars, one on each side
    hits = ((0, 3.8, 0), (4, 3.8, 0)) if long else ((0, .9, 0), (1, .45, 0), (2, .45, 0), (3, .45, 1), (3.5, .45, 0), (4.5, .45, 1), (5, .45, 0), (6, .45, 0), (7, .45, 1), (7.5, .45, 0))
    for a, l, k in hits:
        c = chord_at(names, a); up = 5 if k else 0
        s.fm(4, b, a, l, p(c[2]) + up, FUZZ, vol, -1); s.fm(3, b, a, l, p(c[3]) + up, FUZZ, vol, 1)

# ----- His song, whole, from the first knock to the last note
HIS = {0: '0C#5,.7 1C#5,.7 2C#5,.7 3C#5,.7 4E5,.95 5C#5,.9 6B4,.9 7C#5,.9', 1: '0C#5,.8 1C#5,.45 1.5C#5,1.3 3C#5,.45 3.5C#5,.45 4E5,.95 5C#5,1.8 7E5,.9',
       2: '0D#5,.8 1D#5,.8 2D#5,.8 3D#5,.8 4D#5,.9 5C#5,.9 6D#5,.9 7E5,.95', 3: '0C#5,5.6',
       4: '0C#5,1.6 2C#5,1.8 4C#5,.8 5C#5,.8 6C#5,.8 7C#5,.8', 5: '0C#5,.45 .5C#5,.45 1C#5,.45 1.5C#5,.45 2C#5,.9 3C#5,1.8 5C#5,.8 6E5,.9 7F#5,.95',
       6: '0E5,.95 1E5,.8 2F#5,.9 3G#5,1.95 5A5,1.95 7G#5,.95', 7: '0F#5,.45 .5G#5,.45 1F#5,.95 2D#5,.95 3C5,.95 4G#5,3.6'}
PATH = (('C#m',), ('A',), ('B',), ('C#m', 'G#'), ('F#m',), ('A',), ('F#m',), ('G#',))
def his(b, text, vol, double=4, up=0):
    # One horn that nobody covers, and an octave above it a square that gives it an edge
    for a, n, l in notes(text): s.bend(2, b, a, l, n + up, HORNS, vol, 0, 1 if l >= 1.8 else 0); s.psg(2, b, a, l * .92, n + up + 12, 3, double)

# ----- 0: The original's first bars. The bass stays on one note and only the other one creeps, the guitars ring out
for b, other, half in ((0, 'G#2', None), (1, 'A2', None), (2, 'F#2', None), (3, 'A2', 'G#2')):
    for k in range(16): s.fm(1, b, k / 2, .46, p((half if half and k >= 7 else other) if k in (4, 6, 8, 9, 12, 15) else 'C#2'), BASS, 3 - b // 2)
for b, a, l, n in ((0, 0, 15.6, 'C#3'), (2, 0, 7.8, 'C#3'), (3, 0, 3.8, 'D#3'), (3, 4, 3.8, 'E3')): s.fm(4, b, a, l, p(n), FUZZ, 4, -1); s.fm(3, b, a, l, p(n) + 7 - (n == 'D#3'), FUZZ, 4, 1)
for b, names, top in ((1, ('A',), 7), (2, ('F#m',), 6), (3, ('A', 'C#m'), 5)): pluck(b, names, 9 - b, top)
# One knock from far away, and then another one
for b, t in ((1, '6C#5,.7 7C#5,.7'), (2, '6C#5,.7 7C#5,.7'), (3, '4C#5,.7 5C#5,.7 6C#5,.7 7C#5,.7')): his(b, t, 5 - b, 7)
# ----- 4: His song. The first half over ringing guitars, the second one over the riff
for k in range(8):
    b = 4 + k; floor(b, PATH[k], 1 if k < 4 else 0); pluck(b, PATH[k], 5 if k < 4 else 4, 5); riff(b, PATH[k], 3 if k < 4 else 2, k < 4); his(b, HIS[k], -1 if k < 4 else -2)
# ----- 12: And there he stands. Once more the beginning, with the brass in the original's rhythm
for k, name in ((0, 'C#m'), (1, 'A')):
    b = 12 + k; floor(b, (name,), 0); riff(b, (name,), 1); his(b, HIS[k], -3, 3)
    high, low = (('G#4', 'E4'), ('A4', 'E4'))[k]
    for a, l in ((0, 1), (2, 1), (3.5, 1), (5, .7), (6, .7), (7, .7)): s.fm(5, b, a, l, p(high), BRASS, 2, 1); s.psg(1, b, a, l, p(low), 3, 4)

# ----- 14 to 21: And suddenly he has something to say. Nobody plays but the harpsichord, as at the original's end, and what it plays is his own song, half as fast
ALONE = {0: '0C#5,1.9 2C#5,1.9 4C#5,1.9 6C#5,1.9', 1: '0E5,1.9 2C#5,1.9 4B4,1.9 6C#5,1.9', 2: '0C#5,1.9 2C#5,.9 3C#5,2.8 6C#5,.9 7C#5,.9', 3: '0E5,1.9 2C#5,3.8 6E5,1.9',
         4: '0D#5,1.9 2D#5,1.9 4D#5,1.9 6D#5,1.9', 5: '0D#5,1.9 2C#5,1.9 4D#5,1.9 6E5,1.9', 6: '0C#5,3.8 4E5,1.9 6F#5,1.9', 7: '0G#5,1.9 2F#5,1.9 4D#5,1.9 6C5,1.9'}
HAND = ('C#3 G#3 E4 G#3', 'A2 E3 C#4 E3', 'F#2 C#3 A3 C#3', 'A2 E3 C#4 E3', 'B2 F#3 D#4 F#3', 'G#2 D#3 C4 D#3', 'A2 E3 C#4 E3', 'G#2 D#3 F#3 C4')
for k, t in ALONE.items():
    for a, n, l in notes(t):
        s.fm(5, 14 + k, a, l, n, PLUCK, 0); s.psg(1, 14 + k, a + .5, l * .8, n, 3, 7)      # The empty hall
    for i, n in enumerate(HAND[k].split() * 2): s.fm(3, 14 + k, i, .95, p(n), PLUCK, 4, -1)
    s.fm(2, 14 + k, 0, 7.8, p(('E4', 'E4', 'C#4', 'E4', 'F#4', 'D#4', 'E4', 'C4')[k]), PAD, 7 - k // 3, 1)
# His heart comes back in the second half, very low
for k, root in {4: 'B1', 5: 'G#1', 6: 'A1', 7: 'G#1'}.items():
    for q in range(16) if k >= 6 else range(0, 16, 2): s.fm(1, 14 + k, q / 2, .42, p(root), BASS, 8 - k)

# ----- 22: A, B, and everybody climbs
his(22, '0C#5,.7 1C#5,.7 2C#5,.7 3E5,.95 4D#5,.7 5D#5,.7 6F#5,.95 7G#5,.95', -3, 2)
floor(22, ('A', 'B'), 0); riff(22, ('A', 'B'), 1)
for a, high, low in ((0, 'E4', 'C#4'), (1, 'E4', 'C#4'), (2, 'E4', 'C#4'), (3, 'A4', 'E4'), (4, 'F#4', 'D#4'), (5, 'F#4', 'D#4'), (6, 'B4', 'F#4'), (7, 'B4', 'F#4')): s.fm(5, 22, a, .8, p(high), BRASS, 1, 1); s.psg(1, 22, a, .8, p(low), 3, 3)
# 23: C. He falls for half a bar, everybody holds their breath; when he lands, they all hit it, and then it's only waiting for the bell
for k in range(16): s.fm(1, 23, k / 2, .44, p('C2'), BASS, 0)
his(23, '0G5,3.7', -1, 4)
for a, vol in ((0, 4), (4, 0)):
    s.fm(4, 23, a, 3.6, p('C3'), FUZZ, vol, -1); s.fm(3, 23, a, 3.6, p('G3'), FUZZ, vol, 1); s.fm(5, 23, a, 3.6, p('Bb4'), BRASS, vol, 1); s.psg(1, 23, a, 3.6, p('E4'), 3, 3)
his(23, '4G4,.7 5G4,.7 6G4,.7 7G4,.7', -3, 3)

# ----- The drums: a heart first, then the original's beat, his feet, and a roll
for b in range(24):
    if b < 2: hits = {0: BOOM} if b == 0 else {0: KICK, 1: KICK, 4: KICK, 5: KICK}
    elif b < 4: hits = {0: KICK, 1: KICK, 4: KICK, 5: KICK}
    elif b < 8: hits = {0: KICK, 2: SNARE, 3.5: KICK, 5: KICK, 6: SNARE}
    elif b < 12: hits = {0: KICK, 2: SNARE, 3: KICK, 3.5: KICK, 5: KICK, 6: SNARE, 7: KICK}
    elif b < 14: hits = {0: KICK, 1: KICK, 2: SNARE, 3: KICK, 3.5: KICK, 5: KICK, 6: SNARE, 7: KICK}
    elif b < 22: hits = {0: KICK, 1: KICK, 4: KICK, 5: KICK} if b >= 20 else {0: KICK, 1: KICK} if b >= 18 else {}
    elif b == 22: hits = {0: KICK, 1: KICK, 2: SNARE, 3: KICK, 4: SNARE, 5: SNARE, 6: SNARE, 6.5: SNARE, 7: SNARE, 7.5: SNARE}
    else: hits = {0: KICK, 1: TOM1, 1.5: TOM1, 2: TOM2, 2.5: TOM2, 3: TOM3, 3.5: TOM4, 4: CRASH}
    roll = {3: {6: TOM1, 7: TOM2, 7.5: TOM3}, 7: {6: SNARE, 7: TOM2, 7.5: TOM3}, 11: {5: TOM1, 5.5: TOM1, 6: SNARE, 6.5: SNARE, 7: TOM2, 7.5: TOM4}, 21: {6: SNARE, 7: SNARE, 7.5: SNARE}}.get(b)
    if roll: hits = {a: x for a, x in hits.items() if a < min(roll)}; hits.update(roll)
    if b in (4, 8, 12, 22): hits[0] = CRASH
    for a, x in sorted(hits.items()): s.drum(b, a, x)
    if 2 <= b < 14 or b in (21, 22):
        double = b in (12, 13, 22)
        for k in range(16 if double else 8): a = k / 2 if double else k; s.psg(3, b, a, .3, 0, 2 if a in (3, 7) and b >= 4 else 1, (3 if a % 1 == 0 else 6) + (2 if b < 4 else 0))

# ----- The mix: he's in front, the ground is wide and right behind him
MIX = {BASS: 0, FUZZ: 4, HORNS: 0, BRASS: 1, PLUCK: 2, PAD: 1}
def by(bar, ins): return MIX.get(ins, 0) + (-1 if bar >= 22 else 0)
for ch in s.FM: s.FM[ch] = [e[:4] + (max(e[4] + by(e[0] // s.BAR, e[3]), 0),) + e[5:] for e in s.FM[ch]]
if __name__ == '__main__': s.finish(sys.argv[1] if len(sys.argv) > 1 else 'weighin.smps')
