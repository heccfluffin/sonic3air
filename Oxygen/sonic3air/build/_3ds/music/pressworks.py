# For a factory full of steam presses: D minor, with a bass like a conveyor belt, and something heavy that comes down on every third beat.
# Writes a file for the game's own sound driver: python3 pressworks.py pressworks.smps
from songkit import *

song = Song(14, 38)                       # 129 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
POP, LEAD, BELLS, STRINGS, CITY, BRASS, PLUCK = v(0x14), v(0x03, 1), v(0x10), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play
PROG = ('Dm Dm ' + 'Dm Dm Bb C Dm Dm Gm A7 ' + 'Dm Dm Bb C Bb C Dm Dm ' + 'Bb C Am Dm Gm Am Bb A7 ' + 'Dm Eb Dm Eb ' + 'F C Dm Bb F C Gm A7').split()
assert len(PROG) == song.BARS
bass = lambda b: chord(PROG[b % song.BARS])[0]
tones = lambda b: chord(PROG[b % song.BARS])[1]

A = {0: '0D5,.95 1F5,.45 1.5G5,.45 2A5,1.4 3.5G5,.45 4F5,.95 5E5,.45 5.5F5,.45 6D5,1.9', 1: '1D5,.45 1.5F5,.45 2A5,.95 3C6,.95 4A5,.95 5G5,.45 5.5A5,.45 6F5,1.9',
     2: '0D6,1.4 1.5C6,.45 2Bb5,.95 3A5,.45 3.5Bb5,.45 4F5,1.9 6G5,.95 7A5,.95', 3: '0G5,1.4 1.5A5,.45 2G5,.95 3E5,.95 4C5,1.4 5.5D5,.45 6E5,.95 7G5,.95',
     4: '0A5,.95 1D6,.45 1.5E6,.45 2F6,1.4 3.5E6,.45 4D6,.95 5C6,.45 5.5D6,.45 6A5,1.9', 5: '0F5,.45 .5G5,.45 1A5,.95 2D6,.95 3C6,.95 4A5,.95 5F5,.95 6D5,1.9',
     6: '0Bb5,1.4 1.5A5,.45 2G5,.95 3Bb5,.95 4D6,1.4 5.5C6,.45 6Bb5,.95 7G5,.95', 7: '0A5,1.4 1.5C#6,.45 2E6,1.9 4G6,.95 5F6,.45 5.5E6,.45 6C#6,1.9'}
A2 = dict(A); A2.update({4: '0D6,1.4 1.5F6,.45 2D6,.95 3Bb5,.95 4F5,.95 5Bb5,.95 6D6,.95 7F6,.95', 5: '0E6,1.4 1.5G6,.45 2E6,.95 3C6,.95 4G5,.95 5C6,.95 6E6,.95 7C#6,.95',
     6: '0D6,3.4 4A5,.45 4.5F5,.45 5D5,.95 6A5,1.9', 7: '1D6,.45 1.5D6,.45 2D6,.95 4C6,.45 4.5D6,.45 5F6,.95 6D6,1.4'})
B = {0: '0D6,2.9 3F6,.95 4E6,.95 5D6,.95 6C6,.95 7D6,.95', 1: '0E6,2.9 3G6,.95 4E6,1.9 6C6,1.9', 2: '0C6,1.4 1.5B5,.45 2A5,1.9 4E5,.95 5A5,.95 6C6,.95 7E6,.95', 3: '0D6,3.9 4A5,.95 5F5,.95 6A5,1.9',
     4: '0Bb5,2.9 3D6,.95 4G6,1.9 6F6,.95 7D6,.95', 5: '0E6,2.9 3C6,.95 4A5,1.9 6C6,.95 7E6,.95', 6: '0F6,1.9 2D6,.95 3Bb5,.95 4D6,1.9 6F6,.95 7G6,.95', 7: '0A6,3.9 4G6,.95 5E6,.95 6C#6,1.9'}
C = {0: '0C6,.95 1A5,.45 1.5C6,.95 2.5F6,1.4 4E6,.45 4.5F6,.95 5.5C6,1.4 7A5,.95', 1: '0G5,.95 1C6,.45 1.5E6,.95 2.5G6,2.4 5E6,.45 5.5D6,.95 6.5C6,1.4', 2: '0A5,.95 1D6,.45 1.5F6,.95 2.5E6,1.4 4D6,.45 4.5F6,.95 5.5A6,1.4 7F6,.95',
     3: '0D6,1.9 2Bb5,.95 3F6,1.9 5D6,.95 6Bb5,.95 7C6,.95', 5: '0G6,.95 1E6,.45 1.5C6,.95 2.5G5,1.4 4C6,.45 4.5D6,.95 5.5E6,1.4 7G6,.95', 6: '0D6,.95 1Bb5,.45 1.5D6,.95 2.5G6,1.4 4F6,.45 4.5D6,.95 5.5Bb5,1.4 7D6,.95',
     7: '0C#6,.95 1E6,.95 2A6,1.9 4G6,.95 5E6,.95 6C#6,.95 7A5,.95'}
C[4] = C[0]
play(2, 2, A, BRASS, 0x02); play(2, 10, A2, LEAD, 0x03); play(2, 18, B, STRINGS, 0x02); play(2, 30, C, CITY, 0x04)
for b in range(26, 30):                   # Only the machines, and what they hum
    t = tones(b)
    for a, k in ((0, 0), (1.5, 1), (3, 2), (4.5, 3), (6, 2), (7, 1)): fm(2, b, a, .9, t[k], BRASS, 0x05)
song.echo(2, 3, 21, 0x0d)

for b in range(song.BARS):
    r, t = bass(b), tones(b)
    nxt = bass(b + 1); step = nxt - 1 if nxt > r else nxt + 1 if nxt < r else r + 7
    # The conveyor belt
    for a, x in ((0, 0), (.5, 0), (1.5, 0), (2, 12), (3, 0), (3.5, 0), (4.5, 0), (5, 12), (6, 0), (6.5, 10 if 'm' in PROG[b] else 7), (7, 12)): fm(1, b, a, .42, r + x + 12, POP, 0x02 if a in (0, 3, 6) else 0x06)
    fm(1, b, 7.5, .42, step + 12, POP, 0x05)
    # Sparks, and hammers on metal
    if b >= 2:
        up = t + [t[1] + 12]
        for a, k in enumerate((0, 3, 1, 2, 0, 3, 2, 1) if b % 2 == 0 else (3, 1, 2, 0, 3, 2, 1, 2)): fm(4, b, a + .5, .45, up[k] + 12, PLUCK if b < 30 else BELLS, 0x0f + (a % 2) * 3, -1 if a % 2 else 1)
    if 18 <= b < 26: fm(5, b, 0, 7.8, t[1], BRASS, 0x0c, 1)
    elif b >= 2:
        for a, l in ((2, .4), (2.5, .4), (6, .9)) if b % 2 == 0 else ((1, .4), (2, .4), (4.5, .4), (6, .9)): fm(5, b, a, l, t[2], BRASS, 0x0a, 1)
    for a in range(8):
        if b >= 2 and not 26 <= b < 30: psg(1, b, a, .45, t[(a * 2 + b) % 4] + 12, 0x02, 6)
    psg(2, b, 0, 3.8, t[0], 0x03, 6); psg(2, b, 4, 3.8, t[1], 0x03, 6)
    # Hiss!
    for a in range(16):
        if a in (4, 12): psg(3, b, a * .5, 1.4 if a == 12 and b % 2 else .48, 0, 0x02, 2)
        elif not (a == 13 or a == 14) or b % 2 == 0: psg(3, b, a * .5, .48, 0, 0x01, 4 if a % 2 == 0 else 6)
    if b in (9, 17, 25, 37): s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, TOM1), (3.5, TOM1), (4, TOM2), (4.5, TOM2), (5, TOM3), (5.5, TOM3), (6, SNARE), (6.5, SNARE), (7, TOM4), (7.5, SNARE)]
    elif 26 <= b < 30: s = [(0, KICK), (1.5, TOM4), (2, TOM1), (3, KICK), (4, TOM4), (5.5, TOM4), (6, TOM1), (7, TOM2)]
    elif b % 2 == 0: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, TOM4), (4, KICK), (5, KICK), (6, SNARE), (7, TOM4)]
    else: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4.5, KICK), (5.5, TOM4), (6, SNARE), (7.5, SNARE)]
    if b in (2, 10, 18, 30): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
if __name__ == '__main__': song.finish(sys.argv[1])
