# For a forest with slot machines between the trees: F major, a walking bass, and brass that has already won tonight.
# Writes a file for the game's own sound driver: python3 luckygrove.py luckygrove.smps
from songkit import *

song = Song(13, 34); song.swing = True    # 138 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play
PROG = ('Gm7 C7 ' + 'F Dm7 Gm7 C7 Am7 D7 Gm7 C7 ' + 'F Dm7 Gm7 C7 F7 Bb C7 F ' + 'Bb Bbm F D7 G7 G7 Gm7 C7 ' + 'F7 F7 Bb7 Bb7 F7 D7 Gm7 C7').split()
assert len(PROG) == song.BARS
bass = lambda b: chord(PROG[b % song.BARS])[0]
tones = lambda b: chord(PROG[b % song.BARS])[1]

A = {0: '0C6,.95 1A5,.45 2F5,.95 3A5,1.9 5C6,.45 6D6,.95 7C6,.95', 1: '0A5,1.9 3F5,.95 4D5,.95 5F5,.45 6A5,1.9', 2: '0Bb5,.95 1D6,.45 2F6,.95 3D6,1.9 5Bb5,.45 6G5,.95 7Bb5,.95', 3: '0A5,.95 1G5,.45 2E5,.95 3G5,2.9 6Bb5,.95 7B5,.95',
     4: '0C6,.95 1E6,.45 2G6,.95 3E6,1.9 5C6,.45 6A5,.95 7C6,.95', 5: '0F#5,.95 1A5,.45 2C6,.95 3D6,2.9 6C6,.95 7A5,.95', 6: '0Bb5,.95 1A5,.45 2Bb5,.95 3D6,1.9 5F6,.45 6E6,.95 7D6,.95', 7: '0C6,1.9 2Bb5,.95 3G5,.95 4E5,.95 5G5,.45 6Bb5,1.9'}
A2 = dict(A); A2.update({4: '0C6,.95 1Eb6,.45 2F6,.95 3A6,1.9 5F6,.45 6Eb6,.95 7C6,.95', 5: '0D6,1.9 3F6,.95 4D6,.95 5Bb5,.45 6G5,1.9', 6: '0E6,.95 1D6,.45 2C6,.95 3Bb5,.95 4G5,.95 5E5,.45 6G5,.95 7E5,.95', 7: '0F5,1.4 3F5,.45 4F6,1.9'})
B = {0: '0D6,2.9 3F6,.95 4D6,.95 5C6,.45 6Bb5,1.9', 1: '0Db6,2.9 3F6,.95 4Db6,.95 5C6,.45 6Bb5,1.9', 2: '0C6,2.9 3A5,.95 4F5,.95 5A5,.45 6C6,1.9', 3: '0A5,1.9 2F#5,.95 3A5,.95 4C6,.95 5D6,.45 6F#6,1.9',
     4: '0G6,1.9 2F6,.95 3D6,.95 4B5,1.9 6D6,1.9', 5: '0F6,1.9 2D6,.95 3B5,.95 4G5,1.9 6B5,1.9', 6: '0Bb5,.95 1D6,.45 2F6,1.9 4D6,.95 5Bb5,.45 6G5,1.9', 7: '0E5,.95 1G5,.45 2Bb5,.95 3C6,.95 4E6,.95 5G6,.45 6E6,1.9'}
C = {0: '0F5,.45 1Ab5,.45 2A5,.95 3C6,.45 4Eb6,.95 5C6,.45 6A5,.95', 1: '1C6,.45 2Eb6,.45 3F6,1.9 5Eb6,.45 6C6,.95 7A5,.45', 2: '0Bb5,.45 1Db6,.45 2D6,.95 3F6,.45 4Ab6,.95 5F6,.45 6D6,.95', 3: '1F6,.45 2Ab6,.45 3F6,1.9 5D6,.45 6Bb5,.95 7Ab5,.45',
     4: '0C6,.45 1Eb6,.45 2F6,.95 3A6,.45 4F6,.95 5Eb6,.45 6C6,.95', 5: '0A5,.95 1C6,.45 2D6,.95 3F#6,1.9 5D6,.45 6C6,.95 7A5,.95', 6: '0Bb5,.95 1D6,.45 2F6,.95 3G6,1.9 5F6,.45 6D6,.95 7Bb5,.95', 7: '0C6,.45 1C6,.45 2C6,.45 3E6,.45 4G6,.95 6Bb5,.95 7B5,.95'}
play(2, 0, {0: '0D6,.95 1F6,.45 2D6,.95 3Bb5,1.9 5G5,.45 6Bb5,.95 7D6,.95', 1: '0C6,.45 1C6,.45 2E6,.95 3G6,1.9 6Bb5,.95 7B5,.95'}, BRASS, 0x03)
play(2, 2, A, CITY, 0x05); play(2, 10, A2, CITY, 0x04); play(2, 18, B, FLUTE, 0x05); play(2, 26, C, LEAD, 0x03)
song.echo(2, 3, 17, 0x0e)

for b in range(song.BARS):
    r, t = bass(b), tones(b); nxt = bass(b + 1); minor = 'm' in PROG[b]; seven = PROG[b].endswith('7')
    # Taking a walk
    way = (0, 3 if minor else 4, 7, 9 if not seven else 10) if b % 2 == 0 else (0, 7, 3 if minor else 4, None)
    for k, x in enumerate(way):
        n = r + x if x is not None else nxt + (1 if nxt < r else -1)
        fm(1, b, k * 2, 1.7, n + 12, BASS, 0x01 if k % 2 == 0 else 0x03)
        if k == 3 and b % 4 == 1: fm(1, b, 7, .7, n + 12, BASS, 0x06)
    # The band
    if b >= 2 and not 18 <= b < 26:
        for a, l in ((1, .5), (4, .9)) if b % 2 == 0 else ((3, .5), (7, .5)): fm(5, b, a, l, t[2], BRASS, 0x06, 1); psg(1, b, a, l, t[1] + 12, 0x02, 3)
    elif b >= 2: fm(5, b, 0, 7.7, t[1], STRINGS, 0x07, 1); psg(1, b, 0, 7.7, t[2] + 12, 0x03, 6)
    # Three times a cherry!
    if b % 4 == 1 or b >= 32:
        up = t + [k + 12 for k in t]
        for a in range(12): fm(4, b, a * .66, .6, up[(0, 2, 4, 1, 3, 5, 2, 4, 6, 3, 5, 7)[a]] + 12, BELLS, 0x0c, -1 if a % 2 else 1)
    else:
        for a, k in ((0, 2), (3, 3), (5, 1), (6, 2)): fm(4, b, a, .6, t[k] + 12, PLUCK, 0x10, -1)
    for a in (2, 6): psg(2, b, a, .7, t[0] + 12, 0x02, 5)
    # A broom on the snare
    for a, loud in ((0, 4), (2, 2), (3, 5), (4, 4), (6, 2), (7, 5)): psg(3, b, a, .6, 0, 0x02 if a in (2, 6) else 0x01, loud)
    if b in (1, 9, 17, 25, 33): s = [(0, KICK), (2, SNARE), (3, SNARE), (4, TOM1), (5, TOM2), (6, SNARE), (7, SNARE), (7.5, SNARE)]
    else: s = [(0, KICK), (2, SNARE), (4, KICK), (5, KICK), (6, SNARE)] if b % 2 == 0 else [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE), (7, KICK)]
    if b in (2, 18, 26): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
if __name__ == '__main__': song.finish(sys.argv[1])
