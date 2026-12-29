# Chimewood Zone, act 2: inside of a giant music box that somebody has wound up a long time ago. A waltz in E minor: at first it's only the box and its
# clockwork, then a whole orchestra finds out that it still knows how to dance. All of it is new.
# Writes a file for the game's own sound driver: python3 musicbox.py musicbox.smps
from songkit import *

song = Song(11, 56)                       # 164 beats per minute, three in a bar
song.BAR = 11 * 6
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

CH = {'Em': ('E2', 'E4 G4 B4'), 'Am': ('A1', 'E4 A4 C5'), 'B7': ('B1', 'D#4 F#4 A4'), 'C': ('C2', 'E4 G4 C5'), 'G': ('G1', 'D4 G4 B4'), 'D': ('D2', 'D4 F#4 A4'), 'F': ('F2', 'F4 A4 C5'), 'Bm': ('B1', 'D4 F#4 B4'),
      'E': ('E2', 'E4 G#4 B4'), 'Cm': ('C2', 'Eb4 G4 C5')}
PROG = ('Em Em Am B7 Em Em F B7 ' + 'Em Em Am D G C Am B7 Em Em Am D G F B7 Em ' + 'C D Bm Em C D G G C D Bm Em F F B7 B7 ' + 'Em C Am F Em C B7 B7 ' + 'Am Am G G F F B7 B7').split()
assert len(PROG) == song.BARS, len(PROG)
bass = lambda b: p(CH[PROG[b % song.BARS]][0])
tones = lambda b: [p(x) for x in CH[PROG[b % song.BARS]][1].split()]

# ----- What the box plays. It has the melody on its own first, and dances around it later
A = {0: '0B5,1.9 2E6,.95 3D#6,.95 4E6,1.9', 1: '0G6,1.9 2F#6,.95 3E6,2.9', 2: '0C6,1.9 2E6,.95 3D6,.95 4C6,1.9', 3: '0B5,1.9 2A5,.95 3F#5,2.9',
     4: '0G5,1.9 2B5,.95 3A5,.95 4G5,1.9', 5: '0E5,1.9 2G5,.95 3C6,2.9', 6: '0B5,.95 1C6,.95 2B5,.95 3A5,.95 4E5,1.9', 7: '0F#5,2.9 3A5,.95 4B5,1.9',
     8: '0B5,1.9 2E6,.95 3D#6,.95 4E6,1.9', 9: '0G6,1.9 2F#6,.95 3E6,2.9', 10: '0C6,1.9 2E6,.95 3D6,.95 4C6,1.9', 11: '0D6,1.9 2C6,.95 3A5,2.9',
     12: '0B5,1.9 2G5,.95 3B5,.95 4D6,1.9', 13: '0C6,.95 1A5,.95 2F5,.95 3A5,.95 4C6,1.9', 14: '0B5,.95 1D#6,.95 2F#6,.95 3A6,1.4 4.5F#6,1.4', 15: '0E6,5.7'}
B = {0: '0E6,2.9 3G6,2.9', 1: '0F#6,1.9 2E6,.95 3D6,2.9', 2: '0D6,2.9 3F#6,2.9', 3: '0E6,1.9 2D6,.95 3B5,2.9', 4: '0C6,2.9 3E6,2.9', 5: '0D6,1.9 2C6,.95 3A5,1.9 5B5,.95', 6: '0B5,5.7', 7: '0D6,1.9 2C6,.95 3B5,.95 4A5,.95 5G5,.95',
     8: '0E6,2.9 3G6,2.9', 9: '0A6,1.9 2G6,.95 3F#6,2.9', 10: '0F#6,2.9 3D6,2.9', 11: '0G6,1.9 2F#6,.95 3E6,2.9', 12: '0F6,1.9 2E6,.95 3C6,2.9', 13: '0A5,1.9 2C6,.95 3F6,2.9', 14: '0D#6,2.9 3F#6,2.9', 15: '0B5,.95 1C6,.95 2D#6,.95 3F#6,.95 4A6,1.9'}
C = {0: '0E5,.95 2G5,.95 4B5,.95', 1: '0E5,.95 2G5,.95 4C6,.95', 2: '0E5,.95 2A5,.95 4C6,.95', 3: '0F5,.95 2A5,.95 4E6,.95', 4: '0D#6,.95 2E6,.95 4B5,.95', 5: '0C6,.95 2B5,.95 4G5,.95', 6: '0F#5,.95 2A5,.95 4D#6,.95', 7: '0F#6,.95 1D#6,.95 2B5,.95 3A5,.95 4F#5,.95 5D#5,.95'}
D = {0: '0C6,1.9 2B5,.95 3A5,1.9 5C6,.95', 1: '0E6,2.9 3A6,2.9', 2: '0G6,1.9 2F#6,.95 3D6,1.9 5B5,.95', 3: '0G5,2.9 3B5,.95 4D6,1.9', 4: '0C6,1.9 2A5,.95 3F5,1.9 5A5,.95', 5: '0C6,2.9 3F6,2.9', 6: '0D#6,1.9 2F#6,.95 3A6,2.9', 7: '0F#6,.95 1D#6,.95 2B5,.95 3F#5,.95 4A5,.95 5B5,.95'}
play(4, 0, {k: A[k] for k in range(8)}, BELLS, 0x03, up=12)
play(2, 8, A, CITY, 0x05); play(2, 24, B, LEAD, 0x03); play(2, 40, C, PLUCK, 0x02, up=12); play(2, 48, D, FLUTE, 0x06)
song.echo(2, 3, 22, 0x0d)
for b in range(8, song.BARS):
    t = tones(b); up = t + [t[0] + 12, t[1] + 12]
    order = (0, 2, 4, 3, 2, 1) if b % 2 == 0 else (4, 2, 3, 1, 2, 0)
    if 40 <= b < 48: order = (4, 3, 2, 1, 0, 2)
    for a, k in enumerate(order): fm(4, b, a, .95, up[k] + 12, BELLS, (0x07 if 40 <= b < 48 else 0x0e) + (0 if a == 0 else 4), -1 if a % 2 else 1)

# ----- Oom, pah, pah
for b in range(song.BARS):
    r, t = bass(b), tones(b)
    if r < p('F1'): r += 12
    if b >= 4:
        low = r if b % 2 == 0 or PROG[b] != PROG[b - 1] else r + 7
        fm(1, b, 0, 1.7 if b >= 8 else 5.7, low + 12, POP if b >= 24 and not 40 <= b < 48 else BASS, 0x02)
        if b >= 24 and not 40 <= b < 48:
            fm(1, b, 3, .9, r + 19, POP, 0x07)
            n = bass(b + 1) + (12 if bass(b + 1) < p('F1') else 0)
            if n != r: fm(1, b, 5, .9, (n - 1 if n > r else n + 1) + 12, POP, 0x06)
    if 24 <= b < 40 or b >= 48: fm(5, b, 0, 5.8, t[2] if b % 2 == 0 else t[1], STRINGS, 0x07, 1)
    elif 8 <= b < 24:
        for a in (2, 4): fm(5, b, a, .7, t[1], BRASS, 0x0d, 1)
    if b >= 8:
        for a in (2, 4): psg(1, b, a, .8, t[2] + 12, 0x02, 4); psg(2, b, a, .8, t[0] + 12, 0x02, 5)
    else:
        for a in range(6): psg(1, b, a, .5, p('E6') if a == 0 else p('B5'), 0x02, 8)

# ----- The clockwork, and later somebody at the drums
for b in range(song.BARS):
    for a in range(6):
        if 40 <= b < 48 and a % 2: continue
        psg(3, b, a, .48, 0, 0x02 if a == 0 and b >= 8 else 0x01, 2 if a == 0 else (6 if a % 2 else 4))
    if b == 7: s = [(0, KICK), (2, TOM2), (3, TOM2), (4, TOM3), (5, TOM4)]
    elif b < 8: s = []
    elif 40 <= b < 47: s = [(0, KICK)]
    elif b in (15, 23, 31, 39, 47, 55): s = [(0, KICK), (1, SNARE), (2, SNARE), (3, TOM1), (4, TOM2), (4.5, TOM3), (5, TOM4), (5.5, SNARE)]
    elif b < 24: s = [(0, KICK), (2, SNARE), (4, SNARE)] if b % 2 == 0 else [(0, KICK), (2, SNARE), (3, KICK), (4, SNARE)]
    elif b % 4 == 3: s = [(0, KICK), (2, SNARE), (3, KICK), (4, SNARE), (5, SNARE), (5.5, SNARE)]
    else: s = [(0, KICK), (2, SNARE), (3, KICK), (4, SNARE)] if b % 2 else [(0, KICK), (1.5, KICK), (2, SNARE), (4, SNARE), (5, KICK)]
    if b in (8, 24, 48): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
if __name__ == '__main__': song.finish(sys.argv[1])
