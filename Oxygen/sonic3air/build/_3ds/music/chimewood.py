# Chimewood Zone, act 1: a garden that's made of instruments, on a morning when all of them want to play at once. G major, quick, with a bounce in it,
# and the two chords from somewhere else that no song of this game can do without. All of it is new.
# Writes a file for the game's own sound driver: python3 chimewood.py chimewood.smps
from songkit import *

song = Song(13, 40)                       # 138 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12                # Those sound an octave higher than they're written
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

CH = {'G': ('G1', 'D4 G4 B4 D5'), 'Df': ('F#1', 'D4 F#4 A4 D5'), 'Em': ('E1', 'E4 G4 B4 E5'), 'C': ('C2', 'E4 G4 C5 E5'), 'D': ('D2', 'D4 F#4 A4 D5'), 'Bm': ('B1', 'D4 F#4 B4 D5'),
      'Am': ('A1', 'E4 A4 C5 E5'), 'Eb': ('Eb2', 'Eb4 G4 Bb4 Eb5'), 'F': ('F2', 'F4 A4 C5 F5'), 'C7': ('C2', 'E4 G4 B4 D5'), 'Ds': ('D2', 'D4 G4 A4 D5'), 'B7': ('B1', 'D#4 F#4 A4 B4')}
PROG = ('G C G D ' + 'G Df Em C G Df C D ' + 'G Df Em C G B7 C D ' + 'Em Bm C G Am Em C D ' + 'C7 Bm Am Ds ' + 'Eb F G Em Eb F Ds D').split()
assert len(PROG) == song.BARS
bass = lambda b: p(CH[PROG[b % song.BARS]][0])
tones = lambda b: [p(x) for x in CH[PROG[b % song.BARS]][1].split()]

# ----- The chimes: they never stop, as there's always some wind
for b in range(song.BARS):
    t = tones(b); up = t + [t[1] + 12]
    order = (0, 2, 3, 4, 2, 3, 1, 2, 3, 1, 2, 4, 3, 2, 1, 2) if b % 2 == 0 else (4, 3, 2, 1, 3, 2, 0, 1, 2, 3, 4, 2, 3, 1, 2, 0)
    calm = b < 2 or 28 <= b < 32
    for a, k in enumerate(order): fm(4, b, a * .5, .48, up[k] + 12, BELLS, (0x0a if calm else 0x10) + (0 if a % 3 == 0 else 4), -1 if a % 4 < 2 else 1)

# ----- The melody
A = {0: '0B5,.95 1D6,.45 1.5B5,.95 2.5G5,1.4 4A5,.45 4.5B5,.95 5.5D6,1.4 7B5,.95', 1: '0A5,.95 1F#5,.45 1.5A5,.95 2.5D5,2.4 5E5,.45 5.5F#5,.95 6.5A5,1.4',
     2: '0G5,.95 1B5,.45 1.5G5,.95 2.5E5,1.4 4F#5,.45 4.5G5,.95 5.5B5,1.4 7G5,.95', 3: '0A5,1.4 1.5G5,.45 2E5,1.9 4C5,.95 5E5,.95 6G5,.95 7A5,.95',
     4: '0B5,.95 1D6,.45 1.5B5,.95 2.5G5,1.4 4A5,.45 4.5B5,.95 5.5E6,1.4 7D6,.95', 5: '0D6,.95 1C#6,.45 1.5D6,.45 2A5,2.4 5F#5,.45 5.5A5,.95 6.5D6,1.4',
     6: '0C6,.95 1B5,.45 1.5A5,.95 2.5G5,1.4 4E5,.45 4.5G5,.95 5.5A5,1.4 7C6,.95', 7: '0A5,2.9 3B5,.45 3.5C6,.45 4D6,1.9 6F#6,.95 7D6,.95'}
A2 = dict(A); A2.update({3: '0E6,.95 1D6,.45 1.5C6,.95 2.5G5,1.4 4A5,.45 4.5C6,.95 5.5E6,1.4 7D6,.95', 5: '0D#6,.95 1F#6,.45 1.5D#6,.95 2.5B5,2.4 5A5,.45 5.5B5,.95 6.5D#6,1.4',
     6: '0E6,1.4 1.5D6,.45 2C6,.95 3G5,.95 4A5,.45 4.5C6,.95 5.5E6,1.4 7G6,.95', 7: '0F#6,1.9 2E6,.45 2.5D6,.95 3.5A5,1.4 5D6,2.9'})
B = {0: '0B5,2.9 3G5,.95 4E5,1.4 5.5F#5,.45 6G5,1.9', 1: '0F#5,1.4 1.5G5,.45 2A5,.95 3F#5,.95 4D5,3.4', 2: '0E5,1.4 1.5G5,.45 2C6,2.4 4.5B5,.45 5A5,.95 6G5,1.9', 3: '0B5,3.4 4G5,.45 4.5A5,.45 5B5,.95 6D6,1.9',
     4: '0E6,2.9 3C6,.95 4A5,1.4 5.5B5,.45 6C6,1.9', 5: '0B5,1.4 1.5C6,.45 2B5,.95 3G5,.95 4E5,3.4', 6: '0E5,.95 1G5,.95 2A5,.95 3C6,.95 4D6,.95 5C6,.95 6A5,.95 7G5,.95', 7: '0A5,1.9 2D6,1.9 4F#6,1.9 6A6,1.9'}
C = {0: '0G5,.95 1.5B5,.95 3D6,2.9 6E6,.95 7D6,.95', 1: '0F#5,.95 1.5A5,.95 3D6,2.9 6C#6,.95 7B5,.95', 2: '0E5,.95 1.5G5,.95 3C6,2.9 6B5,.95 7A5,.95', 3: '0A5,1.9 2G5,1.9 4D6,3.8'}
D = {0: '0Bb5,1.4 1.5G5,.45 2Eb5,.95 3G5,.95 4Bb5,1.4 5.5Eb6,2.4', 1: '0C6,1.4 1.5A5,.45 2F5,.95 3A5,.95 4C6,1.4 5.5F6,2.4', 2: '0D6,1.9 2B5,.95 3G5,.95 4D6,.95 5E6,.45 5.5D6,.95 6.5B5,1.4', 3: '0G5,1.4 1.5A5,.45 2B5,1.9 4E5,1.4 5.5G5,.45 6B5,1.9',
     4: '0Bb5,1.4 1.5C6,.45 2D6,.95 3Eb6,.95 4G6,1.4 5.5Eb6,2.4', 5: '0A5,1.4 1.5C6,.45 2F6,.95 3E6,.95 4D6,.95 5C6,.95 6A5,1.9', 6: '0G5,1.9 2A5,1.9 4D6,1.9 6G6,1.9', 7: '0F#6,2.9 3E6,.45 3.5D6,.45 4A5,.95 5B5,.95 6C6,.95 7C#6,.95'}
play(2, 4, A, LEAD, 0x04)
play(2, 12, A2, LEAD, 0x03)
play(2, 20, B, FLUTE, 0x07)
play(2, 28, C, CITY, 0x05)
play(2, 32, D, LEAD, 0x03)
song.echo(2, 3, 20, 0x0d)
# Before it, somebody tries a few notes
play(2, 2, {0: '0D5,.45 .5G5,.45 1B5,.95 2.5D6,.45 3B5,.45 3.5G5,.45 4B5,1.4 6D6,.95', 1: '0F#6,.95 1D6,.45 1.5A5,.45 2.5F#5,.45 3A5,.95 4D6,.45 4.5E6,.45 5F#6,.95 6A6,1.4'}, CITY, 0x06)

# ----- In the middle: short chords that answer the bass, or a long line below the slow part
for b in range(song.BARS):
    t = tones(b)
    if 20 <= b < 28:
        fm(5, b, 0, 3.9, t[2], STRINGS, 0x07, 1); fm(5, b, 4, 3.9, t[1] if b % 2 else t[3], STRINGS, 0x07, 1)
    elif 28 <= b < 32: fm(5, b, 0, 7.8, t[1], STRINGS, 0x08, 1)
    elif b >= 32:
        for a, k, l in ((0, 2, .45), (1.5, 2, .45), (3, 3, .9), (4.5, 2, .45), (5.5, 1, .45), (6, 2, .45), (7, 3, .9)): fm(5, b, a, l, t[k], BRASS, 0x0b, 1)
    elif b >= 2:
        for a, k in ((1, 2), (2.5, 3), (3, 2), (5, 1), (6, 2), (7, 3), (7.5, 2)): fm(5, b, a, .4, t[k] + 12, PLUCK, 0x0b, 1)

# ----- The bass can't stand still, either
for b in range(song.BARS):
    r = bass(b) + (12 if bass(b) < p('F1') else 0); n = bass(b + 1) + (12 if bass(b + 1) < p('F1') else 0)
    step = n - 1 if n > r else n + 1 if n < r else r + 7
    if b < 2: g = [(0, r, 7.6)]
    elif 28 <= b < 32: g = [(0, r, 1.4), (1.5, r + 7, 1.4), (3, r + 12, 2.9), (6, r + 7, 1.9)]
    elif 20 <= b < 28: g = [(0, r, .95), (1, r + 12, .45), (2, r, .45), (2.5, r + 12, .95), (4, r, .95), (5, r + 12, .45), (5.5, r + 7, .45), (6, r, .45), (6.5, r + 12, .45), (7, step, .9)]
    elif b % 2 == 0: g = [(0, r, .9), (1.5, r + 12, .4), (2, r, .4), (3, r + 7, .4), (3.5, r + 9, .4), (4, r + 12, .4), (4.5, r, .4), (5.5, r + 12, .4), (6, r + 7, .4), (6.5, r, .4), (7, r + 4 if CH[PROG[b]][1].find('m') < 0 and PROG[b] in 'G C D Eb F'.split() else r + 3, .4), (7.5, r + 7, .4)]
    else: g = [(0, r, .9), (1.5, r + 12, .4), (2, r, .4), (3, r + 7, .4), (3.5, r + 12, .4), (4, r, .4), (4.5, r + 12, .4), (5.5, r + 12, .4), (6, r, .4), (6.5, r + 7, .4), (7, step, .9)]
    for a, x, l in g: fm(1, b, a, l, x + 12, POP if b >= 2 and not 28 <= b < 32 else BASS, 0x02 if a in (0, 4) else 0x06)

# ----- The squares: a barrel organ around the corner
for b in range(song.BARS):
    t = tones(b)
    if b < 2: continue
    if 28 <= b < 32:
        for a in range(8): psg(1, b, a, .9, t[(a * 3) % 4] + 12, 0x01, 5)
        continue
    for a, k in enumerate((0, 2, 1, 2, 3, 2, 1, 2)):
        psg(1, b, a, .45, t[k] + 12, 0x02, 4 if a % 2 == 0 else 6); psg(2, b, a + .5, .45, t[(k + 1) % 4] + 12, 0x02, 7)

# ----- Drums
for b in range(song.BARS):
    if b == 0: s = [(0, CRASH)]
    elif b == 1: s = [(4, KICK), (5, KICK), (6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    elif 28 <= b < 31: s = [(0, KICK), (1.5, TOM3), (3, TOM2), (4, KICK), (5.5, TOM3), (6, TOM2), (7, TOM1)] if b > 28 else [(0, CRASH), (4, KICK), (5.5, TOM3), (6, TOM2)]
    elif b == 31: s = [(0, KICK), (2, SNARE), (4, SNARE), (5, SNARE), (6, SNARE), (6.5, SNARE), (7, TOM1), (7.5, TOM3)]
    elif b in (3, 11, 19, 27, 39): s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4, SNARE), (4.5, TOM1), (5, TOM1), (5.5, TOM2), (6, SNARE), (6.5, TOM3), (7, TOM4), (7.5, SNARE)]
    elif b % 4 == 3: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3.5, KICK), (4.5, KICK), (5.5, SNARE), (6, SNARE), (7.5, SNARE)]
    elif b % 2 == 0: s = [(0, KICK), (2, SNARE), (2.5, KICK), (3.5, KICK), (4.5, KICK), (6, SNARE), (7, KICK)]
    else: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3.5, KICK), (4, KICK), (6, SNARE), (7.5, KICK)]
    if b in (4, 12, 20, 32): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
    if b >= 2 and not 28 <= b < 32:
        for a in range(16):
            if a % 4 == 1 or a == 11: continue
            psg(3, b, a * .5, .48, 0, 0x02 if a % 8 == 6 else 0x01, 2 if a % 4 == 2 else 5)
if __name__ == '__main__': song.finish(sys.argv[1])
