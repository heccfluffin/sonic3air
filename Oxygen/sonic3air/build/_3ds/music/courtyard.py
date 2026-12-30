# Wawario's Castle, act 1: the courtyard at night. Somebody tiptoes past the hedges, and everybody who lives in them tiptoes along. C minor, with a swing:
# a bass that sneaks, stops and turns around, a plucked oom-pah, a tune that slides up in half steps whenever a lantern goes out, and his four knocks at the gate.
# All of it is new, apart from the knocks, which are from his own song (wawario.py).
# Writes a file for the game's own sound driver: python3 courtyard.py courtyard.smps
import sys
from songkit import *

song = s = Song(14, 44); song.swing = True      # 129 beats per minute
v = lambda k, x=False: song.voice(SHARED, k, x)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

PROG = ('Cm Cm|G7 Ab G7 ' +                                             # The gate squeaks
        'Cm Fm|G7 Cm Eb|Ab Fm Cm|Ab Ddim G7 ' + 'Cm Fm|G7 Cm Eb|Ab Fm Eb|C7 Fm|G7 Cm ' +      # Past the hedges
        'Ab Eb Fm Cm Ab Bb Eb|C7 Fm|G7 ' +                              # The moon comes out
        'Cm Cm Fm Cm Ab|G7 Cm Fm|G7 Cm ' +                              # The knocks
        'Fm Bb Eb Ab Ddim G7 Cm|Ab Ddim|G7').split()                      # Across the drawbridge, and back to the gate
assert len(PROG) == song.BARS, len(PROG)
def name(b, a): c = PROG[b % song.BARS].split('|'); return c[-1] if a >= 4 else c[0]
def tones(b, a, low='D4'): return chord(name(b, a), low)[1]
def root(b, a=0): r = chord(name(b, a))[0]; return r + 12 if r < p('F1') else r
def under(b, a, n, times=1):
    for _ in range(times): n = max(x + o for x in tones(b, a) for o in (-24, -12, 0, 12, 24) if x + o <= n - 3)
    return n
def tune(b, text, ins, vol, up=0, short=.94):
    for a, n, l in notes(text): fm(2, b, a, l * short, n + up, ins, vol)
def along(b, text, ins, vol, up=0, short=.9):
    for a, n, l in notes(text): fm(5, b, a, l * short, under(b, a, n + up), ins, vol, 1)

# ----- The gate
tune(0, '3C5,.4 3.5D5,.4 4Eb5,1.8 6D5,.4 6.5C#5,.4 7C5,.8', PLUCK, 0); tune(1, '1G4,.4 1.5Ab4,.4 2G4,.8 4B4,.8 5D5,.8 6F5,1.6', PLUCK, 0)
tune(2, '0Eb5,.7 1Eb5,.7 2Eb5,.7 3Eb5,.7 4F5,.95 5Eb5,2.4', BRASS, 2); along(2, '0Eb5,.7 1Eb5,.7 2Eb5,.7 3Eb5,.7 4F5,.95 5Eb5,2.4', BRASS, 6)
tune(3, '0D5,.4 .5Eb5,.4 1D5,.8 3B4,.4 3.5C5,.4 4B4,.8 5G4,.8 6A4,.8 7B4,.8', LEAD, 0)

# ----- Past the hedges: three steps, stop, look around. The second time, the flutes in the hedge do it too
SNEAK = ['0C5,.7 1D5,.7 2Eb5,1.4 4G5,.95 5F5,.45 5.5Eb5,.45 6D5,.8 7Eb5,.45 7.5D5,.45', '0C5,1.4 2Ab4,.8 3C5,.8 4B4,.95 5D5,.45 5.5F5,.45 6D5,1.6', '0Eb5,.7 1D5,.7 2C5,1.4 4G4,.95 5C5,.45 5.5D5,.45 6Eb5,.8 7C5,.8', '0Bb4,.7 1Eb5,.7 2G5,1.4 4Ab5,.95 5G5,.45 5.5Eb5,.45 6C5,1.6',
         '0F5,.7 1E5,.45 1.5F5,.45 2Ab5,1.4 4G5,.45 4.5F5,.45 5C5,.8 6F5,.8 7Ab5,.8', '0G5,1.4 2Eb5,.8 3C5,.8 4Eb5,.95 5C5,.45 5.5Bb4,.45 6Ab4,1.6', '0Ab4,.45 .5B4,.45 1D5,.8 2F5,1.4 4Ab5,.95 5F5,.45 5.5D5,.45 6B4,.8 7D5,.8', '0G4,.7 1Ab4,.7 2A4,.7 3Bb4,.7 4B4,.95 5D5,.45 5.5F5,.45 6G5,1.6']
for k, x in enumerate(SNEAK): tune(4 + k, x, LEAD, -1)
END = {4: '0F5,.7 1E5,.45 1.5F5,.45 2Ab5,1.4 4C6,.95 5Ab5,.8 6F5,.8 7Ab5,.8', 5: '0G5,1.4 2Bb5,.8 3G5,.8 4E5,.95 5G5,.45 5.5Bb5,.45 6C6,1.6', 6: '0Ab5,.7 1G5,.7 2F5,.7 3Ab5,.7 4G5,.95 5F5,.45 5.5D5,.45 6B4,.8 7D5,.8', 7: '0C5,2.4 4G5,.45 4.5F#5,.45 5G5,.8 6C6,1.6'}
for k in range(8): x = END.get(k, SNEAK[k]); tune(12 + k, x, LEAD, -1); along(12 + k, x, FLUTE, 3)

# ----- The moon comes out from behind the curtain: for a moment, it's really quite pretty here
MOON = ['0C5,2.8 3Eb5,.8 4Ab5,2.6 7G5,.8', '0G5,3.6 4Eb5,.8 5F5,.8 6G5,.8 7Bb5,.8', '0Ab5,2.8 3G5,.8 4F5,2.6 7C5,.8', '0Eb5,3.6 4C5,.8 5D5,.8 6Eb5,.8 7G5,.8', '0C6,2.8 3Bb5,.8 4Ab5,1.8 6Eb5,.8 7Ab5,.8', '0Bb5,2.8 3Ab5,.8 4F5,1.8 6D5,.8 7F5,.8', '0G5,2.6 3Bb5,.8 4G5,1.4 5.5E5,.45 6C5,.8 7E5,.8', '0F5,1.4 1.5G5,.45 2Ab5,1.8 4G5,.7 5F5,.7 6D5,.7 7B4,.7']
for k, x in enumerate(MOON): tune(20 + k, x, STRINGS, -4); along(20 + k, x, STRINGS, 1)

# ----- Knock, knock, knock, knock. And who's laughing up there in the window?
KNOCK = ['0C5,.7 1C5,.7 2C5,.7 3C5,.7 4Eb5,.95 5C5,1.6', '0G5,.45 .5F#5,.45 1G5,.8 2Eb5,.8 3C5,.8 4D5,.45 4.5Eb5,.45 5F#5,.8 6G5,1.4', '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4F5,.95 5C5,1.6', '0G5,.45 .5F#5,.45 1G5,.8 2C6,.8 3G5,.8 4F#5,.45 4.5G5,.45 5Eb5,.8 6C5,1.4',
         '0Eb5,.7 1Eb5,.7 2Eb5,.7 3Eb5,.7 4F5,.95 5D5,1.6', '0G5,.45 .5F#5,.45 1G5,.8 2Eb5,.8 3C5,.8 4B4,.45 4.5C5,.45 5Eb5,.8 6G5,1.4', '0Ab5,.7 1Ab5,.7 2F5,.7 3Ab5,.7 4G5,.95 5F5,.45 5.5D5,.45 6B4,.8 7G4,.8', '0C5,.95 1G4,.8 2C5,.8 4G5,.45 4.5F#5,.45 5F5,.45 5.5E5,.45 6Eb5,.45 6.5D5,.45 7C5,.8']
for k, x in enumerate(KNOCK): tune(28 + k, x, BRASS if k % 2 == 0 else LEAD, 0 if k % 2 == 0 else -1); along(28 + k, x, BRASS if k % 2 == 0 else FLUTE, 4)

# ----- Across the drawbridge, faster than it's safe
BRIDGE = ['0Ab5,.7 1G5,.7 2F5,.7 3C5,.7 4F5,.8 5Ab5,.8 6C6,1.6', '0Bb5,.7 1Ab5,.7 2F5,.7 3D5,.7 4F5,.8 5Bb5,.8 6D6,1.6', '0G5,.7 1F5,.7 2Eb5,.7 3Bb4,.7 4Eb5,.8 5G5,.8 6Bb5,1.6', '0C6,.7 1Bb5,.7 2Ab5,.7 3Eb5,.7 4Ab5,.8 5C6,.8 6Eb6,1.6',
          '0D6,1.4 1.5C6,.45 2Ab5,.8 3F5,.8 4D5,.45 4.5F5,.45 5Ab5,.8 6D6,1.4', '0B5,1.4 1.5Ab5,.45 2G5,.8 3F5,.8 4D5,.45 4.5F5,.45 5G5,.8 6B5,1.4', '0C6,.7 1C6,.7 2C6,.7 3C6,.7 4Eb6,.95 5C6,1.6 7Ab5,.8', '0F5,.45 .5Ab5,.45 1F5,.45 1.5D5,.45 2B4,.8 3Ab4,.8 4G4,.7 5A4,.7 6B4,.7 7D5,.7']
for k, x in enumerate(BRIDGE): tune(36 + k, x, LEAD if k < 6 else BRASS, -1); along(36 + k, x, STRINGS if k < 6 else BRASS, 2)

# ----- The bass sneaks: down on one, a pause, up the chord on its toes, and it always slides into the next bar by a half step
for b in range(song.BARS):
    r, q, nx = root(b), root(b, 4), root(b + 1); two = '|' in PROG[b]; third = 3 if name(b, 0)[1:].lstrip('b') in ('m', 'dim') else 4
    if b < 4: line = ((0, r, .9), (2, r + 12, .4), (3, r, .4), (4, q, .9), (6, q + 12, .4), (7, nx + 1 if b < 3 else nx - 1, .7))
    elif 20 <= b < 28: line = ((0, r, 1.4), (1.5, r, .45), (2, r + 7, .9), (3, r + 12, .9), (4, q, 1.4), (5.5, q, .45), (6, q + 12, .9), (7, nx - 1 if nx > q else nx + 1, .8))
    elif two: line = ((0, r, .8), (1, r, .4), (2, r + 12, .8), (3, r + 7, .7), (4, q, .8), (5, q, .4), (6, q + 12, .8), (7, nx - 1 if nx > q else nx + 1, .8))
    else: line = ((0, r, .8), (1, r, .4), (2, r + 7, .8), (3, r, .4), (3.5, r + 12, .4), (4, r, .8), (5, r + third, .7), (6, r + 7 - (name(b, 0)[-3:] == 'dim'), .7), (7, nx - 1 if nx > r else nx + 1, .8))
    for a, n, l in line: fm(1, b, a, l, n + (12 if n < p('E1') else 0), BASS, -3)

# ----- What's plucked: the oom-pah. And bells like drops from the hedge
for b in range(song.BARS):
    for a in (1, 3, 5, 7):
        t = tones(b, a); fm(4, b, a, .55, t[1], POP, 1, -1); fm(4, b, a + .5, .3, t[2], POP, 8, -1)
        psg(1, b, a, .5, t[2] + 12, 2, 4); psg(2, b, a, .5, t[0] + 12, 2, 5)
    for k in range(8):
        t = tones(b, k); up = t + [t[1] + 12]
        if 20 <= b < 28: fm(3, b, k, .9, up[(0, 2, 3, 4, 3, 2, 3, 1)[k]] + 12, BELLS, 0x08 + (k % 2) * 3, 1)
        elif b >= 4 and k in ((1.0, 3, 6) if b % 2 else (0, 3, 5, 6)): fm(3, b, k, .8, up[(b + k) % 4] + 12, BELLS, 0x0c + (k % 2) * 3, 1)
        elif b >= 36: fm(3, b, k, .8, up[k % 4] + 12, BELLS, 0x0c, 1)
    if b < 4:
        for a in (0, 4):
            t = tones(b, a); fm(3, b, a, 3.7, t[3], STRINGS, 0x08, 1)
            if b < 2: fm(5, b, a, 3.7, t[1], STRINGS, 0x08, -1)

# ----- The drums: a march for somebody with short legs
for b in range(song.BARS):
    if b < 2: hits = [(0, KICK), (2, KICK), (4, KICK), (6, KICK)] + ([(7, SNARE), (7.5, SNARE)] if b else [])
    elif b == 3: hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, TOM1), (5, TOM2), (6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    else:
        hits = [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE), (7.5, KICK)] if b % 2 == 0 else [(0, KICK), (2, SNARE), (3.5, KICK), (4, KICK), (5, KICK), (6, SNARE), (7, SNARE), (7.5, SNARE)]
        if 28 <= b < 36 and b % 2 == 0: hits = [(0, KICK), (1, KICK), (2, KICK), (3, KICK), (4, SNARE), (6, SNARE), (7, KICK)]
        if b >= 36: hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)] + ([(7.5, SNARE)] if b % 2 else [])
        if b in (11, 19, 27, 35, 43): hits = [(0, KICK), (2, SNARE), (3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (7, SNARE), (7.5, SNARE)]
        if b in (4, 12, 20, 28, 36): hits = [(0, CRASH)] + hits[1:]
    for a, n in hits: drum(b, a, n)
    for k in range(16):
        if k % 2 == 0 or b >= 4: psg(3, b, k / 2, .4, 0, 2 if k % 4 == 2 and b >= 4 else 1, 2 if k % 4 == 2 else 4 if k % 2 == 0 else 7)
# A bit more room, so nothing gets cut off when they all play at once, and the drums stay in front
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + (7 if k == 1 else 6 if ins == BRASS else 5), pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
for k in (1, 2): s.PSG[k] = [(t, l, n, env, min(vol + 1, 14), pan, x) for t, l, n, env, vol, pan, x in s.PSG[k]]
if __name__ == '__main__': song.finish(sys.argv[1])
