# Frostpine Zone, act 2: the ice cave below the forest. C minor. It starts with drops and a cold wind, and whoever keeps running wakes up the rest of it.
# It nods to "Northern Hemispheres" from Donkey Kong Country: the four notes that creep around below its beginning do that here as well, and the slow climb of
# its strings leads into the last part, three times as fast. The rest of it is new.
# Writes a file for the game's own sound driver: python3 icecave.py icecave.smps
from songkit import *

song = Song(14, 40)                       # 129 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS, PLUCK = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1), v(0x12)
UP[CITY] = UP[BELLS] = -12                # Those sound an octave higher than they're written
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

CH = {'Cm': ('C2', 'Eb4 G4 C5 D5'), 'Ab': ('Ab1', 'Eb4 G4 C5 Eb5'), 'G': ('G1', 'D4 G4 B4 F5'), 'Bb': ('Bb1', 'D4 F4 Bb4 C5'), 'Fm': ('F2', 'C4 F4 Ab4 G5'),
      'Db': ('C#2', 'F4 Ab4 C5 Eb5'), 'Eb': ('Eb2', 'Eb4 G4 Bb4 F5'), 'Gs': ('G1', 'C4 D4 G4 C5')}
PROG = ('Cm Cm Cm Cm ' + 'Cm Cm Ab G Cm Bb Ab G ' + 'Fm Cm Db Gs Fm Cm Ab G ' + 'Cm Eb Bb Fm Cm Eb Ab G ' + 'Cm Cm Db Db ' + 'Cm Eb Bb Fm Ab Bb Gs G').split()
assert len(PROG) == song.BARS
bass = lambda b: p(CH[PROG[b % song.BARS]][0])
tones = lambda b: [p(x) for x in CH[PROG[b % song.BARS]][1].split()]
quiet = lambda b: b < 4 or 28 <= b < 32

# ----- Drops: they fall from the ceiling, each into its own puddle. Never quite together with the beat
for b in range(song.BARS):
    t = tones(b); t = t + [t[0] + 12, t[1] + 12]
    if b % 2 == 0: g = [(0, 4), (.75, 2), (1.5, 5), (3, 3), (3.75, 1), (4.5, 4), (6, 2), (6.75, 5)]
    else: g = [(0, 3), (.75, 5), (1.5, 1), (3, 4), (4.5, 2), (5.25, 4), (6, 5), (7.5, 3)]
    for k, (a, i) in enumerate(g):
        fm(4, b, a, .7, t[i] + 12, BELLS, (0x07 if quiet(b) else 0x0a) + (k % 3) * 2, (-1, 1, 0)[k % 3])

# ----- The wind, and what it sings
A = {0: '0G4,2.9 3C5,.95 4D5,.95 5Eb5,2.8', 1: '0D5,1.9 2C5,1.9 4G4,3.8', 2: '0Ab4,2.9 3C5,.95 4Eb5,.95 5F5,2.8', 3: '0G5,1.9 2F5,.95 3Eb5,.95 4D5,3.8',
     4: '0Eb5,2.9 3G5,.95 4C6,1.9 6Bb5,1.9', 5: '0Bb5,.95 1Ab5,.95 2F5,1.9 4D5,1.9 6F5,1.9', 6: '0Eb5,1.9 2C5,1.9 4Ab5,1.9 6G5,.95 7F5,.95', 7: '0G5,5.8 6F5,.45 6.5Eb5,.45 7D5,.95'}
B = {0: '0C5,.95 1F5,.95 2Ab5,1.4 3.5G5,.45 4F5,1.9 6C5,1.9', 1: '0Eb5,.95 1G5,.95 2C6,1.4 3.5Bb5,.45 4G5,3.8', 2: '0F5,.95 1Ab5,.95 2C#6,1.4 3.5C6,.45 4Ab5,1.9 6F5,1.9', 3: '0G5,2.9 3C5,.95 4D5,1.9 6F5,.95 7D5,.95',
     4: '0C6,.95 1Ab5,.95 2F5,1.4 3.5G5,.45 4Ab5,1.9 6C6,1.9', 5: '0Bb5,.95 1G5,.95 2Eb5,1.4 3.5F5,.45 4G5,3.8', 6: '0Ab5,1.9 2Bb5,1.9 4C6,1.9 6D6,1.9', 7: '0D6,1.9 2B5,1.9 4G5,.95 5Ab5,.45 5.5G5,.45 6F5,.95 7D5,.95'}
E = {0: '0C5,.45 .5D5,.45 1Eb5,.95 2G5,1.4 3.5F5,.45 4Eb5,.95 5D5,.45 5.5C5,.95 6.5G5,1.4', 1: '1Bb5,.95 2G5,1.4 3.5F5,.45 4Eb5,.95 5F5,.45 5.5G5,2.3', 2: '0D5,.45 .5Eb5,.45 1F5,.95 2Bb5,1.4 3.5Ab5,.45 4G5,.95 5F5,.45 5.5D5,.95 6.5F5,1.4', 3: '1Ab5,.95 2G5,.95 3F5,.95 4C5,1.9 6Eb5,.95 7F5,.95',
     4: '0G5,.45 .5Ab5,.45 1G5,.95 2C6,1.4 3.5Bb5,.45 4G5,.95 5F5,.45 5.5Eb5,.95 6.5G5,1.4', 5: '1Bb5,.95 2Eb6,1.4 3.5D6,.45 4C6,.95 5Bb5,.45 5.5G5,2.3', 6: '0Ab5,1.4 1.5G5,.45 2F5,.95 3Eb5,.95 4C5,.95 5Eb5,.95 6Ab5,1.9', 7: '0G5,2.9 3F5,.45 3.5Eb5,.45 4D5,1.4 5.5B4,.45 6D5,.95 7F5,.95'}
F = {0: '0Eb5,3.9 4D5,.95 5Eb5,.95 6D5,1.4 7.5Bb4,.45', 1: '0C5,.95 1Eb5,.95 2G5,1.4 3.5F5,.45 4Eb5,.95 5F5,.45 5.5G5,2.3', 2: E[2], 3: '1Ab5,.95 2C6,1.4 3.5Bb5,.45 4Ab5,.95 5G5,.45 5.5F5,2.3', 4: '0Eb6,1.9 2C6,.95 3Ab5,.95 4C6,1.9 6Eb6,1.9', 5: '0D6,1.9 2Bb5,.95 3F5,.95 4Bb5,1.9 6D6,1.9', 6: '0C6,2.9 3D6,.95 4G5,3.8', 7: '0B5,1.9 2D6,1.9 4G5,.95 5F5,.45 5.5D5,.45 6B4,.45 6.5D5,.45 7F5,.45 7.5G5,.45'}
play(2, 0, {1: '4G5,1.9 6D5,1.9', 3: '4C6,1.9 6B5,1.9'}, FLUTE, 0x0c)
play(2, 4, A, FLUTE, 0x06)
play(2, 12, B, CITY, 0x05)
play(2, 20, E, LEAD, 0x03)
play(2, 28, {0: '0G5,3.8 4Eb5,3.8', 1: '0D5,3.8 4C5,3.8', 2: '0Ab4,1.9 2C5,1.9 4F5,3.8', 3: '0Eb5,3.8 4C#5,2.4 6.5Bb4,.45 7C5,.45 7.5D5,.45'}, FLUTE, 0x04)
play(2, 32, F, LEAD, 0x02)
song.echo(2, 3, 28, 0x0b)

# ----- Cold air: strings, then horns when it gets serious
for b in range(song.BARS):
    t = tones(b)
    if 20 <= b < 28 or b >= 32:
        for a, k, l in ((0, 2, .9), (1.5, 1, .45), (3, 2, .45), (3.5, 3, 1.4), (6, 2, .45), (6.5, 1, 1.3)): fm(5, b, a, l, t[k], BRASS, 0x0b, 1)
    elif b in (0, 2, 28, 30): fm(5, b, 0, 15.8, t[1] - 12, STRINGS, 0x09, 1)
    elif not quiet(b): fm(5, b, 0, 3.9, t[0], STRINGS, 0x08, 1); fm(5, b, 4, 3.9, t[1], STRINGS, 0x08, 1)

# ----- The bass: first it only breathes, then it walks, then it runs
for b in range(song.BARS):
    lift = lambda x: x + 12 if x < p('F1') else x
    r, n = lift(bass(b)), lift(bass(b + 1)); step = n - 1 if n != r else r + 7
    if quiet(b): g = [(0, r, 5.8), (6, r + 7, 1.9)]
    elif b < 12: g = [(0, r, 1.4), (1.5, r, .45), (3, r + 7, .95), (4, r, 1.4), (5.5, r, .45), (7, step, .95)]
    elif b < 20: g = [(0, r, .95), (1.5, r, .45), (2, r + 7, .95), (3, r + 12, .95), (4, r, .95), (5.5, r, .45), (6, r + 12, .95), (7, step, .95)]
    else: g = [(k / 2, r + (12 if k in (3, 6, 11, 14) else 7 if k in (7, 13) else 0), .42) for k in range(15) if k not in (1, 9)] + [(7.5, step, .42)]
    for a, x, l in g: fm(1, b, a, l, x + 12, POP if b >= 20 and not quiet(b) else BASS, 0x02 if a in (0, 4) else 0x06)

# ----- The squares: the cave answers
for b in range(song.BARS):
    t = tones(b)
    if b < 12 or quiet(b):       # Something creeps around down there
        for a, x in enumerate(('C4', 'Eb4', 'D4', 'Eb4', 'C4', 'Eb4', 'D4', 'G4' if b % 4 == 3 else 'Eb4') if PROG[b] in ('Cm', 'Ab') else ('Db4', 'F4', 'Eb4', 'F4') * 2 if PROG[b] == 'Db' else ('D4', 'F4', 'D4', 'G4') * 2):
            psg(3 - 1, b, a, .55, p(x), 0x02, 1 if a % 4 == 0 else 3)
    if quiet(b): continue
    if b < 12:
        for a in (2, 6): psg(1, b, a, 1.8, t[2] + 12, 0x01, 5)
    else:
        for a in range(16):
            if a % 8 in (3, 6) and b < 20: continue
            k = (0, 2, 1, 3, 2, 0, 3, 1)[a % 8]; psg(1, b, a * .5, .42, t[k] + 12, 0x02, 3 if a % 4 == 0 else 5)
            if a % 2 == 0: psg(2, b, a * .5 + .75, .8, t[k] + 12, 0x02, 8)

# ----- Drums: toms that roll through the cave, and the kit joins in later on
for b in range(song.BARS):
    if b < 4: s = [(0, TOM4), (3, TOM4), (3.5, TOM4)] + ([(6, TOM2), (6.5, TOM2), (7, TOM3), (7.5, TOM3)] if b == 3 else [])
    elif b < 12: s = [(0, KICK), (1.5, TOM4), (2.5, TOM3), (3, TOM4), (4, KICK), (5.5, TOM3), (6, TOM2 if b % 2 else TOM4), (7, TOM3)] + ([(7.5, TOM2)] if b % 2 else [])
    elif 28 <= b < 32: s = [(0, TOM4), (3, TOM4), (3.5, TOM4), (6, TOM3)] if b < 31 else [(0, TOM4), (2, SNARE), (3, SNARE), (4, SNARE), (5, SNARE), (6, SNARE), (6.5, SNARE), (7, TOM1), (7.5, TOM3)]
    elif b in (19, 27, 39): s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, TOM1), (3.5, TOM1), (4, SNARE), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, TOM3), (7, TOM4), (7.5, TOM4)]
    elif b < 20: s = [(0, KICK), (2, SNARE), (3, TOM4), (3.5, KICK), (5, KICK), (6, SNARE), (7, TOM3 if b % 2 else KICK), (7.5, TOM4)]
    else: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (3.5, TOM4), (4.5, KICK), (5, KICK), (6, SNARE), (7, TOM3 if b % 2 else KICK), (7.5, TOM4 if b % 2 else SNARE)]
    if b in (0, 4, 12, 20, 28, 32): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
    if b >= 12 and not quiet(b):
        for a in range(16):
            if a % 2 and (b < 20 or a % 4 == 1): continue
            psg(3, b, a * .5, .48, 0, 0x02 if a % 8 == 4 else 0x01, 3 if a % 4 == 0 else 5)
if __name__ == '__main__': song.finish(sys.argv[1])
