# Frostpine Zone, act 1: a forest full of snow, right after the sun is gone. D minor, wide and a bit sad, but it keeps on running.
# It nods to "In a Snow-Bound Land" from Donkey Kong Country 2: the little turn that melody starts with opens the second verse here, over other chords and
# with another way out of it, and four of its slow notes became the call in the clearing. The rest of it is new.
# Writes a file for the game's own sound driver: python3 frostpine.py frostpine.smps
from songkit import *

song = Song(14, 40)                       # 129 beats per minute
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, POP, LEAD, BELLS, FLUTE, STRINGS, CITY, BRASS = v(0x15), v(0x14), v(0x03, 1), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x1c, 1), v(0x0a, 1)
UP[CITY] = UP[BELLS] = -12                # Those sound an octave higher than they're written
fm, psg, drum, play = song.fm, song.psg, song.drum, song.play

CH = {'Dm': ('D2', 'D4 F4 A4 E5'), 'Am': ('A1', 'C4 E4 G4 C5'), 'Bb': ('Bb1', 'D4 F4 A4 D5'), 'C': ('C2', 'C4 E4 G4 D5'), 'Gm': ('G1', 'D4 F4 Bb4 D5'),
      'A7': ('A1', 'C#4 E4 G4 A4'), 'As': ('A1', 'D4 E4 G4 A4'), 'F': ('F2', 'C4 F4 A4 C5'), 'C7': ('C2', 'E4 G4 Bb4 E5')}
PROG = ('Dm Dm Bb C ' + 'Dm Am Bb C Dm Am Gm A7 ' + 'Dm C Bb C Dm F Gm A7 ' + 'Bb C Am Dm Gm C7 F A7 ' + 'Bb C Dm Dm Bb C Am As ' + 'Gm Am Bb A7').split()
assert len(PROG) == song.BARS
bass = lambda b: p(CH[PROG[b % song.BARS]][0])
tones = lambda b: [p(x) for x in CH[PROG[b % song.BARS]][1].split()]

# ----- The bells: snow that keeps falling. They're there from the first note to the last one
for b in range(song.BARS):
    t = tones(b); up = t + [t[1] + 12]
    order = (0, 2, 4, 3, 2, 3, 1, 2, 0, 2, 4, 3, 2, 1, 3, 2) if b % 2 == 0 else (0, 1, 3, 2, 4, 2, 3, 1, 0, 2, 3, 4, 3, 2, 1, 2)
    calm = b < 4 or 28 <= b < 32
    for a, k in enumerate(order): fm(4, b, a * .5, .48, up[k] + 12, BELLS, (0x08 if calm else 0x0c) + (0 if a % 4 == 0 else 4), -1 if a % 4 < 2 else 1)

# ----- The melody
A = {0: '0D5,1.4 1.5E5,.45 2F5,1.9 4E5,.95 5D5,.95 6A5,1.9', 1: '0G5,1.4 1.5F5,.45 2E5,2.8 5C5,.95 6D5,.95 7E5,.95', 2: '0F5,1.4 1.5E5,.45 2D5,1.9 4Bb4,.95 5C5,.95 6D5,1.9', 3: '0E5,2.9 3G5,.95 4E5,1.9 6C5,1.9',
     4: '0D5,1.4 1.5E5,.45 2F5,1.9 4G5,.95 5A5,.95 6D6,1.9', 5: '0C6,1.4 1.5A5,.45 2G5,2.8 5E5,.95 6F5,.95 7G5,.95', 6: '0A5,1.4 1.5G5,.45 2F5,1.4 3.5E5,.45 4D5,1.9 6E5,.95 7F5,.95', 7: '0E5,3.9 5C#5,.95 6E5,.95 7A5,.95'}
A2 = {0: '0A5,.95 1Bb5,.45 1.5A5,.45 2F5,3.4 5.5F5,.45 6G5,.95 7F5,.95', 1: '0A5,.95 1C6,.45 1.5Bb5,.45 2G5,2.4 4.5E5,.45 5G5,.95 6C6,.95 7E5,.95', 2: '0F5,1.4 1.5G5,.45 2A5,1.9 4Bb5,.95 5A5,.95 6F5,1.9', 3: '0G5,2.4 2.5A5,.45 3G5,.45 3.5E5,.45 4C5,1.9 6E5,.95 7G5,.95',
      4: '0A5,1.4 1.5G5,.45 2F5,.95 3A5,.95 4D6,1.9 6E6,1.9', 5: '0F6,1.4 1.5E6,.45 2C6,2.8 5A5,.95 6C6,.95 7A5,.95', 6: '0Bb5,1.4 1.5A5,.45 2G5,1.4 3.5F5,.45 4D5,1.9 6F5,.95 7G5,.95', 7: '0A5,2.9 3G5,.95 4E5,1.9 6C#5,1.9'}
B = {0: '0F5,.95 1D5,.45 1.5F5,.95 2.5A5,2.4 5G5,.45 5.5F5,.45 6G5,1.9', 1: '0E5,.95 1C5,.45 1.5E5,.95 2.5G5,2.4 5F5,.45 5.5E5,.45 6F5,1.9', 2: '0E5,.95 1C5,.45 1.5E5,.95 2.5A5,1.9 4.5G5,.45 5E5,.95 6C6,1.9', 3: '0A5,3.4 4F5,.45 4.5G5,.45 5A5,.95 6C6,.95 7D6,.95',
     4: '0D6,1.4 1.5C6,.45 2Bb5,1.9 4A5,.45 4.5Bb5,1.4 6G5,1.9', 5: '0C6,1.4 1.5Bb5,.45 2G5,1.9 4E5,.45 4.5G5,1.4 6Bb5,1.9', 6: '0A5,2.4 2.5G5,.45 3F5,.95 4C5,1.9 6F5,.95 7G5,.95', 7: '0A5,1.9 2C#6,1.9 4E6,1.9 6C#6,.95 7A5,.95'}
play(2, 4, A, LEAD, 0x04)
play(2, 12, A2, LEAD, 0x03)
play(2, 20, B, CITY, 0x06)
# A clearing: only the bells, the wind, and somebody whistling. Then the way on
C = {0: '0G5,2.9 3F5,2.4 5.5D5,.45 6E5,1.9', 1: '0E5,3.8 4C5,1.9 6E5,1.9', 2: '0F5,2.9 3E5,2.4 5.5C5,.45 6D5,1.9', 3: '4A4,.95 5D5,.95 6E5,.95 7F5,.95', 4: '0D5,1.4 1.5F5,.45 2A5,1.9 4Bb5,1.9 6A5,1.9', 5: '0G5,1.4 1.5E5,.45 2C5,1.9 4G5,1.9 6E5,1.9', 6: '0A5,1.9 2C6,1.9 4E6,2.9 7D6,.95', 7: '0D6,3.8 4E6,1.9 6A5,1.9'}
play(2, 28, C, FLUTE, 0x04)
D = {0: '0Bb5,.95 1A5,.45 1.5G5,.95 2.5D5,1.4 4G5,.95 5A5,.45 5.5Bb5,.95 6.5D6,1.4', 1: '0C6,.95 1Bb5,.45 1.5A5,.95 2.5E5,1.4 4A5,.95 5B5,.45 5.5C6,.95 6.5E6,1.4', 2: '0D6,.95 1C6,.45 1.5Bb5,.95 2.5F5,1.4 4Bb5,.95 5C6,.45 5.5D6,.95 6.5F6,1.4', 3: '0E6,2.9 3D6,.45 3.5C#6,.45 4A5,.95 5G5,.95 6E5,.95 7C#5,.95'}
play(2, 36, D, LEAD, 0x03)
song.echo(2, 3, 21, 0x0c)

# ----- What's below it: strings that move when the melody doesn't, and horns in the middle
for b in range(song.BARS):
    t = tones(b)
    if 20 <= b < 28 or b >= 36:
        for a, k, l in ((0, 2, .45), (1.5, 2, .45), (3, 1, .9), (4.5, 2, .45), (6, 3, .9), (7, 2, .9)): fm(5, b, a, l, t[k], BRASS, 0x0d, 1)
    elif b >= 4:
        fm(5, b, 0, 3.9, t[1], STRINGS, 0x09, 1); fm(5, b, 4, 3.9, t[2] if b % 2 else t[0], STRINGS, 0x09, 1)
    else: fm(5, b, 0, 7.9, t[b % 3], STRINGS, 0x0b, 1)

# ----- The bass skips over the snow
for b in range(song.BARS):
    r = bass(b) + (12 if bass(b) < p('F1') else 0); n = bass(b + 1) + (12 if bass(b + 1) < p('F1') else 0)
    step = n - 1 if n > r else n + 1 if n < r else r + 7
    if b < 4: g = [(0, r, 3.8), (4, r, 1.4), (6, r + 7, .9), (7, r + 12, .9)] if b else [(0, r, 7.6)]
    elif 28 <= b < 32: g = [(0, r, 3.8), (4, r + 7, 1.9), (6, r + 12, 1.9)]
    elif b % 2 == 0: g = [(0, r, .95), (1.5, r, .45), (2, r + 12, .45), (3, r + 7, .45), (3.5, r + 12, .45), (4, r, .95), (5.5, r, .45), (6, r + 12, .45), (7, r + 7, .45), (7.5, r + 12, .45)]
    else: g = [(0, r, .95), (1.5, r, .45), (2, r + 12, .45), (3, r + 7, .45), (3.5, r + 12, .45), (4, r, .45), (4.5, r + 12, .45), (5, r + 7, .45), (6, r, .45), (6.5, r + 12, .45), (7, step, .9)]
    for a, x, l in g: fm(1, b, a, l, x + 12, POP if b >= 4 and not 28 <= b < 32 else BASS, 0x02 if a in (0, 4) else 0x06)

# ----- The squares: ice that rings a little after the bells
for b in range(song.BARS):
    t = tones(b)
    if b < 4: continue
    if 28 <= b < 32:
        for a in range(4): psg(1, b, a * 2, 1.8, t[(a * 2) % 4] + 12, 0x01, 4)
        continue
    for a, k in enumerate((0, 1, 2, 3, 2, 1, 3, 2)):
        psg(1, b, a, .8, t[k] + 12, 0x02, 3 if a % 2 == 0 else 5); psg(2, b, a + .75, .8, t[k] + 12, 0x02, 8)

# ----- Drums
for b in range(song.BARS):
    if b == 0: s = [(0, CRASH)]
    elif b < 3: s = [(0, KICK), (6, KICK)]
    elif b == 3: s = [(0, KICK), (4, TOM1), (4.5, TOM1), (5, TOM2), (6, TOM3), (6.5, TOM3), (7, TOM4), (7.5, SNARE)]
    elif 28 <= b < 31: s = [(0, KICK), (3, TOM3), (3.5, TOM4), (7, TOM2)] if b > 28 else [(0, CRASH)]
    elif b == 31: s = [(0, KICK), (4, SNARE), (5, SNARE), (6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    elif b in (11, 19, 27, 35, 39): s = [(0, KICK), (1.5, KICK), (2, SNARE), (3.5, KICK), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, SNARE), (6.5, TOM3), (7, TOM4), (7.5, SNARE)]
    elif b % 4 == 3: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3.5, KICK), (4.5, KICK), (6, SNARE), (7, SNARE), (7.5, KICK)]
    elif b % 2 == 0: s = [(0, KICK), (2, SNARE), (3, KICK), (3.5, KICK), (5, KICK), (6, SNARE)]
    else: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3.5, KICK), (4.5, KICK), (6, SNARE), (7.5, KICK)]
    if b in (4, 12, 20, 32, 36): s[0] = (0, CRASH)
    for a, n in s: drum(b, a, n)
    if b >= 4 and not 28 <= b < 32:
        for a in range(16):
            if a % 2 and a not in (7, 13): continue
            psg(3, b, a * .5, .48, 0, 0x02 if a % 8 == 6 else 0x01, 2 if a % 4 == 2 else 5)
if __name__ == '__main__': song.finish(sys.argv[1])
