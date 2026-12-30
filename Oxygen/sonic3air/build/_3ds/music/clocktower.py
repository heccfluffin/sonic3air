# Wawario's Castle, act 2: the great hall, and the clock that's bigger than the hall. It ticks through the whole song, in sixteenths, and everybody has to keep up with it.
# D minor: big chords that somebody plays with both fists, wheels that turn in circles, a tune that marches up the stairs in full armor and slides down the rail again,
# a quiet moment between the gold heaps with only the wheels and the candles, and his four knocks, which are what the clock strikes. All of it is new, apart from those.
# Writes a file for the game's own sound driver: python3 clocktower.py clocktower.smps
import sys
from songkit import *

song = s = Song(13, 44)                         # 138 beats per minute
v = lambda k, x=False: song.voice(SHARED, k, x)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

PROG = ('Dm Dm|Bb Gm A7 ' +                                             # Both fists
        'Dm Bb Gm A7 Dm F Gm|Edim A7 ' + 'Dm C|A7 Bb F|A7 Gm Dm|Bb Edim|A7 Dm ' +     # Up the stairs, down the rail
        'Bb C F|A7 Dm Gm C|C7 F|Bb Edim|A7 ' +                          # Everything's gold in here
        'Dm Bb Dm C|A7 Gm Dm Edim A7 ' +                                # The clock strikes
        'Gm C F Bb Edim A7 Dm|Bb Edim|A7').split()                      # Through the wheels
assert len(PROG) == song.BARS, len(PROG)
def name(b, a): c = PROG[b % song.BARS].split('|'); return c[-1] if a >= 4 else c[0]
def tones(b, a, low='D4'): return chord(name(b, a), low)[1]
def root(b, a=0): r = chord(name(b, a))[0]; return r + 12 if r < p('F1') else r
def under(b, a, n, times=1):
    for _ in range(times): n = max(x + o for x in tones(b, a) for o in (-24, -12, 0, 12, 24) if x + o <= n - 3)
    return n
def tune(b, text, ins, vol, up=0, short=.94):
    for a, n, l in notes(text): fm(2, b, a, l * short, n + up, ins, vol)
def along(b, text, ins, vol, up=0, short=.9, both=False):
    for a, n, l in notes(text):
        fm(5, b, a, l * short, under(b, a, n + up), ins, vol, 1)
        if both: fm(4, b, a, l * short, under(b, a, n + up, 2), ins, vol, -1)
def pad(b, vol, low='D4', ins=None):
    for h in ((0, 4) if '|' in PROG[b] else (0,)):
        l = 3.8 if '|' in PROG[b] else 7.8; t = tones(b, h, low); fm(4, b, h, l, t[0], ins or STRINGS, vol, -1); fm(5, b, h, l, t[2], ins or STRINGS, vol, 1)

# ----- Both fists
FISTS = ['0D5,.45 .5D5,.45 1D5,1.8 3F5,.45 3.5E5,.45 4D5,.9 5A4,2.4', '0F5,.45 .5F5,.45 1F5,1.8 3A5,.45 3.5G5,.45 4F5,.9 5D5,2.4', '0G5,.45 .5G5,.45 1G5,1.8 3Bb5,.45 3.5A5,.45 4G5,.9 5D5,.9 6G5,.9 7Bb5,.9', '0A5,.9 1A5,.9 2A5,.9 3A5,.9 4C#6,.45 4.5A5,.45 5G5,.45 5.5E5,.45 6C#5,.9 7E5,.9']
for k, x in enumerate(FISTS): tune(k, x, BRASS, -3); along(k, x, BRASS, 1, both=True)

# ----- Up the stairs in full armor
STAIRS = ['0D5,1.8 2E5,.9 3F5,.9 4A5,1.8 6G5,.9 7F5,.9', '0D5,1.8 2F5,.9 3Bb5,.9 4A5,1.4 5.5G5,.45 6F5,.9 7D5,.9', '0G5,1.8 2A5,.9 3Bb5,.9 4D6,1.8 6C6,.9 7Bb5,.9', '0A5,2.8 3G5,.45 3.5F5,.45 4E5,.9 5G5,.9 6C#5,1.8',
          '0D5,1.8 2E5,.9 3F5,.9 4A5,1.8 6D6,.9 7A5,.9', '0C6,1.4 1.5Bb5,.45 2A5,.9 3F5,.9 4C5,.9 5F5,.9 6A5,1.8', '0Bb5,.9 1A5,.45 1.5G5,.45 2D5,1.8 4E5,.9 5G5,.45 5.5Bb5,.45 6D6,1.8', '0C#6,.45 .5A5,.45 1G5,.45 1.5E5,.45 2C#5,.9 3E5,.9 4A5,.45 4.5G5,.45 5E5,.45 5.5C#5,.45 6A4,1.8']
RAIL = ['0F5,.45 .5E5,.45 1D5,.9 2A4,.9 3D5,.9 4F5,.45 4.5G5,.45 5A5,.9 6D6,1.8', '0E6,.45 .5D6,.45 1C6,.9 2G5,.9 3C6,.9 4C#6,.45 4.5D6,.45 5E6,.9 6A5,1.8', '0D6,.45 .5C6,.45 1Bb5,.9 2F5,.9 3Bb5,.9 4A5,.45 4.5Bb5,.45 5D6,.9 6F5,1.8', '0C6,.45 .5Bb5,.45 1A5,.9 2F5,.9 3C5,.9 4C#5,.45 4.5E5,.45 5G5,.9 6A5,1.8',
        '0Bb5,1.4 1.5A5,.45 2G5,.9 3D5,.9 4G5,.45 4.5A5,.45 5Bb5,.9 6D6,1.8', '0A5,1.4 1.5G5,.45 2F5,.9 3D5,.9 4F5,.45 4.5G5,.45 5F5,.9 6D5,1.8', '0Bb5,.9 1G5,.9 2E5,.9 3Bb4,.9 4C#5,.9 5E5,.9 6A5,.9 7C#6,.9', '0D6,2.8 3A5,.45 3.5F5,.45 4D5,.9 5E5,.45 5.5F5,.45 6G5,.45 6.5A5,.45 7Bb5,.45 7.5B5,.45']
for k, x in enumerate(STAIRS): tune(4 + k, x, LEAD, -1); pad(4 + k, 6)
for k, x in enumerate(RAIL): tune(12 + k, x, LEAD, -1); along(12 + k, x, FLUTE if k % 2 else BRASS, 4, both=True)

# ----- Between the gold heaps: he counts it, coin by coin
GOLD = ['0F5,2.8 3G5,.9 4F5,1.8 6D5,.9 7F5,.9', '0E5,2.8 3F5,.9 4G5,1.8 6C5,.9 7E5,.9', '0A5,2.8 3G5,.9 4E5,1.8 6C#5,.9 7E5,.9', '0F5,3.8 5A4,.9 6D5,.9 7F5,.9', '0Bb5,2.8 3A5,.9 4G5,1.8 6D5,.9 7G5,.9', '0E5,1.8 2G5,1.8 4Bb5,1.8 6G5,.9 7E5,.9', '0A5,2.8 3F5,.9 4D6,1.8 6Bb5,.9 7F5,.9', '0G5,1.4 1.5Bb5,.45 2G5,1.8 4E5,.9 5G5,.9 6A5,.9 7C#6,.9']
for k, x in enumerate(GOLD): tune(20 + k, x, STRINGS if k < 4 else LEAD, -4 if k < 4 else -1); pad(20 + k, 6, 'A3')

# ----- The clock strikes four. It always strikes four
STRIKE = ['0D5,.7 1D5,.7 2D5,.7 3D5,.7 4F5,.95 5D5,2.4', '0D5,.7 1D5,.7 2D5,.7 3D5,.7 4Bb5,.95 5F5,1.8 7D5,.8', '0D5,.7 1D5,.7 2D5,.7 3D5,.7 4F5,.95 5D5,1.8 7A5,.8', '0G5,.7 1G5,.7 2E5,.7 3G5,.7 4A5,.95 5E5,1.8 7C#5,.8',
          '0D5,.7 1D5,.7 2D5,.7 3D5,.7 4G5,.95 5Bb5,1.8 7G5,.8', '0F5,.7 1F5,.7 2D5,.7 3F5,.7 4A5,.95 5D6,1.8 7A5,.8', '0Bb5,.7 1G5,.7 2Bb5,.7 3G5,.7 4E5,.95 5G5,1.4 6.5F5,.45 7E5,.8', '0A5,.45 .5G5,.45 1E5,.45 1.5C#5,.45 2E5,.45 2.5G5,.45 3A5,.9 4C#6,.7 5C#6,.7 6C#6,.7 7C#6,.7']
for k, x in enumerate(STRIKE): tune(28 + k, x, BRASS, -3); along(28 + k, x, BRASS, 2, both=True)

# ----- Through the wheels, before they close
WHEELS = ['0D6,.45 .5Bb5,.45 1G5,.9 2D5,.45 2.5G5,.45 3Bb5,.9 4D6,1.8 6Bb5,.9 7G5,.9', '0C6,.45 .5G5,.45 1E5,.9 2C5,.45 2.5E5,.45 3G5,.9 4C6,1.8 6G5,.9 7E5,.9', '0C6,.45 .5A5,.45 1F5,.9 2C5,.45 2.5F5,.45 3A5,.9 4C6,1.8 6A5,.9 7F5,.9', '0Bb5,.45 .5F5,.45 1D5,.9 2Bb4,.45 2.5D5,.45 3F5,.9 4Bb5,1.8 6F5,.9 7D5,.9',
          '0Bb5,.45 .5G5,.45 1E5,.9 2Bb4,.45 2.5E5,.45 3G5,.9 4Bb5,1.8 6G5,.9 7E5,.9', '0A5,.45 .5E5,.45 1C#5,.9 2A4,.45 2.5C#5,.45 3E5,.9 4A5,.9 5G5,.9 6E5,.9 7C#5,.9', '0D5,.7 1D5,.7 2D5,.7 3D5,.7 4F5,.95 5D5,1.8 7F5,.8', '0G5,.7 1G5,.7 2Bb5,.7 3G5,.7 4A5,.45 4.5G5,.45 5E5,.45 5.5C#5,.45 6A4,.7 7C#5,.7']
for k, x in enumerate(WHEELS): tune(36 + k, x, LEAD if k < 6 else BRASS, -1 if k < 6 else -3); along(36 + k, x, STRINGS if k < 6 else BRASS, 2, both=True)

# ----- The wheels: always in circles, and the clock under them, tick and tock
for b in range(song.BARS):
    for k in range(16):
        a = k / 2; t = tones(b, a); up = t + [t[1] + 12, t[2] + 12]
        order = (0, 1, 2, 3, 4, 3, 2, 1) if b % 2 == 0 else (4, 3, 2, 1, 0, 1, 2, 3)
        if b >= 4: fm(3, b, a, .48, up[order[k % 8]] + 12, BELLS if 20 <= b < 28 else PLUCK, (0x08 if 20 <= b < 28 else 0x07) + (0 if k % 4 == 0 else 3), 1 if k % 4 < 2 else -1)
        elif k % 2 == 0: fm(3, b, a, .9, up[order[k // 2 % 8]] + 12, BELLS, 0x08, 1)
    for a in range(8):
        t = tones(b, a); psg(1, b, a, .3, t[3] + 24 if a % 2 == 0 else t[1] + 24, 2, 5)
        if a % 2: psg(2, b, a, .5, t[2] + 12, 3, 4)

# ----- The bass: up and down in octaves like a pendulum, and it takes the stairs to the next bar
for b in range(song.BARS):
    r, q, nx = root(b), root(b, 4), root(b + 1); fifth = 6 if name(b, 4).endswith('dim') else 7
    if b < 4: line = [(0, r, .45), (.5, r, .45), (1, r, 1.8), (3, r + 12, .45), (3.5, r + 12, .45), (4, q, .9), (5, q, .9), (6, q + 12, .9), (7, nx - 1 if nx > q else nx + 1, .8)]
    elif 20 <= b < 28: line = [(0, r, 1.8), (2, r + 12, .8), (3, r, .8), (4, q, 1.8), (6, q + 12, .8), (7, nx - 1 if nx > q else nx + 1, .8)]
    else:
        line = [(a, (r if a < 4 else q) + (0, 0, 12, 0, 0, 0, 12, 0)[a], .85) for a in range(6)] + [(6, q + fifth, .85), (7, nx - 1 if nx > q else nx + 1, .85)]
        if b % 2: line = [(0, r, .45), (.5, r, .45)] + line[1:]
        if b >= 36: line = [(a / 2, (r if a < 8 else q) + (0, 0, 12, 0)[a % 4], .42) for a in range(14)] + [(7, nx - 1 if nx > q else nx + 1, .8)]
    for a, n, l in line: fm(1, b, a, l, n + (12 if n < p('E1') else 0), BASS, -3)

# ----- The drums
for b in range(song.BARS):
    if b < 4: hits = [(0, CRASH if b == 0 else KICK), (.5, KICK), (1, KICK), (3, SNARE), (3.5, SNARE), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)]
    elif 20 <= b < 24: hits = [(0, KICK), (2, SNARE), (4, KICK), (5, KICK), (6, SNARE)]
    elif 28 <= b < 36: hits = [(0, KICK), (1, KICK), (2, KICK), (3, KICK), (4, SNARE), (5, KICK), (6, SNARE), (7, KICK), (7.5, SNARE)]
    elif b >= 36: hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)] + ([(6.5, KICK), (7.5, SNARE)] if b % 2 else [])
    else: hits = [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, KICK), (1, KICK), (2, SNARE), (3.5, KICK), (4, KICK), (5, KICK), (6, SNARE), (7.5, SNARE)]
    if b in (3, 11, 19, 27, 35, 43): hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    if b in (4, 12, 20, 28, 36): hits = [(0, CRASH)] + hits[1:]
    for a, n in sorted(dict(hits).items()): drum(b, a, n)
    for k in range(16): psg(3, b, k / 2, .4, 0, 2 if k % 4 == 2 and b >= 4 else 1, 2 if k % 4 == 2 else 3 if k % 2 == 0 else 6)
# A bit more room, so nothing gets cut off when they all play at once, and the drums stay in front
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + (7 if k == 1 else 6 if ins == BRASS else 5), pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
for k in (1, 2): s.PSG[k] = [(t, l, n, env, min(vol + 1, 14), pan, x) for t, l, n, env, vol, pan, x in s.PSG[k]]
if __name__ == '__main__': song.finish(sys.argv[1])
