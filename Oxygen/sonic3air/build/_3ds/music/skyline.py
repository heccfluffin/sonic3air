# For a big city from above, with all its lights on: G major, a bass that gets slapped, and chords with a view.
# Writes a file for the game's own sound driver: python3 skyline.py skyline.smps
from songkit import *

song = Song(14, 34)                       # 129 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play
PROG = ('CM7 D ' + 'CM7 D Bm7 Em7 Am7 D GM7 E7 ' + 'CM7 D Bm7 E7 Am7 D G G ' + 'Em7 A7 DM7 Bm7 CM7 Am7 D D7 ' + 'Eb F G G Eb F D D7').split()
assert len(PROG) == song.BARS
bass = lambda b: chord(PROG[b % song.BARS])[0]
tones = lambda b: chord(PROG[b % song.BARS])[1]

A = {0: '0E6,.95 1D6,.45 1.5B5,.95 2.5G5,1.9 5B5,.45 5.5D6,.95 6.5E6,1.4', 1: '0F#6,.95 1E6,.45 1.5D6,.95 2.5A5,2.4 5.5D6,.45 6E6,.45 6.5F#6,1.4', 2: '0D6,.95 1F#6,.45 1.5A6,.95 2.5F#6,1.4 4D6,.45 4.5F#6,.95 5.5D6,.95 6.5B5,1.4',
     3: '0G6,1.4 1.5F#6,.45 2E6,.95 3D6,.95 4B5,2.9 7D6,.95', 4: '0C6,.95 1E6,.45 1.5G6,.95 2.5E6,1.4 4C6,.45 4.5E6,.95 5.5A5,1.4 7C6,.95', 5: '0D6,.95 1F#6,.45 1.5A6,.95 2.5G6,1.4 4F#6,.45 4.5E6,.95 5.5D6,1.4 7A5,.95',
     6: '0B5,3.4 4D6,.45 4.5G6,.95 5.5F#6,1.4 7D6,.95', 7: '0E6,1.4 1.5D6,.45 2B5,.95 3G#5,.95 4B5,.95 5D6,.95 6E6,.95 7G#6,.95'}
A2 = dict(A); A2.update({3: '0G#6,1.4 1.5F#6,.45 2E6,.95 3D6,.95 4B5,1.9 6D6,.95 7E6,.95', 6: '0G6,1.9 2D6,.95 3B5,.95 4D6,3.4', 7: '1.5G5,.45 2B5,.45 2.5D6,.45 3G6,.95 4.5F#6,.45 5D6,.95 6B5,1.9'})
B = {0: '0B5,1.9 2D6,.95 3E6,1.9 5G6,.95 6F#6,.95 7E6,.95', 1: '0C#6,2.9 3E6,.95 4A6,1.9 6G6,.95 7E6,.95', 2: '0F#6,3.9 4C#6,.95 5D6,.95 6A5,1.9', 3: '0D6,1.9 2B5,.95 3F#5,.95 4A5,1.9 6B5,1.9', 4: '0E6,1.9 2G6,.95 3E6,1.9 5B5,.95 6C6,.95 7D6,.95',
     5: '0E6,2.9 3C6,.95 4A5,1.9 6C6,1.9', 6: '0A5,.95 1D6,.95 2F#6,.95 3A6,1.9 5G6,.95 6F#6,1.9', 7: '0C6,.95 1D6,.95 2F#6,.95 3A6,.95 4F#6,.95 5D6,.95 6C6,.95 7A5,.95'}
C = {0: '0G5,.45 .5Bb5,.45 1.5Eb6,.95 2.5G6,1.4 4F6,.45 4.5Eb6,.95 5.5Bb5,1.9', 1: '0A5,.45 .5C6,.45 1.5F6,.95 2.5A6,1.4 4G6,.45 4.5F6,.95 5.5C6,1.9', 2: '0B5,.45 .5D6,.45 1.5G6,2.4 4F#6,.45 4.5D6,.95 5.5B5,1.9', 3: '0D6,.95 1.5B5,.95 3G5,.95 4.5B5,.95 6D6,1.9',
     5: '0C6,.45 .5F6,.45 1.5A6,.95 2.5F6,1.4 4E6,.45 4.5F6,.95 5.5G6,1.9', 6: '0A6,1.9 2F#6,1.9 4D6,1.9 6E6,1.9', 7: '0F#6,.95 1D6,.95 2C6,.95 3A5,.95 4C6,.95 5D6,.95 6F#6,.95 7A6,.95'}
C[4] = C[0]
play(2, 2, A, LEAD, 0x04); play(2, 10, A2, LEAD, 0x03); play(2, 18, B, FLUTE, 0x05); play(2, 26, C, CITY, 0x04)
song.echo(2, 3, 21, 0x0d)

for b in range(song.BARS):
    r, t = bass(b), tones(b); nxt = bass(b + 1); step = nxt - 1 if nxt > r else nxt + 1 if nxt < r else r + 11
    if b % 2 == 0: g = [(0, r, .9), (1, r + 12, .3), (1.5, r, .4), (2.5, r + 12, .3), (3, r + 7, .4), (3.5, r + 10 if '7' in PROG[b] and 'M' not in PROG[b] else r + 9, .4), (4, r + 12, .3), (4.5, r, .9), (6, r + 12, .3), (6.5, r + 7, .4), (7, r + 12, .3), (7.5, step, .4)]
    else: g = [(0, r, .9), (1, r + 12, .3), (1.5, r, .4), (3, r, .4), (3.5, r + 12, .3), (4.5, r + 7, .4), (5, r + 12, .3), (5.5, r, .4), (6.5, r + 7, .4), (7, step, .9)]
    for a, x, l in g: fm(1, b, a, l, x + 12, POP, 0x01 if l > .5 else 0x05)
    # Windows that light up, one after the other
    up = t + [t[1] + 12]
    for a in range(16):
        if a % 8 in (3, 6) and not b < 2: continue
        fm(4, b, a * .5, .46, up[(4, 3, 2, 1, 3, 2, 1, 0)[a % 8] if b % 2 == 0 else (0, 2, 1, 3, 2, 4, 3, 2)[a % 8]] + 12, BELLS if b < 18 or b >= 26 else PLUCK, 0x11 + (a % 2) * 3, -1 if a % 4 < 2 else 1)
    if 18 <= b < 26: fm(5, b, 0, 3.9, t[2], STRINGS, 0x07, 1); fm(5, b, 4, 3.9, t[1], STRINGS, 0x07, 1)
    elif b >= 2:
        for a, l in ((1.5, .42), (3, .9), (5.5, .42), (7, .8)) if b % 2 == 0 else ((0, .9), (2.5, .42), (4, .42), (4.5, .9), (7, .42)): fm(5, b, a, l, t[2], BRASS, 0x09, 1); psg(1, b, a, l, t[3] + 12, 0x02, 3)
    if b < 2 or 18 <= b < 26: psg(1, b, 0, 7.8, t[3] + 12, 0x03, 6)
    psg(2, b, 0, 3.9, t[0] + 12, 0x03, 7); psg(2, b, 4, 3.9, t[1] + 12, 0x03, 7)
    for a in range(16): psg(3, b, a * .5, .48, 0, 0x02 if a % 4 == 2 else 0x01, 2 if a % 4 == 2 else 5 if a % 2 == 0 else 6)
    if b in (1, 9, 17, 25, 33): s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4, SNARE), (4.5, SNARE), (5, TOM1), (5.5, TOM2), (6, SNARE), (6.5, TOM3), (7, SNARE), (7.5, SNARE)]
    elif b % 2 == 0: s = [(0, KICK), (2, SNARE), (2.5, KICK), (3.5, SNARE), (4.5, KICK), (5, KICK), (6, SNARE)]
    else: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3.5, KICK), (4.5, SNARE), (5, KICK), (6, SNARE), (7.5, KICK)]
    if b in (2, 18, 26): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
if __name__ == '__main__': song.finish(sys.argv[1])
