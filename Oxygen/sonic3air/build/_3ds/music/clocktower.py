# Wawario's Castle, act 2: the great hall, and the clock that's bigger than the hall. D minor, 138 beats per minute.
# It ticks in sixteenths through the whole song, and what it strikes are his knocks (wawario.py): four times, a step up, and back. Every line begins with them, and then the tune
# marches up the stairs in full armor. In the middle, among the gold heaps, a music box has learned his song. After that somebody winds up the clock too far: in each bar, the knocks are
# a half step higher, until the spring jumps out. The low chord gallops along, as in the courtyard.
# Writes a file for the game's own sound driver: python3 clocktower.py clocktower.smps
import sys
from songkit import *

song = s = Song(13, 44)
v = lambda k, x=False: song.voice(SHARED, k, x)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
FAIR = song.voice(CARNIVAL, 0, True)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

# With a | there are two chords in a bar, behind a / there's the note the bass stays on
PROG = ('Dm Dm Bb A7 ' +                                                # The clock strikes four. It always strikes four
        'Dm Dm Bb C Dm Dm|Bb Gm A7 ' + 'Dm F Bb C Dm Bb Edim|A7 Dm ' +  # Up the stairs
        'Dm Dm A7 Dm Dm Dm F|Bb A7 ' +                                  # The music box
        'Dm Eb Edim F D7/F# Gm G#dim A7 ' +                             # Wound up too far
        'Dm Bb C F Gm Dm Edim|A7 Dm|A7').split()                        # And the whole hall
assert len(PROG) == song.BARS, len(PROG)
def name(b, a): c = PROG[b % song.BARS].split('|'); return c[-1] if a >= 4 else c[0]
def tones(b, a, low='D4'): return chord(name(b, a).split('/')[0], low)[1]
def root(b, a=0):
    n = name(b, a); r = chord(n.split('/')[-1] if '/' in n else n)[0]
    return r + 12 if r < p('E1') else r
def chug(b, a):                         # What the low horn hammers above the bass: the nearest note of the chord that's a fourth or more above it
    r = root(b, a) + 12; return min(x + o for x in tones(b, a) for o in (-36, -24, -12, 0) if x + o >= r + 5)
def under(b, a, n, times=1):
    for _ in range(times): n = max(x + o for x in tones(b, a) for o in (-36, -24, -12, 0, 12, 24) if x + o <= n - 3)
    return n
def tune(b, text, ins, vol, up=0, short=.94):
    for a, n, l in notes(text): fm(2, b, a, l * short, n + up, ins, vol)
def along(b, text, ins, vol, up=0, short=.9, both=False):
    for a, n, l in notes(text):
        fm(5, b, a, l * short, under(b, a, n + up), ins, vol, 1)
        if both: fm(4, b, a, l * short, under(b, a, n + up, 2), ins, vol, -1)
def octave(b, text, ins, vol, up=-12):
    for a, n, l in notes(text): fm(5, b, a, l * .92, n + up, ins, vol, 1)
# His knocks, on any note: four times, a step up, and back. The last one's where he looks next
def knocks(n, step, last=None): return '0%s,.7 1%s,.7 2%s,.7 3%s,.7 4%s,.95 5%s,%s' % (n, n, n, n, step, n, '1.7 7%s,.9' % last if last else '2.4')
GALLOP = ((0, 1.2), (1.5, 1.2), (3, 1.2), (4.5, 1.2), (6, .8), (7, .8))


# ----- The clock strikes four
tune(0, knocks('D5', 'F5', 'A5'), BRASS, -3); octave(0, knocks('D5', 'F5', 'A5'), BRASS, 0); tune(1, knocks('D5', 'F5', 'G#5'), BRASS, -3); octave(1, knocks('D5', 'F5', 'G#5'), BRASS, 0)
tune(2, knocks('F5', 'Bb5', 'D6'), BRASS, -3); along(2, knocks('F5', 'Bb5', 'D6'), BRASS, 1); x = '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4G5,.95 5C#5,.45 5.5E5,.45 6G5,.45 6.5A5,.45 7C#6,.9'; tune(3, x, BRASS, -3); along(3, x, BRASS, 1)

# ----- Up the stairs: he knocks, and the armor marches
STAIRS = [knocks('D5', 'F5', 'A5'), '0D6,1.8 2C6,.45 2.5Bb5,.45 3A5,.9 4F5,.9 5G5,.9 6A5,1.8', knocks('D5', 'F5', 'Bb5'), '0C6,1.8 2Bb5,.45 2.5A5,.45 3G5,.9 4E5,.9 5F5,.9 6G5,1.8',
          knocks('D5', 'F5', 'A5'), '0F6,1.8 2E6,.45 2.5D6,.45 3A5,.9 4Bb5,.9 5D6,.9 6F5,1.8', '0G5,.7 1G5,.7 2G5,.7 3G5,.7 4Bb5,.95 5G5,.9 6D6,.9 7Bb5,.9', '0A5,.45 .5G#5,.45 1A5,.9 2C#6,.9 3A5,.9 4E6,.45 4.5D#6,.45 5E6,.9 6C#6,.9 7A5,.9']
for k, x in enumerate(STAIRS):
    his = k in (0, 2, 4, 6); tune(4 + k, x, BRASS if his else LEAD, -3 if his else -1)
    (octave(4 + k, x, BRASS, 0) if his else along(4 + k, x, FLUTE, 4))
# The second time around, the armor has understood it, too, and they do it together
RAIL = [knocks('D5', 'F5', 'A5'), knocks('F5', 'A5', 'C6'), '0D6,.7 1D6,.7 2Bb5,.7 3D6,.7 4F6,.95 5D6,.9 6Bb5,.9 7F5,.9', '0E6,.7 1E6,.7 2C6,.7 3E6,.7 4G5,.95 5C6,.9 6E6,.9 7C6,.9',
        '0D6,.45 .5C#6,.45 1D6,.9 2A5,.9 3F5,.9 4G#5,.45 4.5A5,.45 5D6,.9 6A5,1.8', '0D6,.45 .5C6,.45 1Bb5,.9 2F5,.9 3Bb5,.9 4A5,.45 4.5Bb5,.45 5D6,.9 6F5,1.8', '0G5,.7 1G5,.7 2G5,.7 3G5,.7 4A5,.95 5G5,.9 6E5,.9 7C#5,.9', '0D5,.7 1D5,.7 2D5,.7 3D5,.7 4F5,.95 5D5,2.6']
for k, x in enumerate(RAIL):
    his = k in (0, 1, 2, 3, 6, 7); tune(12 + k, x, BRASS if his else FAIR, -3 if his else 0); (along(12 + k, x, BRASS, 1) if his else octave(12 + k, knocks('A4', 'D5') if k == 4 else knocks('Bb4', 'D5'), BRASS, 1, 0))

# ----- Among the gold heaps: a music box that plays his song. It's not quite sure about the half steps
SONG = ['0D5,.8 1D5,.8 2D5,.8 3D5,.8 4F5,.95 5D5,2.6', '0D5,.8 1D5,.45 1.5D5,.9 3D5,.45 3.5D5,.45 4F5,.95 5D5,1.6 7F5,.9', '0E5,.8 1E5,.8 2E5,.8 3E5,.8 4E5,.9 5C#5,.9 6E5,.9 7F5,.95', '0D5,2.6 4G#5,.45 4.5A5,.45 5G#5,.45 5.5A5,.45 6D5,1.6',
        '1D5,.8 2D5,1.6 4D5,.8 5D5,.8 6D5,.8 7D5,.8', '1D5,.45 1.5D5,.45 2D5,.8 3D5,1.6 5D5,.8 6F5,.8 7G5,.9', '0F5,.95 1F5,.8 2G5,.8 3A5,1.6 5Bb5,1.6 7A5,.9', '0G5,.45 .5A5,.45 1G5,.9 2E5,.9 3C#5,.9 4A5,3.4']
for k, x in enumerate(SONG):
    tune(20 + k, x, BELLS if k < 4 else LEAD, -4 if k < 4 else -1, 12 if k < 4 else 0); along(20 + k, x, FLUTE if k < 4 else STRINGS, 3 if k < 4 else 1, 0, .9, True)

# ----- Wound up too far: in each bar a half step higher
WIND = [('D5', 'F5', 'A5'), ('Eb5', 'G5', 'Bb5'), ('E5', 'G5', 'Bb5'), ('F5', 'A5', 'C6'), ('F#5', 'A5', 'C6'), ('G5', 'Bb5', 'D6'), ('G#5', 'B5', 'D6')]
for k, w in enumerate(WIND): x = knocks(*w); tune(28 + k, x, BRASS, -3); along(28 + k, x, BRASS, 1); 
x = '0A5,.45 .5A5,.45 1A5,.45 1.5A5,.45 2C#6,.45 2.5C#6,.45 3E6,.9 4E6,.45 4.5D6,.45 5C#6,.45 5.5Bb5,.45 6A5,.45 6.5G5,.45 7E5,.9'; tune(35, x, BRASS, -3); along(35, x, BRASS, 1)

# ----- The whole hall: the armor in front, his knocks in all the horns
HALL = ['0A5,1.4 1.5D6,.45 2F6,.9 3E6,.9 4D6,.9 5A5,.9 6F5,1.8', '0Bb5,1.4 1.5D6,.45 2F6,.9 3D6,.9 4C6,.45 4.5Bb5,.45 5F5,.9 6Bb5,1.8', '0G5,1.4 1.5C6,.45 2E6,.9 3D6,.9 4C6,.9 5G5,.9 6E5,1.8', '0A5,1.4 1.5C6,.45 2F6,.9 3C6,.9 4Bb5,.45 4.5A5,.45 5F5,.9 6A5,1.8',
        '0Bb5,1.4 1.5A5,.45 2G5,.9 3Bb5,.9 4D6,.9 5Bb5,.9 6G5,1.8', '0A5,1.4 1.5G#5,.45 2A5,.9 3D6,.9 4F6,.9 5D6,.9 6A5,1.8', '0G5,.7 1G5,.7 2E5,.7 3G5,.7 4Bb5,.95 5A5,.9 6G5,.9 7C#6,.9', '0D6,.7 1D6,.7 2D6,.7 3D6,.7 4E6,.45 4.5C#6,.45 5A5,.45 5.5G5,.45 6E5,.45 6.5G5,.45 7C#6,.9']
HORNS = [knocks('D5', 'F5'), knocks('D5', 'F5'), knocks('C5', 'E5'), knocks('C5', 'F5'), knocks('D5', 'G5'), knocks('D5', 'F5')]
for k, x in enumerate(HALL):
    tune(36 + k, x, LEAD if k < 6 else BRASS, -1 if k < 6 else -3)
    if k < 6: octave(36 + k, HORNS[k], BRASS, 0, 0)
    else: along(36 + k, x, BRASS, 1)

# ----- The wheels: always in circles, and the clock above them, tick and tock
for b in range(song.BARS):
    for k in range(16):
        a = k / 2; t = tones(b, a); up = t + [t[1] + 12, t[2] + 12]
        order = (0, 1, 2, 3, 4, 3, 2, 1) if b % 2 == 0 else (4, 3, 2, 1, 0, 1, 2, 3)
        if b >= 4 and not 20 <= b < 24: fm(3, b, a, .48, up[order[k % 8]] + 12, PLUCK, 0x07 + (0 if k % 4 == 0 else 3), 1 if k % 4 < 2 else -1)
        elif k % 2 == 0: fm(3, b, a, .9, up[order[k // 2 % 8]] + 12, PLUCK, 0x08, 1)
    for a in range(8):
        t = tones(b, a); psg(1, b, a, .3, t[3] + 24 if a % 2 == 0 else t[1] + 24, 2, 5)
        if a % 2: psg(2, b, a, .5, t[2] + 12, 3, 4)

# ----- The gallop: the bass, and a low horn that bites into it. Up the stairs, the bass takes the octaves in between
for b in range(song.BARS):
    q, nx = root(b, 4), root(b + 1); quiet = 20 <= b < 28
    if quiet: line = [(0, root(b), 1.8), (2, root(b) + 12, .8), (3, root(b), .8), (4, q, 1.8), (6, q + 12, .8), (7, nx - 1 if nx > q else nx + 1 if nx < q else q + 7, .8)]
    else:
        line = []
        for a, l in GALLOP: line.append((a, root(b, a), l * .8))
        for a in (1, 2.5, 4): line.append((a, root(b, a) + 12, .45))
        line = [x for x in line if x[0] != 7] + [(7, q + 12, .45), (7.5, nx - 1 if nx >= q else nx + 1, .45)]
    for a, n, l in line: fm(1, b, a, l, n + (12 if n < p('E1') else 0), BASS, -3)
    if not quiet:
        for a, l in GALLOP: fm(4, b, a, l * .7, chug(b, a), BRASS, 5, -1)

# ----- The drums: iron boots
for b in range(song.BARS):
    if b < 4: hits = [(0, KICK), (1, KICK), (2, KICK), (3, KICK), (4, SNARE), (6, SNARE), (7, KICK)] if b != 3 else [(0, KICK), (1, KICK), (2, KICK), (3, KICK), (4, SNARE), (5, TOM1), (5.5, TOM1), (6, TOM2), (6.5, TOM2), (7, SNARE), (7.5, SNARE)]
    elif 20 <= b < 24: hits = [(0, KICK), (4, KICK)] + ([(6, SNARE), (7, SNARE)] if b == 23 else [])
    elif 24 <= b < 28: hits = [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE), (7.5, KICK)]
    elif 28 <= b < 35: hits = [(0, KICK), (1, KICK), (2, KICK), (3, KICK), (4, SNARE), (5, KICK), (6, SNARE), (7, SNARE)] + ([(7.5, SNARE)] if b >= 32 else [])
    else: hits = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4.5, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4, KICK), (5, SNARE), (6, SNARE), (7, KICK), (7.5, SNARE)]
    if b in (11, 19, 27, 35, 43): hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    if b in (0, 4, 12, 24, 28, 36): hits = [(0, CRASH)] + hits[1:]
    for a, n in hits: drum(b, a, n)
    for k in range(16):
        if not 20 <= b < 24 or k % 2 == 0: psg(3, b, k / 2, .4, 0, 2 if k in (4, 12) else 1, 2 if k % 4 == 0 else 4 if k % 2 == 0 else 7)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + (7 if k == 1 else 6 if ins == BRASS else 5), pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
for k in (1, 2): s.PSG[k] = [(t, l, n, env, min(vol + 1, 14), pan, x) for t, l, n, env, vol, pan, x in s.PSG[k]]
if __name__ == '__main__': song.finish(sys.argv[1])
