# For a town where only the ghosts are left: E minor, on the back of a horse that isn't in a hurry, with somebody whistling who isn't there.
# Writes a file for the game's own sound driver: python3 hauntville.py hauntville.smps
from songkit import *

song = Song(15, 34); song.swing = True    # 120 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, LEAD, BELLS, FLUTE, STRINGS, CITY, PLUCK = v(0x15), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play
PROG = ('Em Em ' + 'Em Em Am Em Am Em F B7 ' + 'Em Em Am Em C B7 Em Em ' + 'Am Em Am Em F Em B7 B7 ' + 'Em Eb Em Eb C Am F B7').split()
assert len(PROG) == song.BARS
bass = lambda b: chord(PROG[b % song.BARS])[0]
tones = lambda b: chord(PROG[b % song.BARS])[1]

A = {0: '0E6,1.9 2B5,.95 3E6,.95 4G6,1.9 6F#6,.95 7E6,.95', 1: '0B5,5.4 6A5,.95 7B5,.95', 2: '0C6,1.9 2A5,.95 3C6,.95 4E6,1.9 6D6,.95 7C6,.95', 3: '0B5,3.4 4G5,.95 5B5,.95 6E5,1.9',
     4: '0A5,1.9 2C6,.95 3E6,.95 4A6,1.9 6G6,.95 7E6,.95', 5: '0G6,.95 1F#6,.95 2E6,3.4 6B5,.95 7D6,.95', 6: '0C6,1.9 2A5,.95 3F5,.95 4A5,1.9 6C6,1.9', 7: '0B5,1.9 2D#6,.95 3F#6,.95 4A6,1.9 6F#6,.95 7D#6,.95'}
A2 = dict(A); A2.update({4: '0G6,1.9 2E6,.95 3C6,.95 4G5,1.9 6C6,.95 7E6,.95', 5: '0F#6,1.9 2D#6,.95 3B5,.95 4A5,1.9 6B5,.95 7D#6,.95', 6: '0E6,3.9 4B5,.95 5G5,.95 6E5,1.9', 7: '4E5,.95 5G5,.95 6B5,.95 7D#6,.95'})
B = {0: '0E5,.95 1A5,.95 2C6,.95 3B5,.95 4A5,1.9 6G5,.95 7A5,.95', 1: '0B5,1.9 2G5,.95 3E5,.95 4B4,3.4', 2: '0C5,.95 1E5,.95 2A5,.95 3C6,.95 4E6,1.9 6D6,.95 7C6,.95', 3: '0B5,3.9 4G5,.95 5F#5,.95 6E5,1.9',
     4: '0A5,.95 1C6,.95 2F6,1.9 4E6,.95 5C6,.95 6A5,1.9', 5: '0G5,.95 1B5,.95 2E6,1.9 4D6,.95 5B5,.95 6G5,1.9', 6: '0F#5,.95 1A5,.95 2B5,.95 3D#6,.95 4F#6,1.9 6E6,.95 7D#6,.95', 7: '0B5,1.9 2A5,1.9 4F#5,1.9 6D#5,1.9'}
C = {0: '0G5,3.9 4B5,3.9', 1: '0Bb5,3.9 4G5,3.9', 2: '0B5,3.9 4E6,3.9', 3: '0Eb6,3.9 4Bb5,3.9', 4: '0E6,3.9 4G6,3.9', 5: '0E6,3.9 4C6,3.9', 6: '0A5,3.9 4C6,3.9', 7: '0D#6,3.9 4F#6,3.9'}
play(2, 2, A, FLUTE, 0x04); play(2, 10, A2, CITY, 0x06); play(2, 18, B, LEAD, 0x04); play(2, 26, C, STRINGS, 0x02)
song.echo(2, 3, 30, 0x0c)

for b in range(song.BARS):
    r, t = bass(b), tones(b); low = r + 7 if r + 7 < 43 else r - 5
    # Clip, clop
    if 26 <= b < 30:
        fm(1, b, 0, 7.6, r + 12, BASS, 0x02)
    else:
        fm(1, b, 0, 1.6, r + 12, BASS, 0x01); fm(1, b, 4, 1.6, low + 12, BASS, 0x02)
        if b % 2: fm(1, b, 6, .9, bass(b + 1) + 12 + (2 if bass(b + 1) < r else -2), BASS, 0x04); fm(1, b, 7, .9, bass(b + 1) + 12 + (1 if bass(b + 1) < r else -1), BASS, 0x04)
        for a in (2, 3, 6) if b % 2 == 0 else (2, 6, 7): fm(5, b, a, .5, t[2], PLUCK, 0x07, 1)
    # A music box behind one of the windows
    if b < 2 or 18 <= b < 34:
        for a, k in enumerate((3, 1, 2, 0, 3, 1, 2, 1)):
            n = t[k] + 12 + (1 if 26 <= b < 30 and a % 4 == 3 else 0)
            fm(4, b, a, .9, n, BELLS, (0x0b if b < 2 or b >= 26 else 0x11) + (a % 2) * 2, -1 if a % 2 else 1)
    else:
        for a, k in ((1, 3), (3, 2), (5, 3), (7, 1)): fm(4, b, a, .7, t[k] + 12, PLUCK, 0x12, -1)
    for a in ((2, 6) if not 26 <= b < 30 else ()): psg(1, b, a, .8, t[2] + 12, 0x02, 5); psg(2, b, a, .8, t[1] + 12, 0x02, 6)
    if 26 <= b < 30: psg(1, b, 0, 3.9, t[2] + 12, 0x03, 7); psg(1, b, 4, 3.9, t[1] + 13, 0x03, 7)
    # The horse
    for a, loud in ((0, 3), (1, 6), (2, 4), (4, 3), (5, 6), (6, 4), (7, 6)): psg(3, b, a, .4, 0, 0x01, loud)
    if b < 2 or 26 <= b < 30: s = [(0, KICK), (4, TOM4)] if b % 2 == 0 else [(0, KICK), (6, TOM3), (7, TOM4)]
    elif b in (9, 17, 25, 33): s = [(0, KICK), (2, SNARE), (4, SNARE), (5, SNARE), (6, TOM1), (6.5, TOM2), (7, TOM3), (7.5, TOM4)]
    else: s = [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE)] if b % 2 == 0 else [(0, KICK), (2, SNARE), (4, KICK), (5, KICK), (6, SNARE), (7, SNARE)]
    if b in (2, 18): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
if __name__ == '__main__': song.finish(sys.argv[1])
