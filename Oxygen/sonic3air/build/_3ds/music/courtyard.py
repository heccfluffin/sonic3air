# Wawario's Castle, act 1: the courtyard at night. C minor, 129 beats per minute.
# Somebody sneaks past the hedges, somebody whose sneaking is louder than other people's marching: underneath gallops one low chord that doesn't move from the spot (three, three, three, three,
# two, two: a bow to the castles of old handheld games), above it, sour notes slide around in half steps, and once it slips up a half step itself. And on top, always, he: four knocks, a step up, and back (wawario.py).
# In the middle there's his song with everybody's name in it, and after that the bass climbs down into the cellar, half step by half step, while he keeps knocking on the very same note.
# Writes a file for the game's own sound driver: python3 courtyard.py courtyard.smps
import sys
from songkit import *

song = s = Song(14, 44)
v = lambda k, x=False: song.voice(SHARED, k, x)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
FAIR = song.voice(CARNIVAL, 0, True)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

# With a | there are two chords in a bar, behind a / there's the note the bass stays on
PROG = ('Cm Cm Cm Cm ' +                                                # The gate
        'Cm Cm Cm Cm Db Db Fm/C G7 ' + 'Cm Cm Cm Cm Db Db Fm|Ddim G7 ' +        # Sneaking, his way
        'Cm Cm G7 Cm Cm Cm Eb|Ab G7 ' +                                 # The song with everybody's name in it
        'Cm Cm/Bb Adim Ab Cm/G D7/F# Fm G7 ' +                          # Down into the cellar
        'Cm Ab Fm G7 Cm Ab Fm|Ddim G7').split()                         # And across the drawbridge, with everybody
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

# ----- The gate: first the gallop, then him
tune(1, '4F#5,.45 4.5G5,.45 5F#5,.45 5.5F5,.45 6Eb5,.7 7C5,.7', PLUCK, -1)
for b in (2, 3): x = knocks('C5', 'Eb5', 'G5') if b == 2 else '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4Eb5,.95 5F#5,2.4'; tune(b, x, BRASS, -2); octave(b, x, BRASS, 2)

# ----- Sneaking. He knocks, and something in the hedge answers, a half step off
HEDGE = {1: '0F#5,3.4 3.5G5,.45 4F#5,.9 5F5,.45 5.5Eb5,.45 6C5,1.6', 3: '0G5,3.4 3.5Ab5,.45 4G5,.9 5F#5,.45 5.5F5,.45 6Eb5,1.6', 5: '0Ab5,2.4 2.5G5,.45 3Ab5,.9 4F5,.45 4.5E5,.45 5F5,.9 6Db5,1.6'}
KNOCK = {0: knocks('C5', 'Eb5', 'G5'), 2: knocks('C5', 'Eb5', 'Ab5'), 4: knocks('Db5', 'F5', 'Ab5'), 6: knocks('C5', 'F5', 'Ab5'), 7: '0B4,.7 1B4,.7 2B4,.7 3B4,.7 4D5,.95 5F5,.45 5.5E5,.45 6Eb5,.45 6.5D5,.45 7B4,.9'}
for k in range(8):
    if k in KNOCK: tune(4 + k, KNOCK[k], BRASS, -2); octave(4 + k, KNOCK[k], BRASS, 2)
    else: tune(4 + k, HEDGE[k], LEAD, -1); along(4 + k, HEDGE[k], FLUTE, 5)
# The second time he has been heard, up in the window they laugh, and he knocks right through it
WINDOW = {1: '0F#5,.45 .5G5,.45 1Eb6,.9 2C6,.9 3G5,.9 4F#5,.45 4.5G5,.45 5F#5,.45 5.5F5,.45 6Eb5,.9 7C5,.9', 3: '0G5,.45 .5Ab5,.45 1C6,.9 2Ab5,.9 3G5,.9 4F#5,.45 4.5G5,.45 5F5,.45 5.5F#5,.45 6G5,1.6', 5: '0Ab5,.45 .5G5,.45 1Ab5,.9 2Db6,.9 3Ab5,.9 4G5,.45 4.5F5,.45 5E5,.45 5.5F5,.45 6Db5,1.6'}
AGAIN = {0: knocks('C5', 'Eb5', 'G5'), 2: knocks('C5', 'Eb5', 'Ab5'), 4: knocks('Db5', 'F5', 'Ab5'), 6: '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4F5,.95 5Ab5,.9 6F5,.9 7D5,.9', 7: '0B4,.45 .5D5,.45 1F5,.9 2Ab5,.9 3F5,.9 4D5,.45 4.5F5,.45 5B5,.45 5.5Ab5,.45 6G5,1.6'}
for k in range(8):
    if k in AGAIN: tune(12 + k, AGAIN[k], BRASS, -3); along(12 + k, AGAIN[k], BRASS, 1)
    else: tune(12 + k, WINDOW[k], FAIR, 0); octave(12 + k, KNOCK.get(k - 1).rsplit(' ', 1)[0], BRASS, 1)

# ----- The song with everybody's name in it. In the moonlight, even that is quite pretty
SONG = ['0C5,.8 1C5,.8 2C5,.8 3C5,.8 4Eb5,.95 5C5,2.6', '0C5,.8 1C5,.45 1.5C5,.9 3C5,.45 3.5C5,.45 4Eb5,.95 5C5,1.6 7Eb5,.9', '0D5,.8 1D5,.8 2D5,.8 3D5,.8 4D5,.9 5B4,.9 6D5,.9 7Eb5,.95', '0C5,2.6 4G5,.45 4.5F#5,.45 5G5,.45 5.5Eb5,.45 6C5,1.6',
        '1C5,.8 2C5,1.6 4C5,.8 5C5,.8 6C5,.8 7C5,.8', '1C5,.45 1.5C5,.45 2C5,.8 3C5,1.6 5C5,.8 6Eb5,.8 7F5,.9', '0Eb5,.95 1Eb5,.8 2F5,.8 3G5,1.6 5Ab5,1.6 7G5,.9', '0F5,.45 .5G5,.45 1F5,.9 2D5,.9 3B4,.9 4G5,3.4']
for k, x in enumerate(SONG): tune(20 + k, x, LEAD, -1); along(20 + k, x, STRINGS, 1, both=True)

# ----- Down into the cellar. The bass goes down a half step in each bar, and he doesn't care. He's knocking HERE
CELLAR = [('Eb5', 'G5'), ('G5', 'Eb5'), ('Eb5', 'F#5'), ('Eb5', 'Ab5'), ('G5', 'C6'), ('F#5', 'A5'), ('F5', 'Ab5')]
for k, (step, last) in enumerate(CELLAR): x = knocks('C5', step, last); tune(28 + k, x, BRASS, -3); along(28 + k, x, BRASS, 1)
tune(35, '0B4,.7 1B4,.7 2D5,.7 3D5,.7 4F5,.7 5F5,.7 6Ab5,.7 7B5,.7', BRASS, -3); along(35, '0B4,.7 1B4,.7 2D5,.7 3D5,.7 4F5,.7 5F5,.7 6Ab5,.7 7B5,.7', BRASS, 1)

# ----- Across the drawbridge: what was in the hedge, only fast now, and all the horns knock along
BRIDGE = ['0G5,.45 .5F#5,.45 1G5,.9 2C6,.9 3G5,.9 4Eb5,.45 4.5F5,.45 5F#5,.9 6G5,1.7', '0Ab5,.45 .5G5,.45 1Ab5,.9 2C6,.9 3Eb6,.9 4C6,.45 4.5Ab5,.45 5G5,.9 6Ab5,1.7', '0C6,.45 .5B5,.45 1C6,.9 2Ab5,.9 3F5,.9 4Ab5,.45 4.5G5,.45 5F5,.9 6C5,1.7', '0B4,.45 .5D5,.45 1F5,.45 1.5Ab5,.45 2G5,.9 3F5,.9 4D5,.45 4.5F5,.45 5Ab5,.9 6B5,1.7',
          '0C6,.45 .5B5,.45 1C6,.9 2Eb6,.9 3C6,.9 4G5,.45 4.5F#5,.45 5G5,.9 6Eb5,1.7', '0Ab5,.45 .5G5,.45 1Ab5,.9 2C6,.9 3Ab5,.9 4Eb5,.45 4.5F5,.45 5G5,.9 6Ab5,1.7', '0F5,.45 .5E5,.45 1F5,.9 2Ab5,.9 3C6,.9 4D6,.45 4.5C6,.45 5Ab5,.9 6F5,1.7', '0G5,.7 1G5,.7 2G5,.7 3G5,.7 4B5,.95 5G5,.45 5.5F5,.45 6D5,.45 6.5F5,.45 7G5,.9']
HORNS = [knocks('C5', 'Eb5'), knocks('C5', 'Eb5'), knocks('C5', 'F5'), knocks('B4', 'D5'), knocks('C5', 'Eb5'), knocks('C5', 'Eb5'), knocks('C5', 'F5'), knocks('B4', 'D5')]
for k, x in enumerate(BRIDGE): tune(36 + k, x, LEAD, -1); octave(36 + k, HORNS[k], BRASS, 0, 0)

# ----- The gallop: the bass, and a low horn that bites into it. When he sings or goes down to the cellar, the bass gets feet
for b in range(song.BARS):
    r, q, nx = root(b), root(b, 4), root(b + 1); line = GALLOP
    for a, l in line:
        x = root(b, a); fm(1, b, a, l * .8, x + (12 if x < p('E1') else 0), BASS, -3)
        if a in (0, 3, 6) and not 20 <= b < 28: fm(1, b, a + 1, .4, x + 12, BASS, 1)
    if b % 4 == 3 or b >= 20: s.FM[1] = [e for e in s.FM[1] if e[0] != b * s.BAR + round(7 * s.E8)]; fm(1, b, 7, .45, q + 12, BASS, -2); fm(1, b, 7.5, .45, nx - 1 if nx > q else nx + 1 if nx < q else nx - 1, BASS, -2)
    if not 20 <= b < 28:
        for a, l in GALLOP: fm(4, b, a, l * .7, chug(b, a), BRASS, 5, -1)

# ----- What's plucked, drops that fall from the hedge, and squares like from a very small loudspeaker
for b in range(song.BARS):
    for k in range(8):
        t = tones(b, k); up = t + [t[1] + 12]
        if 20 <= b < 28: fm(3, b, k, .9, up[(0, 2, 3, 4, 3, 2, 3, 1)[k]] + 12, BELLS, 0x09 + (k % 2) * 3, 1)
        elif b >= 4 and k % 2: fm(3, b, k, .5, t[1], POP, 3, 1); fm(3, b, k + .5, .3, t[2], POP, 9, 1)
        elif b >= 4: fm(3, b, k, .8, up[(b + k) % 4] + 12, BELLS, 0x0d, 1)
        if b >= 2 and k % 2: psg(1, b, k, .5, t[2] + 12, 2, 4); psg(2, b, k, .5, t[0] + 12, 2, 5)
        elif b >= 12: psg(1, b, k, .35, t[3] + 12, 2, 7)

# ----- The drums: they gallop, too, and the snare is the one who marches
for b in range(song.BARS):
    if b < 2: hits = [(0, KICK), (1.5, KICK), (3, KICK), (4.5, KICK), (6, KICK), (7, KICK)] + ([(7.5, SNARE)] if b else [])
    elif b < 4: hits = [(0, KICK), (1, KICK), (2, KICK), (3, KICK), (4, SNARE), (6, SNARE), (6.5, SNARE), (7, SNARE)]
    elif 20 <= b < 28: hits = [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE), (7.5, KICK)]
    elif b >= 36: hits = [(0, KICK), (1, SNARE), (1.5, KICK), (2, KICK), (3, SNARE), (4, KICK), (4.5, KICK), (5, SNARE), (6, KICK), (7, SNARE)] + ([(7.5, SNARE)] if b % 2 else [])
    else: hits = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4.5, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4.5, KICK), (6, SNARE), (7, SNARE), (7.5, SNARE)]
    if b in (11, 19, 27, 35, 43): hits = [(0, KICK), (2, SNARE), (3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (7, SNARE), (7.5, SNARE)]
    if b in (4, 12, 20, 28, 36): hits = [(0, CRASH)] + hits[1:]
    for a, n in hits: drum(b, a, n)
    for k in range(16): psg(3, b, k / 2, .4, 0, 2 if k in (4, 12) and b >= 4 else 1, 2 if k in (0, 3, 6, 9, 12, 14) else 6)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + (7 if k == 1 else 6 if ins == BRASS else 5), pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
for k in (1, 2): s.PSG[k] = [(t, l, n, env, min(vol + 1, 14), pan, x) for t, l, n, env, vol, pan, x in s.PSG[k]]
if __name__ == '__main__': song.finish(sys.argv[1])
