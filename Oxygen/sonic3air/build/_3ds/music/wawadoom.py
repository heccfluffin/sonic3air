# Wawario in space. Nobody told him that there's no air up there, so he sings.
# It's an arrangement of the Doomsday Zone's theme, on that theme's own groove and with its instruments: drums like a train that never stops, a bass that hammers one note while
# a line climbs up through it, a tune that falls in fifths, big chords that go up half a step every half bar, and a trill before it all starts over; all of it reworked.
# From Wawario's own song (wawario.py) come his four knocks, his tune, and what's odd about its chords: the minor fifth and the jump to Bb minor. D minor, 150 beats per minute.
# Writes a file for the game's own sound driver: python3 wawadoom.py wawadoom.smps
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import sys
from songkit import *
DOOM, BOSS, FINAL = 0x0edc2a, 0x0ed315, 0x0e7c61      # Where the instruments are: the Doomsday Zone's, a boss' and the last boss'
song = s = Song(12, 80)
STAB, ENGINE, SIREN, PAD, GLASS, STARS = [s.voice(DOOM, k, k in (0, 3, 5)) for k in range(6)]
HORNS, GRUNT, BRASS = s.voice(BOSS, 3, True), s.voice(BOSS, 4), s.voice(BOSS, 5, True)
SCREAM = s.voice(FINAL, 3, True)
BITE = s.voice(0x0ef7c6, 6, True)
STOMP, SLAM, WOO, GO, COMEON, HEY, BIG = 0xc3, 0xc0, 0xa9, 0xaa, 0xa5, 0xb6, 0x9f

# ----- The chords: the low note, then three in the middle, always close to those before. Two in a bar with a comma. Everybody takes notes from here, only the engine's climb may pass between them
CH = {'Dm': 'D3 A4 F4 D4', 'Dm7': 'D3 A4 F4 C4', 'Bb': 'Bb2 Bb4 F4 D4', 'B': 'B2 B4 F#4 D#4', 'C': 'C3 G4 E4 C4', 'C#': 'C#3 G#4 F4 C#4', 'D': 'D3 A4 F#4 D4', 'E': 'E3 B4 G#4 E4', 'F': 'F2 A4 F4 C4',
      'EbM': 'Eb3 Bb4 G4 D4', 'Eb': 'Eb3 Bb4 G4 Eb4', 'Gm': 'G2 Bb4 G4 D4', 'Asus': 'A2 A4 E4 D4', 'A': 'A2 A4 E4 C#4', 'A7': 'A2 G4 E4 C#4', 'Bbm': 'Bb2 Bb4 F4 C#4', 'Am/C': 'C3 A4 E4 C4', 'G/B': 'B2 B4 G4 D4',
      'A/C#': 'C#3 A4 E4 C#4', 'Fm7': 'F3 G#4 F4 Eb4', 'Db': 'C#3 G#4 F4 C#4', 'Gb': 'F#3 Bb4 F#4 C#4', 'Bb7': 'Bb2 G#4 F4 D4'}
INTRO  = 'Am/C,G/B Bb,A Am/C,G/B Bb,A Eb,Dm A/C# Bb A'
ALONE  = 'Dm7 Dm7 Dm7 Dm7 Dm7 Dm7 Dm7 Dm7'
THEME  = 'Dm7 Dm7 Dm7 Dm7 EbM EbM Dm7 Dm7 | Dm7 Dm7 Dm7 Dm7 EbM EbM Gm Asus,A'
RISE   = 'Bb,B C,C# D,Eb E,A Asus A Asus A7'
CHORUS = 'Dm Bb F C Gm Dm Eb Asus,A | Dm Bb F C Gm Bbm Asus A'
HIGH   = 'Fm7 Fm7 Gb Fm7 Fm7 Gb Bb7 A7'
PROG, SHIFT = [], []
for part, up in ((INTRO, 0), (ALONE, 0), (THEME, 0), (RISE, 0), (CHORUS, 0), (HIGH, 0), (CHORUS, 2)):
    for c in part.replace('|', ' ').split(): PROG.append(c.split(',')); SHIFT.append(up)
PROG[79] = ['A7']; SHIFT[79] = 0          # The way back to the start
assert len(PROG) == s.BARS, len(PROG)
def at(b, a): c = PROG[b]; n = [p(x) + SHIFT[b] for x in CH[c[-1] if a >= 4 else c[0]].split()]; return n[0], n[1:]
def tones(b, a): low, c = at(b, a); return sorted(x + o for x in set(c) for o in (-12, 0, 12, 24))
def parts(b): return ((0, 4), (4, 4)) if len(PROG[b]) > 1 else ((0, 8),)
def minor(b, a): low, c = at(b, a); return any((n - low) % 12 == 3 for n in c)

def tune(b, text, ins, vol, short=.94, second=None, louder=3):
    # The melody, and if somebody sings along: the next note of the chord that's far enough below
    for a, n, l in notes(text):
        n += SHIFT[b]
        s.fm(2, b, a, l * short, n, ins, vol)
        if second is not None:
            t = [x for x in tones(b, a) if x <= n - 3]
            s.fm(3, b, a, l * short, t[-1], second, vol + louder, 1 if b % 2 else -1)
def pad(b, ins, vol, hits=None, third=3):
    for a, l in (hits or [(x, y * .97) for x, y in parts(b)]):
        c = at(b, a)[1]
        s.fm(4, b, a, l, c[0], ins, vol, -1); s.fm(5, b, a, l, c[1], ins, vol, 1); s.psg(1, b, a, l, c[2], 3, third)

# ----- The engine: sixteenths on one note, and every fourth one climbs, over two bars, and starts over. Under a chord that stays for one bar, it only takes that chord's notes
CLIMB = {True: ((12, 3, 5, 6), (7, 8, 9, 10, 11)), False: ((12, 2, 4, 5), (7, 9, 11, 12, 14))}
def engine(b, second, vol=-2, free=True):
    for k in range(16):
        low, c = at(b, k / 2)
        n = low
        if free and (k % 4 == 0 or (second and k == 14)): n = low + CLIMB[minor(b, 0)][1 if second else 0][k // 4 if k != 14 else 4]
        elif not free and k % 4 == 0: n = low + 12 if k % 8 == 0 else low + 7
        elif not free and k == 14: n = low + 12
        if low >= p('G2') and low < p('C3') and n == low and not free: n = low
        s.fm(1, b, k / 2, .46, n, ENGINE, vol if k % 4 == 0 or n != low else vol + 3)
def siren(b, a, start, steps, up=1, ch=2, vol=0):
    # Half steps, three to an eighth, as if something were falling out of the sky
    for k in range(steps): s.FM[ch].append((b * s.BAR + round(a * s.E8) + k * 4, 4, p(start) + k * up, SIREN, vol + 4, 0, 0))
def trill(b, a, l, n, ch=2, vol=1):
    for k in range(int(l * 3)): s.FM[ch].append((b * s.BAR + round(a * s.E8) + k * 4, 4, p(n) - (k % 2), SIREN, vol + 4, 0, 0))
def stars(b, vol, order=(0, 1, 2, 3), up=12):
    for k in range(16):
        c = sorted(at(b, k / 2)[1]); c.append(c[0] + 12)
        s.psg(2, b, k / 2, .42, c[order[k % len(order)]] + up, 2, vol if k % 4 == 0 else vol + 2)

# ----- Take-off (0-7). The bass walks down, one siren at a time answers, and then somebody knocks from outside
for b in range(8):
    hits = [(0, 1.8), (2, 2.8), (5, .9), (6, .9), (7, .9)] if b < 4 else [(0, 2.8), (3, .9), (4, 2.8), (7, .9)] if b < 7 else [(0, .85), (1, .85), (2, .85), (3, .85), (4, 3.8)]
    pad(b, PAD if b < 4 else HORNS, -2 if b < 4 else -3, hits)
    for a, l in hits: s.fm(1, b, a, l * .95, at(b, a)[0], ENGINE, -3)
siren(0, 5, 'C#5', 9); siren(1, 5, 'E5', 9); siren(2, 5, 'C#6', 9, -1); siren(3, 5, 'A5', 9, 1)
for b, text, ins in ((4, '0G5,.9 1Bb5,.9 2D6,.9 3Bb5,.9 4A5,.9 5F5,.9 6D5,1.8', STARS), (5, '0E5,.9 1A5,.9 2C#6,.9 3A5,.9 4E6,3.7', STARS), (6, '0D6,1.8 2Bb5,.9 3F5,1.8 5Bb5,2.8', STARS), (7, '0A5,.85 1A5,.85 2A5,.85 3A5,.85 4C#6,1 5A5,2.7', SCREAM)):
    tune(b, text, ins, -3 if b < 7 else -5, second=GLASS if b < 7 else BITE)

# ----- The engine runs (8-15): first alone, then he knocks on the window, then the trill
for k in range(8):
    b = 8 + k; engine(b, k % 2 == 1); pad(b, PAD, 1 if k < 4 else 0); stars(b, 9 if k < 4 else 7)
tune(10, '0D5,.85 1D5,.85 2D5,.85 3D5,.85 4F5,1 5D5,2.7', BITE, -4)
tune(12, '0D5,.85 1D5,.85 2D5,.85 3D5,.85 4F5,1 5D5,1.8 7A5,.9', BITE, -4, second=GRUNT)
trill(13, 0, 8, 'Bb5'); trill(14, 0, 8, 'Bb5'); trill(15, 0, 4, 'Bb5'); siren(15, 4, 'A5', 12, -1)

# ----- Out there (16-31). It falls in fifths, off the beat, and hangs on to the last one
A1, A2 = '0A5,.9 1D5,.9 2G5,1.8 4C5,.9 5F5,2.8', '2E5,.9 3F5,1.3 4.5C6,1.35 6A5,1.8'
T = [A1, A2, A1, '2E5,.9 3F5,.9 4A5,.9 5D6,2.8',
     '0Bb5,.9 1Eb5,.9 2G5,1.8 4D5,.9 5Bb5,2.8', '0D6,1.8 2Bb5,.9 3G5,1.8 5F5,.9 6G5,1.8', '0A5,.85 1A5,.85 2A5,.85 3A5,.85 4C6,1 5A5,2.7', '2F5,.9 3D5,.9 4A4,.9 5D5,.9 6F5,1.8']
T += [A1, A2, A1, '2E5,.9 3F5,.9 4C6,.9 5D6,2.8',
      T[4], '0D6,1.8 2Bb5,.9 3G5,.9 4Bb5,.9 5Eb6,2.8', '0D6,.85 1D6,.85 2D6,.85 3D6,.85 4G6,1 5D6,2.7', '0D6,2.8 3E6,.9 4C#6,3.7']
for k in range(16):
    b = 16 + k; knocks = k in (6, 14)
    tune(b, T[k], SCREAM if knocks else STARS, -5 if knocks else -4, second=HORNS if knocks else GLASS if k >= 8 else None)
    engine(b, k % 2 == 1, free=k < 14); pad(b, PAD, -1); stars(b, 7 if k < 8 else 6)

# ----- Up (32-39): half a step each half bar, with everything they've got. It stops on A, and he's standing there
R = ['0F5,.9 1Bb5,.45 1.5D6,.45 2Bb5,1.8 4F#5,.9 5B5,.45 5.5D#6,.45 6B5,1.8', '0G5,.9 1C6,.45 1.5E6,.45 2C6,1.8 4G#5,.9 5C#6,.45 5.5F6,.45 6C#6,1.8', '0A5,.9 1D6,.45 1.5F#6,.45 2D6,1.8 4Bb5,.9 5Eb6,.45 5.5G6,.45 6Eb6,1.8', '0B5,.9 1E6,.45 1.5G#6,.45 2E6,1.8 4C#6,.9 5E6,2.8']
for k in range(8):
    b = 32 + k
    if k < 4:
        tune(b, R[k], STARS, -4, second=GLASS); pad(b, STAB, 1, [(0, .9), (1, .45), (1.5, .45), (2, 1.8), (4, .9), (5, .45), (5.5, .45), (6, 1.8)])
    else:
        pad(b, HORNS, -3, [(0, 1.8), (2, 1.8), (4, .9), (5, .9), (6, 1.8)] if k in (4, 6) else [(0, .85), (1, .85), (2, .85), (3, .85), (4, .9), (5, 2.7)])
    engine(b, False, free=False); stars(b, 5, (0, 1, 2, 3, 2, 1) if k >= 4 else (0, 1, 2, 3))
tune(36, '0D6,2.8 3E6,.9 4D6,3.7', STARS, -4, second=GLASS); tune(37, '0C#6,.85 1C#6,.85 2C#6,.85 3C#6,.85 4E6,1 5C#6,2.7', SCREAM, -5, second=HORNS)
siren(38, 0, 'A4', 24); tune(39, '0A5,.85 1A5,.85 2A5,.85 3A5,.85 4C#6,1 5A5,2.7', SCREAM, -5, second=HORNS)

# ----- And there he is, as big as a planet (40-55, and a whole step higher at 64-79), with the engine still running under him
C = ['0D5,.85 1D5,.85 2D5,.85 3D5,.85 4F5,1.8 6D5,1.8', '0F5,2.8 3D5,.9 4Bb4,1.8 6D5,1.8', '0C5,.85 1C5,.85 2C5,.85 3C5,.85 4F5,1.8 6A5,1.8', '0G5,3.7 4E5,1.8 6C5,1.8',
     '0Bb5,2.8 3A5,.9 4G5,1.8 6D5,1.8', '0A5,2.8 3G5,.9 4F5,1.8 6D5,1.8', '0G5,2.8 3F5,.9 4Eb5,1.8 6G5,1.8', '0A5,3.7 4C#5,1.8 6E5,1.8',
     '0F5,.85 1F5,.85 2F5,.85 3F5,.85 4A5,1.8 6F5,1.8', '0Bb5,2.8 3A5,.9 4F5,1.8 6Bb5,1.8', '0A5,.85 1A5,.85 2A5,.85 3A5,.85 4C6,1.8 6A5,1.8', '0G5,2.8 3A5,.9 4C6,1.8 6G5,1.8',
     '0Bb5,2.8 3C6,.9 4D6,1.8 6Bb5,1.8', '0C#6,2.8 3Bb5,.9 4F5,1.8 6Bb5,1.8', '0A5,1.8 2D6,3.7 6E6,1.8', '0C#6,.85 1C#6,.85 2C#6,.85 3C#6,.85 4E6,1 5C#6,2.7']
for start in (40, 64):
    last = start == 64
    for k in range(16):
        b = start + k
        tune(b, C[k] if b != 79 else '0E5,.85 1E5,.85 2E5,.85 3E5,.85 4G5,1 5E5,2.7', BRASS, -8 if last else -7, .96, second=BITE if last or k < 8 else HORNS, louder=2 if last else 3 if k >= 8 else 4)
        pad(b, HORNS if last else PAD, -3, [(0, 1.8), (2, .9), (3, 1.8), (5, .9), (6, 1.8)] if len(PROG[b]) == 1 else None, 2)
        engine(b, False, -2, free=False); stars(b, 5, (0, 1, 2, 3, 2, 1) if last else (0, 2, 1, 3))

# ----- The engine jumps up, and the tune with it (56-63)
H = ['0C6,.9 1F5,.9 2Bb5,1.8 4Eb5,.9 5G#5,2.8', '2G5,.9 3G#5,1.3 4.5Eb6,1.35 6C6,1.8', '0C#6,.9 1F#5,.9 2Bb5,1.8 4C#6,.9 5F#6,2.8', '0C6,.85 1C6,.85 2C6,.85 3C6,.85 4Eb6,1 5C6,2.7',
     '0C6,.9 1F5,.9 2Bb5,1.8 4Eb5,.9 5G#5,2.8', '0Bb5,.9 1C#6,.9 2F#6,1.8 4C#6,.9 5Bb5,2.8', '0F5,.9 1G#5,.9 2Bb5,.9 3D6,.9 4F6,3.7', '0E6,.85 1E6,.85 2E6,.85 3E6,.85 4G6,1 5E6,2.7']
for k in range(8):
    b = 56 + k; knocks = k in (3, 7)
    tune(b, H[k], SCREAM if knocks else STARS, -5 if knocks else -4, second=HORNS if knocks else GLASS)
    engine(b, k in (1, 5), free=k in (0, 1, 4)); pad(b, PAD, -1); stars(b, 6)

# ----- Where nobody sings along, the tune comes back softly from the other side, but never into the next chord
busy = {t // s.BAR for t, *_ in s.FM[3]}
for t, l, n, ins, vol, pan, x in sorted(s.FM[2]):
    b = t // s.BAR
    if b in busy: continue
    half = 4 if len(PROG[b]) > 1 else 8; edge = b * s.BAR + ((t % s.BAR) // (half * s.E8) + 1) * half * s.E8
    late = 8 if ins == SIREN else 18
    if edge - t - late >= min(l, 6): s.FM[3].append((t + late, min(l, edge - t - late), n, ins, vol + (9 if ins == SIREN else 10), 1 if b % 2 else -1, 0))

# ----- Drums: the train. It never stops, once it's on its way
TRAIN = 'K.S.K.S.K.SK.KS.'; ROLL = 'K.S.K.S.K.SKSKSS'; RUN = 'K.S.K.S.KSSKSKSS'
WAY = {'K': KICK, 'S': SNARE, 'B': BIG, 'X': SLAM, 'O': STOMP, '1': TOM1, '2': TOM2, '3': TOM3, 'H': HEY, 'G': GO, 'W': WOO, 'C': COMEON}
KNOCK = 'B.B.B.B.X.SKSKSS'
for b in range(s.BARS):
    if b < 4: line = ('X...S.....K.S...', 'K.K.S...K.K.S...', 'K...S.....K.S...', 'K.K.S...K.K.SK1.')[b]
    elif b < 8: line = ('X...S.K...K.SK..', 'K.K.S.KKS.K.SK.K', 'K.K.S.K.K.K.S.K.', 'B.B.B.B.XSSSSSSS')[b - 4]
    elif b in (30, 37, 39, 59, 63, 79): line = KNOCK
    elif 32 <= b < 36: line = 'O.S.K.SKO.S.KKS.'
    elif 40 <= b < 56 or b >= 64: line = 'O.S.K.S.K.SK.KS.' if b % 4 != 3 else 'O.S.K.S.K.SKSKSS'
    elif b % 8 == 7: line = RUN
    elif b % 4 == 3: line = ROLL
    else: line = TRAIN
    if b in (8, 16, 24, 32, 40, 48, 56, 64, 72): line = 'X' + line[1:]
    if b in (15, 47, 55): line = line[:8] + '1122333' + ('G' if b == 55 else 'S')
    if b == 39: line = line[:12] + 'H.SS'
    for k, c in enumerate(line):
        if c != '.': s.drum(b, k / 2, WAY[c])
    if b >= 4:
        for k in range(16): s.psg(3, b, k / 2, .45, 0, 2 if k % 4 == 2 else 1, 1 if k % 4 == 2 else 4 if k % 2 == 0 else 6)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + 8, pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]          # Room for the drums
if __name__ == '__main__': s.finish(sys.argv[1])
