# The bell rings: Wawario's last fight, in the ring. F, and it never leaves the floor.
# An arrangement of "Knock You Down !!" from Deltarune Chapter 2 by Toby Fox, for the instruments of Sonic 3 & Knuckles, with Wawario's own theme
# (from "Mario, Luigi, Wario, Waluigi, Wawario and Wawaluigi") woven in where the original catches its breath. Both stand on the same riff, which goes on from the first bar to the last.
# Writes a file for the game's own sound driver: python3 knockout.py knockout.smps
import sys
import songkit
from songkit import *

s = Song(9, 120)

# ----- The instruments: measured against the original's, and the closest ones that the game has
LEAD = s.voice(0xe7f69, 0, True)                    # A clean saw that holds its notes, for the original's tune
WIRE = s.voice(0xedc43, 0, True); songkit.UP[WIRE] = -12     # THE guitar, measured against the original's solo
FUZZ = s.voice(0xe8a81, 0)                         # What the original's guitar does, an octave above the bass
BASS = s.voice(SHARED, 0x15)
BRASS = s.voice(SHARED, 0x0a, True)
HORNS, LAUGH = s.voice(0x0ef7c6, 6, True), s.voice(CARNIVAL, 0, True)     # Those two are Wawario's: his horns, and the fair's lead that laughs about them

# ----- "Knock You Down !!": the riff that everything stands on
FLOOR = {0: '0F1,1 1F1,1 2F2,1 3F1,1 4F2,2 5Eb2,0.5 6F1,1 7F1,1', 1: '0G#2,1 1F1,1 2F1,1 3Bb2,1 4F1,1 5F1,1 6F2,2 7Eb2,0.5'}
RIFF = {0: '0F3,0.75 1F3,0.75 2F4,1 3F3,0.75 4F4,2 5Eb4,0.5 6F3,0.75 7F3,0.75', 1: '0G#4,1 1F3,0.75 2F3,0.75 3Bb4,1 4F3,0.75 5F3,0.75 6F4,2 7Eb4,0.5'}
# Its chords, two at a time
CHORDS = {0: '0G#4,5.5 0C5,5.5 7Bb4,7 7D5,7', 2: '0C5,5 0Eb5,5 7D5,2 7F5,2', 3: '1C5,1 1Eb5,1 2Bb4,1 2D5,1 3F4,1 3Bb4,1 5Bb4,1 5D5,1 6G#4,1 6C5,1 7F4,1 7Bb4,1'}
END = {0: '0G#3,5 0C#4,5 7C#4,7 7F4,7', 2: '0G#4,5 0C5,5', 3: '0F4,1 0G#4,1 1C#4,1 1F4,1 2Eb4,1 2F#4,1 3B3,1 3Eb4,1 4Bb3,2 4F4,2 6Bb3,2 6C#4,2'}
def chords(start, part, vol, low=3):
    for k, text in part.items():
        pairs = {}
        for a, n, l in notes(text): pairs.setdefault(a, []).append((n, l))
        for a, two in pairs.items():
            two.sort(); s.fm(5, start + k, a, two[-1][1] * .92, two[-1][0], BRASS, vol, 1)
            if low == 3: s.fm(3, start + k, a, two[0][1] * .92, two[0][0], BRASS, vol + 1, -1)
            else: s.psg(low, start + k, a, two[0][1] * .92, two[0][0], 3, 3)

# Its tunes
TUNE = {0: '1F4,1 2Eb4,1 3F4,1 4G#4,1 5F4,1 6Eb4,1 7F4,1', 1: '0D5,6', 2: '1F5,1 2Eb5,1 3D5,1 4G#4,1 5Bb4,1 6C5,1 7Eb5,1', 3: '0D5,2 2F4,1 3Bb4,1 4F4,1 5D5,2 7C5,2', 4: '1Bb4,1 2F5,2 4Bb4,1 5G#4,1 6Bb4,1 7D5,1', 5: '0G#4,1 1G4,1 2G#4,1 3D5,1 4G4,1 5F4,1 6G4,1 7G5,0.5 7F5,2', 6: '1F5,1 2C5,1 3Bb4,2 5Eb5,1 6Bb4,1 7G#4,1', 7: '0G4,1 1G#4,1 2Bb4,1 3Eb5,1 4Bb4,1 5G#4,1 6G4,1 7G#4,3', 8: '2G#4,2 7Bb4,3', 9: '2Bb4,2', 10: '0Eb5,2 1F4,1 3D5,2 4E4,1 6Bb4,1 7G#4,1', 11: '0G4,1 1G#4,1 2Bb4,1 3Eb5,1 4Bb4,1 5G#4,1 6G4,1 7F4,1', 12: '0F4,6'}
AGAIN = {0: '0Eb5,2 1F4,1 3D5,2 4E4,1 6Bb4,1 7G#4,1', 1: '0G4,1 1G#4,1 2Bb4,1 3Eb5,1 4Bb4,1 5G#4,1 6G4,1 7F4,1', 2: '0F4,6', 3: '1F4,1 2Eb4,1 3F4,1 4G#4,1 5F4,1 6Eb4,1 7F4,1', 4: '0Eb5,2 1F4,1 3D5,2 4E4,1 6Bb4,1 7G#4,1', 5: '0G4,1 1G#4,1 2Bb4,1 3Eb5,1 4Bb4,1 5G#4,1 6G4,1 7F4,1', 6: '0F4,6'}
ROUND3 = {0: '0G#4,2 2G#4,2 7Bb4,3', 1: '2Bb4,2', 2: '0Eb5,2 1F4,1 3D5,2 4E4,1 6Bb4,1 7G#4,1', 3: '0G4,1 1G#4,1 2Bb4,1 3Eb5,1 4Bb4,1 5G#4,1 6G4,1 7F4,1', 4: '0G#4,2 2G#4,2 7Bb4,3', 5: '2Bb4,2', 6: '0Eb5,2 1F4,1 3D5,2 4E4,1 6Bb4,1 7G#4,1', 7: '0G4,1 1G#4,1 2Bb4,1 3Eb5,1 4Bb4,1 5G#4,1 6G4,1 7F4,1', 8: '0F4,6'}
WILD = {0: '1G#5,0.12 1.5G#5,0.12 2G#5,1 4F5,1 6Eb5,1 7F5,1', 1: '0G#5,1 3F5,0.25 3G5,0.25 3.25F5,0.25 4F#5,0.25 4.5E5,0.25 5F#5,0.25 5.25E5,0.25 5.5F#5,0.25 5.75E5,0.25 6Eb5,1 7F5,1', 2: '1G#5,0.12 1.5G#5,0.12 2G#5,1 4F5,1 6G5,1 7G#5,1', 3: '0Bb5,1 0.5D6,0.5 1Eb6,1 1.5G#5,0.5 2G#5,1 3G5,1 4Bb5,1 4.5D6,0.5 5Eb6,1 5.5G#5,0.5 6G#5,1 7G5,1', 4: '0G#5,8 2F5,2 6Eb6,1', 5: '1G#6,0.5 2G#6,0.12 2.25G6,0.12 2.5F#6,0.12 2.75F6,0.12 3Eb6,0.25 4C6,0.25 5Eb6,0.25 7G5,1', 6: '1G#5,1 2Bb5,1 3G6,0.5 3C6,4 5G#6,0.5 5.5F#6,0.5 6G#6,0.5 6.5F#6,0.5', 7: '1G5,1 2Bb5,1 3G#5,1 4G5,1 5G#5,9 5.5F5,0.5 6.5Eb5,0.5 7.5F5,0.5', 8: '1F5,5'}
SHOUT = {0: '3F5,1 5F5,1 6Eb5,1 7F5,1'}
CHIRP = {0: '3G#5,1 5F5,0.25 5G5,0.25 5.25F5,0.25 6F#5,0.25 6.5E5,0.25 7F#5,0.25 7.25E5,0.25 7.5F#5,0.25 7.75E5,0.25'}
RUN = {0: '0F5,0.5 0.5G#5,0.5 1C6,1 2G6,0.5 2.5Eb6,0.5 3C6,1 4F5,0.5 4.5G5,0.5 5B5,1 6F6,0.5 6.5C#6,0.5 7Bb5,1', 1: '0Eb5,0.5 0.5G5,0.5 1A5,1 2Eb6,0.5 2.5Bb5,0.5 3G#5,1 4Eb5,0.5 4.5F5,0.5 5G5,1 6C#6,0.5 6.5A5,0.5 7G5,1', 2: '0C6,1 0.5A6,0.5 1C6,1 2C#6,0.5 2.5B5,3.5', 3: '0C6,1 1Bb5,1 2C6,1 3G6,1 4C6,1 5Bb5,1 6C6,1 7G6,1', 4: '0C6,1 0.5A6,0.5 1C6,1 2C#6,0.5 2.5B5,3.5', 5: '0G6,8 0.5F5,1.5 4C#6,1 6F5,1', 6: '0C6,8 0.5F5,1.5 4B5,1 6F5,1', 7: '0Bb5,1 1G#5,1 2G5,1 3G#5,1 5C#6,2 7C6,1'}
LAST = {0: '0C5,10', 1: '4C5,1 5B4,1 6Bb4,1 7G#4,1', 2: '0Bb4,2 2G#4,1 3Bb4,1 4C5,1 4B4,4', 4: '1G#5,1 2G5,1 3Eb5,1 4C5,1 5Bb4,1 6G#4,1 7G#5,2', 5: '1G5,1 2Eb5,1 3C5,1 4Bb4,1 5G#4,1 6G4,1 7F4,1', 6: '0F4,1 1Bb4,1 2Eb5,1 3F4,1 4Bb4,1 5D5,1 6F4,1 7F4,1', 7: '0F4,1 1Bb4,1 2Eb5,1 3F4,1 4Bb4,1 5D5,1 6F5,1 7Bb5,1', 8: '0C6,3 3Bb5,3 6G#5,3', 9: '1F5,3 4Eb5,2 6F5,2', 10: '0G#5,3 3G5,3 6Eb5,2', 11: '0G#5,1 1F5,1 2F5,2 4Eb5,2 6Eb4,2'}
# A tune, and right behind it the same once more from a square, which makes it wider
def tune(start, part, ins, vol, square=5):
    s.play(2, start, part, ins, vol)
    for k, text in part.items():
        for a, n, l in notes(text): s.psg(1, start + k, a + .12, l * .9, n, 3, square)
# The guitar. Long notes get bent up into, and a second one a moment later makes a wall of it. What it holds while it runs on above goes to a square
def guitar(start, part, vol, second=3, far=3):
    line = sorted((k * 8 + a, n, l) for k, text in part.items() for a, n, l in notes(text))
    for i, (a, n, l) in enumerate(line):
        after = [x for x in line[i + 1:] if x[0] > a + .01]
        held = bool(after) and l >= 1.5 and after[0][0] < a + l - .3
        gap = after[0][0] - a if after else 9
        b, e = start + int((a + .001) // 8), max((a + .001) % 8 - .001, 0)
        long = min(gap, l) * .93 if held else min(max(l, gap * .8 if l < .2 else 0), gap) * .93
        if held: s.psg(1, b, e, l * .95, n, 3, 3)
        by = 2 if long >= 1.7 else 1 if long >= .9 and i % 2 == 0 else 0
        s.bend(2, b, e, long, n, WIRE, vol, 0, by)
        if second: s.bend(second, b, e + .5, min(long, max(gap - .05, .2)), n, WIRE, vol + far, -1, by)
# ----- Wawario's song, in F. Both songs go round the same two notes, F and Ab and back: "F Eb F Ab F Eb F" there, "F F F F Ab F" here.
# So they're the two halves of one sentence here: his knocks begin it, the original's turn ends it
KNOCK = '0F4,.7 1F4,.7 2F4,.7 3F4,.7 4G#4,.95 5F4,.9 6Eb4,.9 7F4,.9'
HIS = {0: KNOCK, 1: '0F4,.8 1F4,.45 1.5F4,.9 3F4,.45 3.5F4,.45 4G#4,.95 5F4,1.2 7G#4,.9', 2: '0G4,.8 1G4,.8 2G4,.8 3G4,.8 4G4,.9 5F4,.9 6G4,.9 7G#4,.95', 3: '0F4,2.8',
       4: '0F4,.8 2F4,1.4 4F4,.8 5F4,.8 6F4,.8 7F4,.8', 5: '0F4,.45 .5F4,.45 1F4,.45 1.5F4,.45 2F4,.8 3F4,1.4 5F4,.8 6G#4,.8 7Bb4,.9', 6: '0G#4,.95 1G#4,.8 2Bb4,.8 3C5,1.9 5C#5,1.9 7C5,.9', 7: '0Bb4,.45 .5C5,.45 1Bb4,.9 2G4,.9 3E4,.9 4C5,2.8'}
# What the original's tune does against it: it holds where he moves, and moves where he holds. In the last two bars they climb together
WITH = {1: '0D5,5.8', 2: '1F5,.9 2Eb5,.9 3D5,.9 4G4,.9 5Bb4,.9 6C5,.9 7Eb5,.9', 3: '0C5,1.9 2F4,.9 3Bb4,.9 4F4,.9 5D5,1.9 7C5,.9',
        4: '1F5,.9 2Eb5,.9 3F5,.9 4G#5,.9 5F5,.9 6Eb5,.9 7F5,.9', 5: '0D6,4.8 5C6,.9 6Bb5,.9 7G#5,.9', 6: '0F5,.95 1F5,.8 2F5,.8 3G#5,1.9 5Bb5,1.9 7G#5,.9', 7: '0G5,.45 .5G#5,.45 1G5,.9 2E5,.9 3C5,.9 4G5,2.8'}
PATH = ('F', 'Bb', 'Cm', 'F', 'F', 'Bb', 'Bbm', 'C')            # The same floor as ever. Only for two turns it leaves the house
ROOT = {'F': 0, 'Bb': None, 'Cm': -5, 'Bbm': 5, 'C': -5}
STABS = {'F': ('G#3', 'C4'), 'Bb': ('Bb3', 'D4'), 'Cm': ('Bb3', 'Eb4'), 'Bbm': ('Bb3', 'F4'), 'C': ('Bb3', 'E4')}
HIS_BARS = {24 + k: PATH[k] for k in range(16) if k < 8} | {32 + k: PATH[k] for k in range(8)} | {88 + k: PATH[k] for k in range(8)} | {96 + k: PATH[k] for k in range(8)}
for b in range(120):
    by = ROOT[HIS_BARS[b]] if b in HIS_BARS else None
    k = 0 if by else b % 2
    s.play(1, b, {0: FLOOR[k]}, BASS, 1, 0, by or 0, .9); s.play(4, b, {0: RIFF[k]}, FUZZ, 3, 0, by or 0, .9)

def horns(b, text, vol, shadow=3):
    s.play(2, b, {0: text}, HORNS, max(vol - 5, -4))
    if shadow: [s.psg(2, b, a + .12, l * .9, n, 3, shadow) for a, n, l in notes(text)]
def second(b, text, vol, ins=None, pan=-1, up=0, ch=3):
    for a, n, l in notes(text): s.bend(ch, b, a, l, n + up, WIRE if ins is None else ins, vol, pan, 2 if l >= 1.7 and ins is None else 0)
def stabs(b, name, vol):
    low, high = STABS[name]
    for a, l in ((0, 1.3), (3, 1.3), (6, 1.5)): s.fm(5, b, a, l, p(high), BRASS, vol, 1); s.psg(1, b, a, l, p(low), 3, 4)
# The chords of the original, but in the rhythm of his knocks
def knocks(b, vol, *rest):
    for a, n, l in ((0, 'F3', .6), (1, 'F3', .6), (2, 'F3', .6), (3, 'F3', .6), (4, 'G#3', .9), (5, 'F3', 1.9)): s.fm(5, b, a, l, p(n), BRASS, vol - 1, 1)
# ----- The fight
# 0: The ring. The original's big chords, and already the second time they come in the rhythm of his knocks
chords(0, CHORDS, 2)
# The same two chords, same height, nothing added: one bar in his rhythm, one bar that rings out
def ring(b, low, high, upper, vol):
    for a, k, l in ((0, 0, .55), (1, 0, .55), (2, 0, .55), (3, 0, .55), (4, 1, .9), (5, 0, 2.7)):
        s.fm(5, b, a, l, p(upper if k else high), BRASS, vol, 1); s.fm(3, b, a, l, p(low), BRASS, vol + 1, -1)
ring(4, 'G#4', 'C5', 'Eb5', 2); chords(5, {0: '0Bb4,7.4 0D5,7.4'}, 2); ring(6, 'C5', 'Eb5', 'F5', 2); chords(7, {0: '0Bb4,5.6 0D5,5.6'}, 2)
# 8: The original's tune. Behind it, every fourth bar, the brass knocks
tune(8, TUNE, LEAD, 1)
for b in (8, 12, 16): chords(b, {0: CHORDS[0], 2: '0C5,5.5 0Eb5,5.5'}, 7)
for b in (11, 15, 19): knocks(b, 6, 2, 'D4 F4 D4', 'Bb3 D4 Bb3')
# 20: It comes to rest on F, and from that very note the horns set off: his knocks, the tune's own turn behind them
chords(20, {0: CHORDS[0], 2: '0C5,5.5 0Eb5,5.5'}, 7, 3)
horns(21, KNOCK, 3, 5); s.play(2, 22, {0: '0C4,2.8 3F4,.9 4F4,.9 5G#4,.9 6F4,.9 7G#4,.9'}, HORNS, -3)
horns(23, '0Bb4,1.9 2G#4,.9 3Bb4,.9 4C5,.9 5Bb4,.9 6C5,.9 7Eb5,.9', 2, 4); knocks(23, 6, 1, 'D4 F4 D4', 'Bb3 D4 Bb3')
# 24: So his song isn't a new song now, it's how the sentence goes on. The guitar has the original's tune against it, from the start
for k in range(8): horns(24 + k, HIS[k], 1); stabs(24 + k, PATH[k], 7)
for k in WITH: second(24 + k, WITH[k], 2)
# 32: The same once more with the roles given back and forth inside each phrase
horns(32, KNOCK, 1); tune(33, {0: '0D5,1.9 2G#4,.9 3D5,.9 4G4,.9 5F4,.9 6G4,.9 7Bb4,.9'}, LEAD, 1); horns(34, HIS[2], 1); tune(35, {0: '0C5,.9 1G#4,.9 2Bb4,.9 3Eb5,.9 4Bb4,.9 5G#4,.9 6G4,.9 7F4,.9'}, LEAD, 1)
second(32, '0F3,3.8 4G#3,.95 5F3,1.9 7G3,.9', 4, HORNS); second(33, '0Bb3,3.8 4G#3,1.9 6G3,1.9', 4, HORNS); second(34, '0G3,3.8 4Bb3,3.8', 4, HORNS); second(35, '0C4,3.8 4F4,.9 5F4,.9 6F4,.9 7F4,.9', 3, HORNS)
for k in range(4, 8): horns(32 + k, HIS[k], 0); second(32 + k, WITH[k], 1)
for k in range(8): stabs(32 + k, PATH[k], 7 if k < 4 else 5)
# 40: His last high note is the guitar's first one. The original's solo, and the brass knocks behind it
guitar(40, WILD, -1)
for b in range(40, 48):
    if b % 4 == 3: knocks(b, 6, 2, 'D4 F4 D4', 'Bb3 D4 Bb3')
    else: chords(b, {0: CHORDS[b % 4]}, 7, 2) if b % 4 in CHORDS else None
chords(48, {0: CHORDS[0], 2: '0C5,5.5 0Eb5,5.5'}, 7); knocks(51, 6, 2, 'D4 F4 D4', 'Bb3 D4 Bb3'); chords(52, {0: CHORDS[0], 2: CHORDS[2]}, 7)
tune(50, {k: t for k, t in AGAIN.items() if k < 6}, LEAD, 1)
# 56: The original's tune in full, and under it his song at half the speed, as the ground that it walks on
tune(56, TUNE, LEAD, 0)
LOW = {0: '0F3,1.8 2F3,1.8 4F3,1.8 6F3,1.8', 1: '0G#3,1.9 2F3,5.5', 2: '0F3,1.8 2F3,1.8 4F3,1.8 6F3,1.8', 3: '0G#3,1.9 2F3,3.8 6G3,.9 7G#3,.9', 4: '0G#3,1.8 2G#3,1.8 4G#3,1.8 6C4,1.8', 5: '0Bb3,3.8 4G#3,1.9 6G3,1.9', 6: '0F3,3.8 4G#3,3.8', 7: '0Bb3,3.8 4F3,3.8',
       8: '0F4,.8 1F4,.8 2F4,.8 3F4,.8 4G#4,.95 5F4,2.8', 9: '4F4,.45 4.5F4,.45 5F4,.9 6G#4,.9 7Bb4,.9', 10: '0C4,3.8 4Bb3,1.9 6G#3,1.9', 11: '0Bb3,3.8 4G#3,1.9 6Bb3,1.9', 12: '0F4,.8 1F4,.8 2F4,.8 3F4,.8 4G#4,.95 5F4,.9 6Eb4,.9 7F4,.9'}
for k, t in LOW.items(): second(56 + k, t, 1, HORNS)
for b in (56, 60, 64): chords(b, CHORDS, 7, 2)
# 69: They trade their last words faster and faster, in one line
horns(69, '0D4,1.9 2F4,.45 2.5F4,.45 3F4,.9 4G#4,.95 5F4,2.8', 1); guitar(70, {0: '0F5,.9 1Eb5,.9 2F5,.9 3G#5,.9'}, -1); s.play(2, 70, {0: '4F4,.45 4.5F4,.45 5F4,.9 6G#4,.95 7F4,.9'}, HORNS, -4)
guitar(71, {0: '0F5,.9 1Eb5,.9 2G#5,1.9 4Bb5,.45 4.5C6,.45 5Bb5,.45 5.5C6,.45 6Eb6,1.9'}, -1); chords(68, {0: CHORDS[0], 2: CHORDS[2]}, 7, 2); knocks(71, 5, 1, 'D4 F4 D4', 'Bb3 D4 Bb3')
# 72: The second solo
guitar(72, {k: t for k, t in WILD.items() if k < 8}, -1)
for b in range(72, 80):
    if b % 4 == 3: knocks(b, 6, 2, 'D4 F4 D4', 'Bb3 D4 Bb3')
    else: chords(b, {0: CHORDS[b % 4]}, 7, 2) if b % 4 in CHORDS else None
# 80: Down. Only the floor, and the sentence that both of them share, very slowly, and each time somebody else picks it up
second(80, '0F3,1.9 2F3,1.9 4F3,1.9 6F3,1.9', 3, HORNS); second(81, '0G#3,1.9 2F3,1.9 4Eb3,1.9 6F3,1.9', 3, HORNS)
tune(82, {0: '0D4,5.8 6F4,.9 7G#4,.9', 1: '0Bb4,1.9 2G#4,1.9 4F4,1.9 6Eb4,1.9'}, LEAD, 4, 7)
second(84, '0F4,1.9 2F4,1.9 4F4,1.9 6F4,1.9', 2, HORNS); second(85, '0G#4,1.9 2F4,1.9 4Eb4,1.9 6F4,1.9', 1, HORNS)
s.play(5, 84, {0: '0C4,3.8 4C4,3.8', 1: '0D4,3.8 4Bb3,3.8'}, BRASS, 5, 1)
guitar(86, {0: '0C5,1.9 2F5,.9 3G#5,.9 4Bb5,1.9 6G#5,.9 7Bb5,.9', 1: '0C6,1.9 2Bb5,.9 3C6,.9 4D6,.9 5C6,.9 6D6,.9 7E6,.9'}, 0, 0)
second(86, KNOCK, 0, HORNS); second(87, '0F4,.45 .5F4,.45 1F4,.9 2F4,.45 2.5F4,.45 3F4,.9 4G#4,.9 5G#4,.9 6Bb4,.9 7C5,.9', -1, HORNS); knocks(87, 4, 1, 'D4 F4 D4', 'Bb3 D4 Bb3'); chords(86, {0: CHORDS[2]}, 5, 1)
# 88: Both, at full size: his song with the whole brass, the original's tune on the guitar above it, and then the other way round
for k in range(8): horns(88 + k, HIS[k], 0); second(88 + k, WITH[k], 0) if k in WITH else None; stabs(88 + k, PATH[k], 5)
TOP = {0: '1F5,.9 2Eb5,.9 3F5,.9 4G#5,.9 5F5,.9 6Eb5,.9 7F5,.9', 1: '0D6,3.8 4F5,.9 5Bb5,.9 6C6,.9 7D6,.9', 2: '0Eb6,1.9 2C6,.9 3Bb5,.9 4G5,.9 5Bb5,.9 6C6,.9 7Eb6,.9', 3: '0C6,1.9 2G#5,.9 3Bb5,.9 4C6,.9 5Bb5,.9 6G#5,.9 7G5,.9',
       4: '0F5,.9 1Eb5,.9 2F5,.9 3G#5,.9 4F5,.9 5Eb5,.9 6F5,.9 7G#5,.9', 5: '0Bb5,1.9 2D6,1.9 4C6,.9 5Bb5,.9 6C6,.9 7D6,.9', 6: '0F6,1.9 2C#6,.9 3Eb6,1.9 5F6,1.9 7Eb6,.9', 7: '0C#6,.45 .5C6,.45 1Bb5,.9 2G5,.9 3E5,.9 4C6,2.8'}
guitar(96, TOP, -2, 0)
for k in range(8): second(96 + k, HIS[k], -2, HORNS, 0); [s.psg(2, 96 + k, a, l * .9, n, 3, 3) for a, n, l in notes(HIS[k])]; stabs(96 + k, PATH[k], 5)
# 104: The original's own last round, and the brass keeps knocking till the bell
tune(104, LAST, LEAD, 0, 4)
for k, text in LAST.items():
    if k < 8: second(104 + k, text, 2, None, -1, -12)
for b in (104, 108): chords(b, {0: CHORDS[0], 2: '0C5,5.5 0Eb5,5.5'}, 7, 2); knocks(b + 3, 5, 2, 'D4 F4 D4', 'Bb3 D4 Bb3')
chords(112, END, 2)
# 116: The bell. All of them, with one voice: his knocks, the original's turn, and back to the ring
for b in (116, 118): horns(b, KNOCK, 1); second(b, KNOCK, 1, None, -1, 0); knocks(b, 4, 1)
horns(117, '0D4,3.8 4F4,.9 5G#4,.9 6Bb4,.9 7B4,.9', 0); second(117, '0D5,3.8 4F4,.9 5G#4,.9 6Bb4,.9 7B4,.9', 0); knocks(117, 4, 1, 'D4 F4 D4', 'Bb3 D4 Bb3')
horns(119, '0D5,2.8', 0); second(119, '0D5,2.8', 0); knocks(119, 3, 1, 'D4 F4 D4', 'Bb3 D4 Bb3')

# ----- The drums
for b in range(120):
    roll = {7: ((4, SNARE), (5, TOM1), (5.5, TOM2), (6, TOM3), (7, TOM4)), 23: ((6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)), 31: ((6, TOM1), (7, TOM3)), 39: ((6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)), 55: ((4, SNARE), (5, TOM1), (5.5, TOM2), (6, TOM3), (7, TOM4)), 71: ((4, SNARE), (5, TOM1), (5.5, TOM2), (6, TOM3), (7, TOM4)), 79: ((6, SNARE), (7, SNARE)), 95: ((4, SNARE), (5, TOM1), (5.5, TOM2), (6, TOM3), (7, TOM4)), 103: ((6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)), 111: ((6, TOM1), (7, TOM3)), 119: ((4, SNARE), (5, SNARE), (6, TOM1), (6.5, TOM2), (7, TOM3), (7.5, TOM4))}.get(b, ())
    if b < 80 or b >= 104: hits = {0: KICK, 1: KICK, 2: SNARE, 4: KICK, 5: KICK, 6: SNARE}
    elif b < 84: hits = {0: CRASH} if b == 80 else {}
    elif b < 87: hits = {0: KICK, 4: KICK}
    elif b == 87: hits = {k / 2: SNARE for k in range(16) if k < 8 and k % 2 == 0 or k >= 8}
    elif b % 4 == 3: hits = {0: SNARE, 1: KICK, 1.5: KICK, 2: KICK, 3: SNARE, 4: KICK, 5: KICK, 6: SNARE}
    elif b % 2: hits = {0: KICK, 1: KICK, 1.5: KICK, 2: KICK, 2.5: KICK, 3: KICK, 4: SNARE, 6: KICK, 7: KICK}
    else: hits = {0: KICK, 2: KICK, 4: SNARE, 6: KICK, 7: KICK}
    if b in (0, 8, 24, 32, 40, 56, 72, 88, 96, 104, 112, 116): hits[0] = CRASH
    if roll: hits = {a: x for a, x in hits.items() if a < roll[0][0]}; hits.update(roll)
    for a, x in sorted(hits.items()): s.drum(b, a, x)
    if not 80 <= b < 84:
        for k in range(8): s.psg(3, b, k, .45, 0, 2 if k in (3, 7) else 1, 3 if k % 2 else 5)

# ----- The mix. The riff is the floor and not the star: it steps back from where the tunes are. Steps of 3/4 dB, more is quieter
MIX = {BASS: 2, FUZZ: 7, LEAD: 4, HORNS: 1, WIRE: 0, BRASS: 1, LAUGH: 2}
for ch in s.FM:
    for k, e in enumerate(s.FM[ch]):
        by = MIX.get(e[3], 0)
        bar = e[0] // s.BAR
        if ch == 3 and e[3] == WIRE and (24 <= bar < 40 or 88 <= bar < 96): by -= 4     # The guitar against his tune: below it, but one can follow it
        if ch == 2 and e[3] == HORNS and 24 <= bar < 40: by += 1
        if ch in (2, 3) and 96 <= bar < 104: by += 2                # Both at once are loud enough as they are
        if ch == 2 and bar >= 104: by -= 2
        if ch == 4 and 40 * s.BAR <= e[0] < 48 * s.BAR: by -= 1   # Under the solo there's nobody else to hold it up
        pan = e[5] if ch != 4 else (1 if (e[0] // s.BAR) % 2 else -1) if False else e[5]
        s.FM[ch][k] = e[:4] + (max(e[4] + by, 0), pan) + e[6:]
s.finish(sys.argv[1] if len(sys.argv) > 1 else 'knockout.smps')
