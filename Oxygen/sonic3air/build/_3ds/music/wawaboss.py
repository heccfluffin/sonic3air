# When Wawario has beaten up the boss and takes over: his own four knocks, far too fast, on Robotnik's band.
# It's built like the game's big boss theme, with that theme's instruments: a galloping tumble that ends in two big chords, a bass that jumps up and down in octaves and never rests,
# two horns in chords below the lead, and later chords that change twice in a bar, with falling arpeggios on top. Its climbing tune is in here as well, reworked: Wawario gets stuck in it
# and knocks instead. The other tunes are Wawario's own (wawario.py), or new. G minor, 180 beats per minute, and nobody ever gets to sit down.
# Writes a file for the game's own sound driver: python3 wawaboss.py wawaboss.smps
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import sys
import songkit as kit
from songkit import *
BOSS = 0x0ed315                           # Where the big boss theme has its instruments
song = s = Song(10, 48)
SHOUT, GROWL, SPARK, HORNS, GRUNT, BRASS, WALL, DEEP = [s.voice(BOSS, k, k in (0, 3, 5, 6)) for k in range(8)]
FAIR, BITE = s.voice(CARNIVAL, 0, True), s.voice(0x0ef7c6, 6, True)
STOMP, SLAM, WOO, GO, COMEON, HEY, SNAP, BIG = 0xc3, 0xc0, 0xa9, 0xaa, 0xa5, 0xb6, 0x93, 0x9f

# With a | there are two chords in a bar
PROG = ('Gm Eb|F Gm Ab|D7 ' + 'Gm Gm Eb D7 ' +                                    # The tumble, and the bass gets going
        'Gm Gm Eb F Gm Gm Cm D7 ' + 'Gm Eb Gm Bb Gm Eb Cm|D7 Gm ' +                 # The climb, and the knocks
        'Eb|F Gm|Bb Eb|F D7|Gm Cm|F Bb|Eb Am7|D7 D7 ' +                              # Falling down the stairs
        'Gm Gm D7 Gm Gm Bb Eb D7 ' + 'Gm|F Eb|D7 Gm|F Eb|D7 ' + 'Gm Eb|F Gm Ab|D7').split()   # His song, a duel, and the tumble again
assert len(PROG) == s.BARS, len(PROG)
def name(b, a): c = PROG[b % s.BARS].split('|'); return c[-1] if a >= 4 else c[0]
def tones(b, a, low='D4'): return chord(name(b, a), low)[1]
def root(b, a=0): r = chord(name(b, a))[0]; return r + 12 if r < p('F1') else r
def third(b, a): c = chord(name(b, a)); return next(k for k in (4, 3) if (c[0] + k) % 12 in [t % 12 for t in c[1]])
NAMES = 'C C# D Eb E F F# G G# A Bb B'.split()
def nn(k): return NAMES[k % 12] + str(k // 12 - 1)
def low(b, a, n, times=1):
    # The next note of the chord below this one, or the one below that
    for _ in range(times): n = max(x + o for x in tones(b, a) for o in (-36, -24, -12, 0, 12, 24) if x + o <= n - 3)
    return n
def tune(b, text, ins=SHOUT, vol=-1, up=0, short=.93):
    for a, n, l in notes(text): s.fm(2, b, a, l * short, n + up, ins, vol)
def stacked(b, text, ins=HORNS, vol=2, up=0, short=.9):
    # Both horns below it, each on its side
    for a, n, l in notes(text):
        s.fm(5, b, a, l * short, low(b, a, n + up), ins, vol - 4, 1); s.fm(4, b, a, l * short, low(b, a, n + up, 2), ins, vol - 4, -1)
def held(b, rhythm, ins=HORNS, vol=5, top='C5'):
    # Chords in a rhythm of their own
    for a, l in rhythm:
        n = low(b, a, p(top) + 3); s.fm(5, b, a, l * .94, n, ins, vol - 6, 1); s.fm(4, b, a, l * .94, low(b, a, n), ins, vol - 6, -1)
        s.psg(1, b, a, l * .9, n + 12, 3, 5)

# ----- The door flies open: they all tumble down the stairs, and then there are two chords as big as houses. He knocks on the last one
def tumble(b, last):
    fall = '0G5,.9 1D5,.45 1.5D5,.45 2D5,.9 3Bb4,.45 3.5Bb4,.45 4Bb4,.9 5G4,.45 5.5G4,.45 6A4,.9 7Bb4,.45 7.5C5,.45'
    tune(b, fall, HORNS, -3); stacked(b, fall, HORNS, 0)
    tune(b + 1, '0Bb4,1.4 1.5Bb4,.45 2Bb4,1.8 4C5,.7 5C5,.7 6C5,.7 7C5,.7' if not last else '0C5,1.4 1.5C5,.45 2C5,1.8 4D5,.7 5D5,.7 6F#5,.7 7A5,.7', HORNS, -4)
    stacked(b + 1, '0Bb4,1.4 1.5Bb4,.45 2Bb4,1.8 4C5,.7 5C5,.7 6C5,.7 7C5,.7' if not last else '0C5,1.4 1.5C5,.45 2C5,1.8 4D5,.7 5D5,.7 6F#5,.7 7A5,.7', HORNS, -1)
    for k in range(16): n = (tones(b, 0) + [0])[(3, 2, 1, 2)[k % 4]]; s.psg(1, b, k / 2, .45, n + 12, 2, 4); s.psg(2, b, k / 2, .45, n + 24, 2, 8)
    for k in range(4): s.psg(2, b + 1, k * 2, 1.8, tones(b + 1, k * 2)[k % 3] + 12, 3, 6)
for b, last in ((0, 0), (2, 1), (44, 0), (46, 1)): tumble(b, last)

# ----- The bass alone, and he's coming closer: a knock here, a chord there
held(4, ((0, .5), (3, .5), (6, .5)), HORNS, 3); held(5, ((0, .5), (3, .5), (5, .5), (6, .5), (7, .5)), HORNS, 2)
held(6, ((0, .5), (3, .5), (6, .5)), HORNS, 1, 'Eb5'); held(7, ((0, .5), (1.5, .5), (3, .5), (4, .5), (5, .5), (6, .5), (7, .5)), HORNS, 0, 'F#5')
tune(5, '4G4,.7 5G4,.7 6G4,.7 7G4,.7', BITE, 2); tune(6, '0Bb4,.9 1G4,1.6 6G4,.45 6.5A4,.45 7Bb4,.9', BITE, 1); tune(7, '0D5,.45 .5C5,.45 1D5,.45 1.5Eb5,.45 2D5,.45 2.5Eb5,.45 3F5,.45 3.5F#5,.45 4G5,.45 4.5F#5,.45 5G5,.45 5.5A5,.45 6Bb5,.45 6.5A5,.45 7Bb5,.45 7.5C6,.45', SPARK, 2)

# ----- It climbs as Robotnik's theme does. And then? Then you knock, of course. The second time it's with feeling, and with the wrong note
CLIMB = {8: '0G4,4.6 5A4,.9 6Bb4,.9 7C5,.9', 9: '0D5,1.8 2C5,1.8 4Bb4,1.8 6A4,1.8', 10: '0Bb4,.7 1Bb4,.7 2Bb4,.7 3Bb4,.7 4D5,.95 5Bb4,.45 5.5C5,.45 6D5,.9 7Eb5,.9', 11: '0C5,4.4 5A4,.9 6Bb4,.9 7C5,.9',
         12: '0D5,4.6 5E5,.9 6F5,.9 7G5,.9', 13: '0A5,1.8 2G5,1.8 4F5,.9 5D5,.45 5.5D5,.45 6C#5,1.8', 14: '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4Eb5,.95 5C5,.45 5.5D5,.45 6Eb5,.9 7F5,.9', 15: '0F#5,2.8 3A5,.9 4D5,.45 4.5F#5,.45 5A5,.45 5.5C6,.45 6D6,1.8'}
for b, text in CLIMB.items():
    tune(b, text, SHOUT, -2)
    held(b, ((0, 2.9), (3, 2.9), (6, 1.9)) if b % 2 == 0 else ((0, 1.9), (2, 1.9), (4, 1.9), (6, 1.9)), HORNS, 4)

# ----- The knocks, in chords, with everything they've got. And something from the fair that can't stop laughing about it
HOOK = '0G4,.7 1G4,.7 2G4,.7 3G4,.7 4Bb4,.95 5G4,1.8 7D5,.8'
LAUGH = {17: '0G5,1.4 2F5,.45 2.5D5,.45 3F5,.9 4D5,.45 4.5C#5,.45 5C5,.45 5.5Bb4,1.2 7Bb4,.8', 19: '0D5,.9 1.5Bb5,.45 2A5,.45 2.5G#5,.45 3F5,1.4 5D5,.45 5.5F5,.45 6Bb5,.9 7F5,.8', 21: '0Bb5,.45 .5A5,.45 1Bb5,.45 1.5G5,.9 3Eb5,.9 4G5,.45 4.5F5,.45 5Eb5,.9 6D5,.9 7C5,.8',
         23: '0G5,.45 .5F#5,.45 1G5,.45 1.5Bb5,.45 2D6,.9 3Bb5,.9 4G5,.9 5D5,.9 6G5,1.6'}
for b in (16, 18, 20): tune(b, HOOK, BRASS, -3, 12); stacked(b, HOOK, HORNS, 2, 12)
tune(22, '0C5,.7 1C5,.7 2Eb5,.7 3G5,.7 4F#5,.9 5D5,.9 6C5,.9 7A4,.9', BRASS, -3, 0); stacked(22, '0C5,.7 1C5,.7 2Eb5,.7 3G5,.7 4F#5,.9 5D5,.9 6C5,.9 7A4,.9')
for b, text in LAUGH.items(): tune(b, text, FAIR, -1); held(b, ((0, .5), (1.5, .5), (3, 1.4), (5, .5), (6, .5), (7, .5)), HORNS, 4)

# ----- Down the stairs, one landing after the other, and somehow it goes up. The chords stand there and watch
for b in range(24, 32):
    for half in (0, 4):
        t = tones(b, half, ('D5', 'F5', 'G5', 'F5')[(b - 24) // 2]); t = t[:3]
        if b == 31:
            if half == 0: tune(b, '0D6,.45 .5D6,.45 1C6,.9 2A5,.45 2.5A5,.45 3F#5,.9', SHOUT, -2)
            else: tune(b, '4D5,.7 5D5,.7 6F#5,.7 7A5,.7', HORNS, -4); stacked(b, '4D5,.7 5D5,.7 6F#5,.7 7A5,.7', HORNS, -1)
            continue
        for a, k, l in ((0, 2, .9), (1, 1, .45), (1.5, 0, .45), (2, 2, .9), (3, 1, .45), (3.5, 0, .45)): s.fm(2, b, half + a, l * .95, t[k], SHOUT, -2)
        if half == 0 or b < 31: held(b, ((half, 3.8),), WALL if b < 28 else HORNS, 2 if b < 28 else 4, 'D5')
held(31, ((0, 3.8),), HORNS, 2, 'D5')

# ----- His song, sung by everybody in chords, because he told them to
SONG = ['0G4,.8 1G4,.8 2G4,.8 3G4,.8 4Bb4,.95 5G4,2.4', '0G4,.8 1G4,.45 1.5G4,.9 3G4,.45 3.5G4,.45 4Bb4,.95 5G4,1.6 7Bb4,.9', '0A4,.8 1A4,.8 2A4,.8 3A4,.8 4A4,.9 5G4,.9 6A4,.9 7Bb4,.9', '0G4,2.6 3D5,.45 3.5F5,.45 4F#5,.45 4.5G5,1.4 6D5,.45 6.5C5,.45 7Bb4,.8',
        '0G4,.8 1G4,.8 2G4,1.4 4G4,.8 5G4,.8 6G4,.8 7A4,.8', '0Bb4,.45 .5Bb4,.45 1Bb4,.9 2D5,1.8 4F5,.9 5D5,.9 6Bb4,.9 7C5,.9', '0Bb4,.95 1Bb4,.8 2C5,.8 3D5,1.8 5Eb5,1.8 7G5,.9', '0F#5,.45 .5G5,.45 1F#5,.9 2D5,.9 3C5,.9 4A4,.9 5C5,.9 6D5,1.8']
for k, text in enumerate(SONG): tune(32 + k, text, BRASS if k % 2 == 0 else BITE, -4 if k % 2 == 0 else -2, 12 if k % 2 == 0 else 0); stacked(32 + k, text, HORNS, 1, 12)

# ----- Robotnik's horn against his: one says four knocks, the other one shouts back. Faster and faster
for b, text, ins in ((40, '0D5,.7 1D5,.7 2D5,.7 3D5,.7', BRASS), (41, '0Eb5,.7 1Eb5,.7 2Eb5,.7 3Eb5,.7', BRASS), (42, '0G5,.7 1G5,.7 2G5,.7 3G5,.7', BRASS), (43, '0Bb5,.45 .5Bb5,.45 1Bb5,.45 1.5Bb5,.45 2Bb5,.45 2.5Bb5,.45 3Bb5,.9', BRASS)):
    tune(b, text, ins, -3); stacked(b, text, HORNS, 1)
for b, text in ((40, '4C6,.45 4.5A5,.45 5F5,.45 5.5A5,.45 6C6,.9 7A5,.9'), (41, '4C6,.45 4.5A5,.45 5F#5,.45 5.5A5,.45 6D6,.9 7C6,.9'), (42, '4C6,.45 4.5A5,.45 5F5,.45 5.5A5,.45 6F6,.9 7C6,.9'), (43, '4D6,.45 4.5C6,.45 5A5,.45 5.5F#5,.45 6D5,.45 6.5F#5,.45 7A5,.45 7.5C6,.45')):
    tune(b, text, SPARK if b % 2 else SHOUT, -1); held(b, ((4, .5), (5.5, .5), (7, .8)), HORNS, 3)

# ----- Low horns gallop along between the bass and the chords, wherever the tune stands on its own. Everywhere else, that player repeats the tune from across the street
GALLOPS = [b for b in range(s.BARS) if 4 <= b < 16 or b in LAUGH or 24 <= b < 32 or 40 <= b < 44]
for b in GALLOPS:
    for k, (a, l) in enumerate(((0, .9), (1, .45), (1.5, .45), (2, .9), (3, .45), (3.5, .45), (4, .9), (5, .45), (5.5, .45), (6, .9), (7, .45), (7.5, .45))):
        n = root(b, a) + 12; n += 12 if n < p('D3') else 0
        s.fm(3, b, a, l * .92, n + (7 if k % 6 in (3, 4) and 'dim' not in name(b, a) else 12 if k % 6 == 5 and n < p('F3') else 0), GRUNT, -2 if k % 3 == 0 else 1, 0)
s.FM[3] += [(t + 10, l, n, ins, vol + 10, 1 if (t // s.BAR) % 2 else -1, 0) for t, l, n, ins, vol, pan, x in sorted(s.FM[2]) if t // s.BAR not in GALLOPS]

# ----- The bass. Up and down in octaves, on every single step, and it always knows where it's going next
def bass(b, a, l, n, loud): s.fm(1, b, a, l * .9, n + 12, GROWL, -3 if loud else -1)
for b in range(s.BARS):
    two = '|' in PROG[b]; r, q, nx = root(b), root(b, 4), root(b + 1)
    if b in (0, 2, 44, 46):         # Together with everybody
        for a, l, k in ((0, 1, 0), (1, .5, 0), (1.5, .5, 0), (2, 1, 0), (3, .5, 0), (3.5, .5, 0), (4, 1, 0), (5, .5, 0), (5.5, .5, 0), (6, 1, 2), (7, 1, 3)): bass(b, a, l, r + k, a in (0, 2, 4))
    elif b in (1, 3, 45, 47):
        for a, l, n in ((0, 1.5, r), (1.5, .5, r), (2, 2, r), (4, 1, q), (5, 1, q), (6, 1, q), (7, 1, q + (0 if b in (1, 45) else -1))): bass(b, a, l, n, True)
    elif 24 <= b < 31:              # Two and two: the root, its octave
        for a, k in enumerate((0, 0, 12, 12)): bass(b, a, 1, r + k, a == 0); bass(b, a + 4, 1, q + k if a < 3 else (q + 12 if q + 12 > nx else nx - 1), a == 0)
    elif two:
        for a, k in enumerate((0, 12, 0, 12)): bass(b, a, 1, r + k, k == 0); bass(b, a + 4, 1, q + (k if a < 3 else 10), k == 0)
    else:
        t = third(b, 0); up = [(0, 12, 0, 12, 0, 12, 0, 12), (0, 12, 0, 12, 7, 12, 10, 11), (0, 12, 0, 12, 0, 12, 7, t), (0, 12, 0, 12, 0, 7, 10, 12)][b % 4]
        for a, k in enumerate(up):
            n = r + k
            if a == 7 and b % 4 != 0: n = nx - 1 if nx > r else nx + 1 if nx < r else r + 11
            if a == 2 and b % 2 and b >= 8: bass(b, 2, .5, r, True); bass(b, 2.5, .5, r, False); continue
            bass(b, a, 1, n, k == 0)

# ----- The squares fill in what's missing: the chord as sixteenths, hopping around
for b in range(s.BARS):
    if b in (0, 1, 2, 3, 44, 45, 46, 47) or b == 5: continue
    for k in range(16):
        t = tones(b, k / 2); n = t[(0, 2, 1, 3, 2, 1, 3, 2)[k % 8]]
        if 24 <= b < 32 or b >= 40 or 4 <= b < 8 or k % 4 != 3: s.psg(2, b, k / 2, .42, n + 12, 2, 5 if k % 4 == 0 else 7)
for b in list(range(16, 23, 2)) + list(range(32, 40)):           # And where the horns are busy with the tune, the chords come from here
    for a in (1, 3, 5, 7): s.psg(1, b, a, .5, tones(b, a)[2] + 12, 2, 3)

# ----- The drummer has had too much coffee: a kick and a snare in turns, that's the whole boss theme, and he can do that faster
for b in range(s.BARS):
    if b in (0, 2, 44, 46): hits = [(0, SLAM), (1, SNARE), (1.5, SNARE), (2, STOMP), (3, SNARE), (3.5, SNARE), (4, STOMP), (5, SNARE), (5.5, SNARE), (6, TOM1), (7, TOM2), (7.5, TOM3)]
    elif b in (1, 45): hits = [(0, SLAM), (1.5, KICK), (2, BIG), (3, WOO), (4, STOMP), (5, SNARE), (6, SNARE), (7, SNARE)]
    elif b in (3, 47): hits = [(0, SLAM), (1.5, KICK), (2, BIG), (3, HEY), (4, BIG), (5, BIG), (6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    else:
        hits = [(0, STOMP), (1, SNARE), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)] if b % 2 == 0 else [(0, KICK), (1, SNARE), (1.5, KICK), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, SNARE), (7, SNARE), (7.5, SNARE)]
        if b % 8 == 0: hits[0] = (0, SLAM)
        if b % 8 == 7: hits = hits[:4] + [(3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, TOM3), (7, BIG)]
        if 24 <= b < 31: hits = [(0, STOMP), (1, KICK), (2, BIG), (3, KICK), (3.5, KICK), (4, STOMP), (5, KICK), (6, BIG), (7, KICK if b % 2 == 0 else SNARE), (7.5, SNARE)]
        if b == 31: hits = [(0, STOMP), (1, KICK), (2, BIG), (3, GO), (4, BIG), (5, BIG), (6, BIG), (7, SNARE), (7.5, SNARE)]
        if b in (15, 39): hits = hits[:-1] + [(7, COMEON if b == 39 else GO)]
        if b == 43: hits = [(k / 2, SNARE if k % 4 else BIG) for k in range(16)]
    done = {}
    for a, n in hits: done[a] = n
    for a, n in sorted(done.items()): s.drum(b, a, n)
    for a in range(16):
        if b in (1, 3, 45, 47) and a > 3: continue
        s.psg(3, b, a / 2, .45, 0, 2 if a % 4 == 2 else 1, 1 if a % 4 == 2 else 3 if a % 2 == 0 else 6)
# A bit more room, so nothing gets cut off when they all play at once
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + 4, pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
if __name__ == '__main__': s.finish(sys.argv[1])
