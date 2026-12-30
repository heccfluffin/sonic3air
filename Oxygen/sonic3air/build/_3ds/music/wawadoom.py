# Wawario in space. Nobody told him that there's no air up there, so he sings.
# It's an arrangement of the Doomsday Zone's theme, with that theme's instruments: a bass that hangs on D while the chords move above it (Bb and Eb with their big sevenths, a
# suspended A that takes its time, and the line that climbs in half steps, here inside of chords), chords that walk up step by step, and a line that falls in fifths, all of it reworked.
# From Wawario's own song (wawario.py) come his four knocks and what's odd about its chords: the minor fifth, and the sudden jumps to Bb minor and C sharp minor.
# D minor, and E minor for the last time around. 164 beats per minute.
# Writes a file for the game's own sound driver: python3 wawadoom.py wawadoom.smps
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import sys
from songkit import *
DOOM, BOSS, FINAL = 0x0edc2a, 0x0ed315, 0x0e7c61      # Where the instruments are: the Doomsday Zone's, a boss' and the last boss'
song = s = Song(11, 80)
STAB, ENGINE, SIREN, PAD, GLASS, STARS = [s.voice(DOOM, k, k in (0, 3, 5)) for k in range(6)]
HORNS, GRUNT, BRASS = s.voice(BOSS, 3, True), s.voice(BOSS, 4), s.voice(BOSS, 5, True)
SCREAM = s.voice(FINAL, 3, True)
BITE = s.voice(0x0ef7c6, 6, True)
STOMP, SLAM, WOO, GO, COMEON, HEY, BIG = 0xc3, 0xc0, 0xa9, 0xaa, 0xa5, 0xb6, 0x9f

# ----- The chords. First the low note, then three in the middle, always close to those before. Everybody below takes notes from here and from nowhere else
CH = {'Dm': 'D3 A4 F4 D4', 'Dm7': 'D3 A4 F4 C4', 'Bb': 'Bb2 Bb4 F4 D4', 'BbM': 'Bb2 A4 F4 D4', 'C': 'C3 G4 E4 C4', 'F': 'F2 A4 F4 C4', 'EbM': 'Eb3 Bb4 G4 D4', 'Eb': 'Eb3 Bb4 G4 Eb4',
      'Gm': 'G2 Bb4 G4 D4', 'Am': 'A2 A4 E4 C4', 'Asus': 'A2 A4 E4 D4', 'A': 'A2 A4 E4 C#4', 'A7': 'A2 G4 E4 C#4', 'Bbm': 'Bb2 Bb4 F4 C#4', 'C#m': 'C#3 G#4 E4 C#4', 'G': 'G2 B4 G4 D4',
      'Bb/D': 'D3 Bb4 F4 D4', 'G/D': 'D3 B4 G4 D4', 'BbM/D': 'D3 A4 F4 D4', 'Eb/D': 'D3 Bb4 G4 Eb4', 'C/D': 'D3 G4 E4 C4', 'A/D': 'D3 A4 E4 C#4'}
INTRO  = 'Dm Bb/D G/D Dm7 | Eb/D C/D Asus A'
THEME  = 'Dm7 Dm7 BbM/D C/D Dm7 F EbM Asus,A | Dm7 Dm7 BbM C Dm7 F Gm Asus,A'
WALK   = 'Gm Am Bb C Dm Eb Asus A'
CHORUS = 'Dm Bb F C Gm Dm Eb Asus,A | Dm Bb F C Gm Bbm Asus A'
BREAK  = 'Dm Am Bbm C#m Dm Eb Asus A7'
HOME   = 'Bb C Dm F Gm Eb Asus A'
PROG, SHIFT = [], []
for part, up in ((INTRO, 0), (THEME, 0), (WALK, 0), (CHORUS, 0), (BREAK, 0), (CHORUS, 2), (HOME, 0)):
    for c in part.replace('|', ' ').split(): PROG.append(c.split(',')); SHIFT.append(up)
# The very last chord of the high chorus leads back down
PROG[71] = ['A7']; SHIFT[71] = 0
assert len(PROG) == s.BARS
def at(b, a): c = PROG[b]; n = [p(x) + SHIFT[b] for x in CH[c[-1] if a >= 4 else c[0]].split()]; return n[0], n[1:]
def tones(b, a): low, c = at(b, a); return sorted(x + o for x in set(c) for o in (-12, 0, 12, 24))
def parts(b): return ((0, 4), (4, 4)) if len(PROG[b]) > 1 else ((0, 8),)

LEAD = {}
def tune(b, text, ins, vol, short=.94, second=None, louder=3):
    # The melody, and if somebody sings along: the next note of the chord that's far enough below
    for a, n, l in notes(text):
        n += SHIFT[b]
        s.fm(2, b, a, l * short, n, ins, vol)
        if second is not None:
            t = [x for x in tones(b, a) if x <= n - 3]
            s.fm(3, b, a, l * short, t[-1], second, vol + louder, 1 if b % 2 else -1)
def pad(b, ins, vol, hits=None, third=3):
    # Long chords, or the same chord in a rhythm. On both sides, and the third note softly in the middle
    for a, l in (hits or [(x, y * .97) for x, y in parts(b)]):
        c = at(b, a)[1]
        s.fm(4, b, a, l, c[0], ins, vol, -1); s.fm(5, b, a, l, c[1], ins, vol, 1); s.psg(1, b, a, l, c[2], 3, third)
def bass(b, how, vol=-2, ins=None):
    ins = ENGINE if ins is None else ins
    if how == 'long':
        for a, l in parts(b): s.fm(1, b, a, l * .95, at(b, a)[0], ins, vol)
    elif how == 'eighths':
        for a in range(8): s.fm(1, b, a, .8, at(b, a)[0], ins, vol if a % 2 == 0 else vol + 2)
    elif how == 'run':          # The engine: sixteenths, and an octave jumps out of them
        for a in range(16): s.fm(1, b, a / 2, .46, at(b, a / 2)[0] + (12 if a in (3, 6, 11, 14) else 0), ins, vol if a in (0, 3, 6, 8, 11, 14) else vol + 3)
    elif how == 'gallop':
        for a, o in ((0, 0), (1, 0), (1.5, 0), (2, 12), (3, 0), (3.5, 0), (4, 0), (5, 0), (5.5, 0), (6, 12), (7, 0), (7.5, 0)): s.fm(1, b, a, .8 if a in (0, 2, 4, 6) else .44, at(b, a)[0] + o, ins, vol if a in (0, 2, 4, 6) else vol + 2)
def stars(b, vol, order=(0, 1, 2, 3), up=12, step=.5):
    # The chord, note by note
    for k in range(int(8 / step)):
        a = k * step; c = sorted(at(b, a)[1]); c.append(c[0] + 12)
        s.psg(2, b, a, step * .85, c[order[k % len(order)]] + up, 2, vol if k % 4 == 0 else vol + 2)

# ----- Take-off (0-7). Only a bass on one note, and a chord with something in it that climbs: A, Bb, B, C. Then he knocks, once, alone
RISE = ((69, 'D5'), (70, 'D5'), (71, 'D5'), (72, 'D5'))
for b in range(8):
    if b < 6: bass(b, 'eighths', -1 if b < 4 else -2)
    pad(b, PAD, -1 if b < 4 else -2)
    if b >= 4: stars(b, 6, step=1)
tune(4, '0D5,.8 1D5,.8 2D5,.8 3D5,.8 4G5,1 5D5,2.7', BITE, -3)
tune(5, '0E5,2.8 3G5,.9 4C5,3.6', STARS, -2)
for b, n in ((6, 'A4'), (7, 'C#5')): tune(b, '0A4,.9 1D5,.9 2E5,1.8 4A5,3.6' if b == 6 else '0C#5,.8 1C#5,.8 2C#5,.8 3C#5,.8 4E5,1 5A5,2.7', STARS if b == 6 else SCREAM, -2 if b == 6 else -4)
for b in (6, 7): bass(b, 'eighths', -2)

# ----- Out there (8-23). A line falls in fifths, and lands on the chord each time. The second time the bass lets go of its D, and somebody sings along
T1 = ['0A5,1.8 2D5,.9 3G5,1.8 5C5,.9 6F5,1.8', '0E5,.9 1F5,3.7 5D5,.9 6A4,1.8', '0A5,1.8 2D5,.9 3F5,1.8 5A4,.9 6D5,1.8', '0E5,2.8 3D5,.9 4C5,1.8 6G5,1.8']
T1 += [T1[0], '0C6,2.8 3A5,.9 4F5,1.8 6A5,1.8', '0Bb5,2.8 3G5,.9 4D5,1.8 6G5,1.8', '0A5,2.8 3E5,.9 4C#5,1.8 6E5,1.8']
T2 = T1[:2] + ['0A5,1.8 2D5,.9 3F5,1.8 5Bb4,.9 6D5,1.8', '0E5,2.8 3G5,.9 4C6,1.8 6G5,1.8'] + [T1[0], T1[5], '0Bb5,.8 1Bb5,.8 2Bb5,.8 3Bb5,.8 4D6,1 5Bb5,2.7', '0A5,2.8 3D6,.9 4C#6,3.7']
for k in range(16):
    b = 8 + k
    tune(b, (T1 + T2)[k], (STARS if k != 14 else SCREAM), -3 if k != 14 else -5, second=GLASS if k >= 8 else None)
    bass(b, 'run' if k >= 8 else 'gallop')
    pad(b, PAD, -1)
    stars(b, 7 if k < 8 else 6)

# ----- The walk (24-31). A step up with each bar, and nobody plays anything else but that
W = ['0D5,1.35 1.5G5,1.35 3Bb5,.9 4G5,3.7', '0E5,1.35 1.5A5,1.35 3C6,.9 4A5,3.7', '0F5,1.35 1.5Bb5,1.35 3D6,.9 4Bb5,3.7', '0G5,1.35 1.5C6,1.35 3E6,.9 4C6,3.7',
     '0D6,.8 1D6,.8 2D6,.8 3D6,.8 4F6,1 5D6,2.7', '0Eb6,.8 1Eb6,.8 2Eb6,.8 3Eb6,.8 4G6,1 5Eb6,2.7', '0D6,5.6 6E6,1.8', '0C#6,3.7 4E5,.9 5A5,.9 6C#6,1.8']
PUSH = [(0, 1.35), (1.5, 1.35), (3, .9), (4, 1.35), (5.5, 1.35), (7, .9)]
for k in range(8):
    b = 24 + k
    tune(b, W[k], STARS if k < 4 else SCREAM, -3 if k < 4 else -5, second=HORNS if k >= 4 else GLASS)
    pad(b, STAB if k < 6 else PAD, 2 if k < 6 else -2, PUSH if k < 6 else None)
    bass(b, 'run' if k < 6 else 'eighths')
    stars(b, 6, (0, 1, 2, 3, 2, 1))

# ----- And there he is, as big as a planet (32-47, and once more a whole step higher at 56-71). His four knocks open each half
C = ['0D5,.85 1D5,.85 2D5,.85 3D5,.85 4F5,1.8 6D5,1.8', '0F5,2.8 3D5,.9 4Bb4,1.8 6D5,1.8', '0C5,.85 1C5,.85 2C5,.85 3C5,.85 4F5,1.8 6A5,1.8', '0G5,3.7 4E5,1.8 6C5,1.8',
     '0Bb5,2.8 3A5,.9 4G5,1.8 6D5,1.8', '0A5,2.8 3G5,.9 4F5,1.8 6D5,1.8', '0G5,2.8 3F5,.9 4Eb5,1.8 6G5,1.8', '0A5,3.7 4C#5,1.8 6E5,1.8',
     '0F5,.85 1F5,.85 2F5,.85 3F5,.85 4A5,1.8 6F5,1.8', '0Bb5,2.8 3A5,.9 4F5,1.8 6Bb5,1.8', '0A5,.85 1A5,.85 2A5,.85 3A5,.85 4C6,1.8 6A5,1.8', '0G5,2.8 3A5,.9 4C6,1.8 6G5,1.8',
     '0Bb5,2.8 3C6,.9 4D6,1.8 6Bb5,1.8', '0C#6,2.8 3Bb5,.9 4F5,1.8 6Bb5,1.8', '0A5,1.8 2D6,3.7 6E6,1.8', '0C#6,.85 1C#6,.85 2C#6,.85 3C#6,.85 4E6,1 5C#6,2.7']
BEAT = [(0, 2.8), (3, .9), (4, 2.8), (7, .9)]
for start in (32, 56):
    last = start == 56
    for k in range(16):
        b = start + k
        text = C[k] if not (last and k == 15) else '0E5,.85 1E5,.85 2E5,.85 3E5,.85 4G5,1 5C#6,2.7'
        tune(b, text, BRASS, -8 if last else -7, .96, second=BITE if last or k < 8 else HORNS, louder=2 if last else 3 if k >= 8 else 4)
        pad(b, PAD if not last else HORNS, -3 if not last else -4, BEAT if len(PROG[b]) == 1 else None, 2)
        bass(b, 'run' if last or k >= 8 else 'gallop', -3)
        stars(b, 5 if last else 6, (0, 1, 2, 3, 2, 1) if last else (0, 2, 1, 3))

# ----- He gets lost (48-55). Half as fast, and the chords jump to where his own song goes. He asks each of them whether they're home
ASK = '0{0},.85 1{0},.85 2{0},.85 3{0},.85 4{1},1.8 6{0},1.8'
Q = [('D5', 'F5'), ('E5', 'A5'), ('F5', 'Bb5'), ('G#5', 'C#6')]
for k in range(8):
    b = 48 + k
    if k < 4: tune(b, ASK.format(*Q[k]), GLASS if k < 2 else STARS, -4)
    else: tune(b, ('0A5,1.8 2D5,.9 3F5,1.8 5D5,.9 6A4,1.8', '0Bb5,1.8 2Eb5,.9 3G5,1.8 5Eb5,.9 6Bb4,1.8', '0D5,.9 1E5,.9 2A5,.9 3D6,4.7', '0C#6,.8 1C#6,.8 2C#6,.8 3C#6,.8 4E6,1 5C#6,2.7')[k - 4], STARS if k < 7 else SCREAM, -3 if k < 7 else -5, second=GLASS if k in (4, 5) else HORNS if k == 7 else None)
    pad(b, PAD, -2)
    bass(b, 'long' if k < 4 else 'eighths', -3)
    stars(b, 6, step=1 if k < 4 else .5)

# ----- And the way home (72-79)
H = ['0D6,2.8 3Bb5,.9 4F5,1.8 6Bb5,1.8', '0C6,2.8 3G5,.9 4E5,1.8 6G5,1.8', '0A5,1.8 2D5,.9 3F5,1.8 5D5,.9 6A5,1.8', '0C6,2.8 3A5,.9 4F5,3.7', '0Bb5,.85 1Bb5,.85 2Bb5,.85 3Bb5,.85 4D6,1 5Bb5,2.7', '0Bb5,.85 1Bb5,.85 2Bb5,.85 3Bb5,.85 4Eb6,1 5Bb5,2.7', '0A5,3.7 4E5,1.8 6D5,1.8', '0C#5,7.4']
for k in range(8):
    b = 72 + k
    tune(b, H[k], STARS if k not in (4, 5) else SCREAM, -3 if k not in (4, 5) else -5, second=GLASS if k < 4 else HORNS if k < 6 else None)
    pad(b, PAD, -2 if k < 6 else -1, BEAT if k < 6 else None)
    bass(b, 'run' if k < 6 else 'eighths' if k == 6 else 'long')
    if k < 7: stars(b, 6 if k < 6 else 7, step=.5 if k < 6 else 1)

# ----- Where nobody sings along, the tune comes back softly from the other side, but never into the next chord
busy = {t // s.BAR for t, *_ in s.FM[3]}
for t, l, n, ins, vol, pan, x in sorted(s.FM[2]):
    b = t // s.BAR
    if b in busy: continue
    half = 4 if len(PROG[b]) > 1 else 8; edge = b * s.BAR + ((t % s.BAR) // (half * s.E8) + 1) * half * s.E8
    if edge - t - 17 > 6: s.FM[3].append((t + 17, min(l, edge - t - 17), n, ins, vol + 10, 1 if b % 2 else -1, 0))

# ----- Drums
def beat(b, kind):
    if kind == 'half': return [(0, STOMP), (4, BIG), (7, KICK)]
    if kind == 'rock': return [(0, STOMP), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE), (7, KICK)]
    if kind == 'fast': return [(0, STOMP), (1, SNARE), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, KICK), (6.5, KICK), (7, SNARE)]
    if kind == 'big': return [(0, STOMP), (1, KICK), (2, BIG), (3, KICK), (3.5, KICK), (5, KICK), (6, BIG), (7, KICK)]
KNOCK = [(0, BIG), (1, BIG), (2, BIG), (3, BIG), (4, SLAM)]
FILL = [(5, SNARE), (5.5, SNARE), (6, TOM1), (6.5, TOM2), (7, TOM3), (7.5, TOM3)]
for b in range(s.BARS):
    if b < 4: hits = [(0, SLAM)] if b == 0 else [(0, KICK), (4, KICK)] if b < 3 else [(0, KICK), (4, KICK), (6, TOM1), (7, TOM2)]
    elif b in (4,): hits = KNOCK
    elif b < 7: hits = beat(b, 'half') if b == 5 else [(0, KICK), (2, KICK), (4, KICK), (5, KICK), (6, KICK), (7, KICK)]
    elif b in (7, 28, 29, 31, 55, 71, 76, 77): hits = KNOCK + FILL if b in (7, 31, 55, 71) else KNOCK + [(6, KICK), (7, SNARE)]
    elif b < 16: hits = beat(b, 'rock')
    elif b < 24: hits = beat(b, 'fast')
    elif b < 32: hits = beat(b, 'rock') if b < 30 else [(k / 2, SNARE if k % 2 else KICK) for k in range(16)]
    elif b < 48 or 56 <= b < 72: hits = beat(b, 'big')
    elif b < 52: hits = beat(b, 'half')
    elif b < 56: hits = beat(b, 'rock')
    elif b < 78: hits = beat(b, 'fast')
    else: hits = [(0, STOMP), (4, KICK)] if b == 78 else [(0, KICK), (4, TOM1), (5, TOM2), (6, TOM3), (7, TOM3)]
    if b in (8, 16, 24, 32, 40, 48, 56, 64, 72): hits[0] = (0, SLAM)
    if b in (15, 23, 39, 47, 63): hits = [h for h in hits if h[0] < 5] + FILL
    if b in (31, 55): hits = [h for h in hits if h[0] < 7] + [(7, HEY if b == 31 else GO)]
    done = {}
    for a, n in hits: done.setdefault(a, n)
    for a, n in sorted(done.items()): s.drum(b, a, n)
    if b >= 8 and b not in (79,):
        fast = not 48 <= b < 52
        for a in range(16 if fast else 8): s.psg(3, b, a / 2 if fast else a, .45, 0, 2 if a % 8 == 4 else 1, 2 if a % 4 == 0 else 5 if a % 2 == 0 else 8)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + 5, pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
if __name__ == '__main__': s.finish(sys.argv[1])
