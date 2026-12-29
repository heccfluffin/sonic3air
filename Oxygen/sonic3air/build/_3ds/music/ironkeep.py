# For a fortress made of iron, with banners on the walls and cannons behind them: C minor, a gallop, and a lot of brass.
# Writes a file for the game's own sound driver: python3 ironkeep.py ironkeep.smps
from songkit import *

song = Song(12, 42)                       # 150 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, POP, LEAD, BELLS, STRINGS, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x19, 1), v(0x0a, 1), v(0x12)
UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play
PROG = ('Cm Cm ' + 'Cm Ab Bb Cm Cm Ab Fm G7 ' + 'Cm Ab Bb Eb Fm Cm G7 Cm ' + 'Eb Bb Fm Cm Ab Eb Fm G7 ' + 'Fm Fm Cm Cm C# C# G7 G7 ' + 'Cm Ab Bb Eb Ab Bb Cm Cm').split()
assert len(PROG) == song.BARS
bass = lambda b: chord(PROG[b % song.BARS])[0]
tones = lambda b: chord(PROG[b % song.BARS])[1]

A = {0: '0C5,.95 1.5C5,.45 2G5,1.4 3.5F5,.45 4Eb5,.95 5D5,.45 5.5Eb5,.45 6C5,1.9', 1: '0Ab5,1.4 1.5G5,.45 2Ab5,.95 3C6,.95 4Eb6,1.9 6C6,.95 7Ab5,.95', 2: '0Bb5,1.4 1.5Ab5,.45 2Bb5,.95 3D6,.95 4F6,1.9 6D6,.95 7Bb5,.95',
     3: '0C6,2.9 3G5,.95 4Eb5,.95 5G5,.95 6C6,1.9', 4: '0C6,.95 1.5C6,.45 2G6,1.4 3.5F6,.45 4Eb6,.95 5D6,.45 5.5Eb6,.45 6C6,1.9', 5: '0Eb6,1.4 1.5C6,.45 2Ab5,.95 3C6,.95 4Eb6,1.9 6F6,.95 7Eb6,.95',
     6: '0F6,1.4 1.5Eb6,.45 2C6,.95 3Ab5,.95 4C6,1.9 6F6,.95 7Ab6,.95', 7: '0G6,2.9 3F6,.95 4D6,.95 5B5,.95 6G5,1.9'}
A2 = dict(A); A2.update({3: '0G6,1.9 2Eb6,.95 3Bb5,.95 4G5,1.9 6Bb5,.95 7Eb6,.95', 4: '0F6,1.4 1.5Eb6,.45 2C6,1.9 4Ab5,.95 5C6,.95 6F6,1.9', 5: '0Eb6,1.4 1.5D6,.45 2C6,1.9 4G5,.95 5C6,.95 6Eb6,1.9',
     6: '0D6,1.4 1.5C6,.45 2B5,.95 3D6,.95 4G6,1.9 6F6,.95 7D6,.95', 7: '0C6,5.4 6Bb5,.95 7D6,.95'})
B = {0: '0Eb6,1.9 2Bb5,.95 3Eb6,.95 4G6,2.9 7F6,.95', 1: '0D6,1.9 2Bb5,.95 3D6,.95 4F6,2.9 7G6,.95', 2: '0Ab6,1.9 2G6,.95 3F6,.95 4C6,1.9 6F6,1.9', 3: '0Eb6,1.9 2D6,.95 3C6,.95 4G5,2.9 7C6,.95',
     4: '0C6,1.9 2Eb6,1.9 4Ab6,1.9 6G6,.95 7F6,.95', 5: '0G6,2.9 3F6,.95 4Eb6,1.9 6Bb5,1.9', 6: '0C6,.95 1D6,.95 2Eb6,.95 3F6,.95 4Ab6,1.9 6F6,1.9', 7: '0D6,1.9 2F6,1.9 4B5,1.9 6D6,1.9'}
run = lambda a, b, c, end: ' '.join('%g%s,.45 %g%s,.45 %g%s,.95' % (q, a, q + .5, b, q + 1, c) for q in (0, 2)) + ' ' + end
C = {0: run('F5', 'Ab5', 'C6', '4Db6,1.9 6C6,1.9'), 1: run('F5', 'Ab5', 'C6', '4Eb6,1.9 6Db6,1.9'), 2: run('Eb5', 'G5', 'C6', '4D6,1.9 6C6,1.9'), 3: run('Eb5', 'G5', 'C6', '4Eb6,3.8'), 4: run('F5', 'Ab5', 'Db6', '4Eb6,1.9 6Db6,1.9'),
     5: run('F5', 'Ab5', 'Db6', '4F6,3.8'), 6: '0G5,.95 1B5,.95 2D6,.95 3F6,.95 4G6,.95 5F6,.95 6D6,.95 7B5,.95', 7: '0G6,1.4 1.5G6,.45 2G6,1.4 4Ab6,.95 5G6,.95 6F6,.95 7D6,.95'}
D = {0: A[4], 1: A[5], 2: '0F6,1.4 1.5D6,.45 2Bb5,.95 3D6,.95 4F6,1.9 6G6,.95 7F6,.95', 3: '0G6,2.9 3F6,.95 4Eb6,1.9 6Bb5,1.9', 4: '0C6,.95 1Eb6,.95 2Ab6,1.9 4G6,.95 5F6,.95 6Eb6,1.9', 5: '0D6,.95 1F6,.95 2G6,.95 3F6,.95 4D6,1.9 6F6,1.9',
     6: '0G6,3.9 4Eb6,1.9 6C6,1.9', 7: '0C6,1.4 1.5G5,.45 2C6,1.4'}
play(2, 2, A, BRASS, 0x01); play(2, 10, A2, BRASS, 0x01); play(2, 18, B, LEAD, 0x03); play(2, 26, C, STRINGS, 0x02); play(2, 34, D, BRASS, 0x01)
song.echo(2, 3, 18, 0x0d)

for b in range(song.BARS):
    r, t = bass(b), tones(b); nxt = bass(b + 1)
    # The gallop
    for beat in range(4):
        if b < 2 and beat % 2: continue
        x = r + (7 if beat == 3 and b % 2 == 0 else 0)
        if beat == 3 and b % 2: x = nxt + (-1 if nxt > r else 1) if nxt != r else r + 10
        fm(1, b, beat * 2, .8, x + 12, POP, 0x02); fm(1, b, beat * 2 + 1, .42, x + 12, POP, 0x06); fm(1, b, beat * 2 + 1.5, .42, x + 12, POP, 0x05)
    if b >= 2:
        if 18 <= b < 26:
            for a in range(16): fm(4, b, a * .5, .45, (t + [t[1] + 12])[(0, 1, 2, 3, 4, 3, 2, 1)[a % 8]] + 12, PLUCK, 0x11 + (a % 2) * 3, -1 if a % 4 < 2 else 1)
        elif 26 <= b < 34: fm(4, b, 0, 7.7, t[0] + 12, STRINGS, 0x0e, -1)
        else:
            for a, k in ((0, 0), (2, 2), (4, 3), (6, 2)): fm(4, b, a, 1.8, t[k] + 12, BELLS, 0x10, -1)
    # The cannons answer
    if 18 <= b < 26: fm(5, b, 0, 7.8, t[1], STRINGS, 0x07, 1)
    else:
        for a, l in ((0, .9), (1.5, .42), (2, .9), (6, .42), (6.5, .42), (7, .9)) if b % 2 == 0 else ((0, .9), (3, .42), (3.5, .42), (4, 1.8)): fm(5, b, a, l, t[1], BRASS, 0x08, 1)
    psg(1, b, 0, 3.9, t[2] + 12, 0x03, 6); psg(1, b, 4, 3.9, t[3] + 12, 0x03, 6)
    for a in range(8): psg(2, b, a, .45, t[(0, 2, 1, 2)[a % 4]] + 12, 0x02, 6)
    for a in range(16):
        if a % 4 != 1: psg(3, b, a * .5, .48, 0, 0x02 if a % 8 == 4 else 0x01, 3 if a % 4 == 0 else 5)
    if b < 2: s = [(a * .5, SNARE) for a in ((0, 3, 4, 6, 7, 8, 11, 12) if b == 0 else (0, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15))]
    elif b in (9, 17, 25, 33, 41): s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, SNARE), (3.5, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, TOM3), (7, SNARE), (7.5, SNARE)]
    elif 26 <= b < 34: s = [(0, KICK), (1, TOM3), (1.5, TOM3), (2, SNARE), (4, KICK), (5, TOM4), (5.5, TOM4), (6, SNARE), (7, SNARE)]
    else: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, SNARE), (4, KICK), (5, KICK), (6, SNARE), (7, SNARE), (7.5, SNARE)] if b % 2 else [(0, KICK), (1.5, KICK), (2, SNARE), (4, KICK), (5.5, KICK), (6, SNARE)]
    if b in (2, 10, 18, 26, 34): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
if __name__ == '__main__': song.finish(sys.argv[1])
