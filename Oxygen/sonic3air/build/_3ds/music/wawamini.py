# When Wawario has beaten up a mini boss: Robotnik's smaller boss theme, on that theme's own instruments, only he's the one who's in a hurry.
# From the original come the stabs that kick the door in, the bass that hammers octaves in sixteenths without ever breathing, the arpeggio whose top note creeps up and back again
# (E, F, F sharp, F), and its tune, reworked: he keeps knocking into its rests, and in the end it goes his way. The rest is Wawario's own song (wawario.py), or new.
# A minor, 164 beats per minute, and one step higher for the last round, because he can.
# Writes a file for the game's own sound driver: python3 wawamini.py wawamini.smps
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import sys
from songkit import *
import songkit
MINI, BOSS = 0x0ece64, 0x0ed315           # Where the two boss themes have their instruments
song = s = Song(11, 44)
LEAD, HAMMER, CREEP, HIGH, WIDE = [s.voice(MINI, k, k != 1 and k != 2) for k in range(5)]
HORNS, GRUNT, BRASS = s.voice(BOSS, 3, True), s.voice(BOSS, 4), s.voice(BOSS, 5, True)
FAIR = s.voice(CARNIVAL, 0, True)
STOMP, SLAM, HEY, BIG = 0xc3, 0xc0, 0xb6, 0x9f

# With a | there are two chords in a bar, behind a / there's the note the bass stays on
PROG = ('Am Am|G Am Dm|E7 ' +                                       # The door, twice
        'Am F/A D/A F/A ' + 'Am F/A D/A E7 ' +                       # The creeping one
        'F G Am Am|G F G Am|Dm E7 ' +                                # The old tune, with somebody knocking into it
        'Am Am F G Am C Dm E7 ' +                                    # His own
        'F|G Am F|G C|A7 Dm|E7 Am|F Bdim E7|F# ' +                   # Upstairs, two steps at a time
        'G A Bm Bm|A G A Bm|G E7').split()                           # The old tune again, one higher, and his on top
PROG = [x.replace('E7|F#', 'E7|F#7') for x in PROG]
assert len(PROG) == s.BARS, len(PROG)
def name(b, a): c = PROG[b % s.BARS].split('|'); return c[-1] if a >= 4 else c[0]
def tones(b, a, low='E4'): return chord(name(b, a).split('/')[0], low)[1]
def root(b, a=0):
    n = name(b, a); r = chord(n.split('/')[-1] if '/' in n else n)[0]
    return r + 12 if r < p('E1') else r
def low(b, a, n, times=1):
    for _ in range(times): n = max(x + o for x in tones(b, a) for o in (-36, -24, -12, 0, 12, 24) if x + o <= n - 3)
    return n
def tune(b, text, ins=LEAD, vol=-1, up=0, short=.93):
    for a, n, l in notes(text): s.fm(2, b, a, l * short, n + up, ins, vol)
def stacked(b, text, ins=HORNS, vol=-1, up=0, short=.9):
    for a, n, l in notes(text):
        s.fm(5, b, a, l * short, low(b, a, n + up), ins, vol, 1); s.fm(4, b, a, l * short, low(b, a, n + up, 2), ins, vol, -1)
def held(b, rhythm, ins=HORNS, vol=0, top='C5'):
    for a, l in rhythm:
        n = low(b, a, p(top) + 3); s.fm(5, b, a, l * .94, n, ins, vol, 1); s.fm(4, b, a, l * .94, low(b, a, n), ins, vol, -1)

# ----- The door: the stabs everybody knows, and then his four knocks instead of the drummer's
def stabs(b, top, more):
    text = ' '.join('%s%s,%s' % (a, top, l) for a, l in ((0, .4), (.5, .4), (1, 1.5), (3, .4), (3.5, .4)))
    tune(b, text + ' ' + more, BRASS, -3); stacked(b, text + ' ' + more, HORNS, -2)
stabs(0, 'E5', '4E5,.7 5E5,.7 6E5,.7 7E5,.7'); stabs(1, 'E5', '4G5,.95 5D5,1.3 6.5B4,.45 7D5,.7')
stabs(2, 'A5', '4A5,.7 5A5,.7 6A5,.7 7A5,.7'); stabs(3, 'A5', '4G#5,.7 5B5,.7 6D6,.45 6.5B5,.45 7G#5,.45 7.5E5,.45')

# ----- It creeps: E, F, F sharp, F. High above it, somebody holds his breath, and at the end of each line somebody can't
for b, n, m in ((4, 'E5', 'C5'), (5, 'F5', 'C5'), (6, 'F#5', 'D5'), (7, 'F5', 'C5'), (8, 'A5', 'E5'), (9, 'A5', 'F5')):
    tune(b, '0%s,6.6 7%s,.45 7.5%s,.45' % (n, m, n), LEAD, -3)
tune(10, '0A5,2.6 3F#5,.45 3.5A5,.45 4D6,2.6 7C6,.45 7.5A5,.45', LEAD, -3); tune(11, '0B5,.7 1B5,.7 2B5,.7 3B5,.7 4D6,.95 5B5,.45 5.5G#5,.45 6E5,.45 6.5G#5,.45 7B5,.45 7.5D6,.45', LEAD, -2)
for b in range(4, 12): held(b, (((0, .45), (1.5, .45), (3, .9), (4.5, .45), (6, .45), (7, .45)) if b % 2 == 0 else ((0, .45), (1.5, .45), (3, .9), (4.5, .45), (6, 1.6))), HORNS, -1 if b < 8 else -2, 'A4' if b < 8 else 'C5')

# ----- The old tune. It has rests in it. That was a mistake
OLD = {0: '0A4,.4 .5A4,.4 1A4,.4 2C5,1.8 4G5,1.8 6F5,.9 7E5,.9', 1: '0D5,.4 .5D5,.4 1D5,.4 2D5,1.8 4F5,1.8 6E5,.9 7D5,.9', 2: '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4E5,.95 5D5,.9 6C5,.9 7E5,.9', 3: '0A5,3.4 4B5,.9 5A5,.45 5.5G5,.45 6D5,.9 7G5,.9',
       4: '0A4,.4 .5A4,.4 1A4,.4 2C5,1.8 4G5,1.8 6F5,.9 7E5,.9', 5: '0D5,.4 .5D5,.4 1D5,.4 2D5,1.8 4F5,1.8 6G5,.9 7B5,.9', 6: '0C6,1.4 1.5B5,.45 2A5,1.8 4F5,1.4 5.5E5,.45 6D5,.9 7F5,.9'}
for k, text in OLD.items(): tune(12 + k, text, HIGH, -5); held(12 + k, ((0, .45), (.5, .45), (1, .9), (2, 1.8), (4, 1.8), (6, .9), (7, .9)), HORNS, 1, 'C5' if k % 4 < 2 else 'E5')
tune(19, '0E5,.45 .5G#5,.45 1B5,.9 2E5,.45 2.5G#5,.45 3B5,.9 4D6,.45 4.5B5,.45 5G#5,.45 5.5B5,.45 6E6,.7 7E6,.7', HIGH, -5); held(19, ((0, 1.8), (2, 1.8), (4, 1.8), (6, .7), (7, .7)), HORNS, -1, 'E5')

# ----- His own, in chords, and all the horns have to join in
HOOK = '0A4,.7 1A4,.7 2A4,.7 3A4,.7 4C5,.95 5A4,1.8 7E5,.8'
SONG = [HOOK, '0A4,.8 1A4,.45 1.5A4,.9 3A4,.45 3.5A4,.45 4C5,.95 5D5,.45 5.5D#5,.45 6E5,1.6', '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4F5,.95 5C5,1.8 7A4,.8', '0B4,.7 1B4,.7 2B4,.7 3B4,.7 4D5,.95 5G5,1.4 6.5F5,.45 7D5,.8',
        '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4G5,.95 5E5,1.8 7C5,.8', '0G5,.95 1E5,.45 1.5G5,.45 2A5,.45 2.5A#5,.45 3B5,.9 4C6,1.4 5.5G5,.45 6E5,.9 7C5,.8', '0D5,.7 1D5,.7 2F5,.7 3A5,.7 4G#5,.95 5A5,1.4 6.5F5,.45 7D5,.8', '0E5,.45 .5F5,.45 1E5,.45 1.5D5,.45 2B4,.9 3G#4,.9 4B4,.45 4.5D5,.45 5E5,.45 5.5G#5,.45 6B5,1.6']
for k, text in enumerate(SONG): tune(20 + k, text, BRASS, -4); stacked(20 + k, text, HORNS, -1)

# ----- Upstairs: the fair in the attic runs up and falls down again, the horns take two steps at a time
STAIRS = ['0C5,.45 .5F5,.45 1A5,.9 2C6,.9 3A5,.9 4B5,.45 4.5G5,.45 5D5,.9 6G5,.9 7B5,.9', '0C6,.7 1C6,.7 2C6,.7 3C6,.7 4E6,.95 5C6,.9 6A5,.9 7E5,.9', '0A5,.45 .5F5,.45 1C5,.9 2F5,.9 3A5,.9 4B5,.45 4.5A5,.45 5G5,.9 6D5,.9 7G5,.9', '0G5,.7 1G5,.7 2E5,.7 3G5,.7 4A5,.95 5G5,.9 6E5,.9 7C#5,.9',
          '0D5,.45 .5F5,.45 1A5,.9 2D6,.9 3A5,.9 4G#5,.45 4.5B5,.45 5D6,.9 6B5,.9 7G#5,.9', '0A5,1.4 1.5C6,.45 2E6,.9 3C6,.9 4A5,.45 4.5C6,.45 5F5,.9 6A5,.9 7C6,.9', '0D6,.7 1D6,.7 2B5,.7 3D6,.7 4F5,.95 5B5,.9 6D5,.9 7F5,.9', '0E5,.45 .5G#5,.45 1B5,.45 1.5D6,.45 2E6,1.8 4C#6,.45 4.5A#5,.45 5F#5,.45 5.5A#5,.45 6C#6,.45 6.5E6,.45 7F#6,.9']
for k, text in enumerate(STAIRS): tune(28 + k, text, FAIR, -3); held(28 + k, ((0, .9), (1.5, .45), (2, 1.8), (4, .9), (5.5, .45), (6, 1.8)), WIDE if k in (1, 5) else HORNS, -1, 'E5')

# ----- And the old tune one higher. In its rests, all the others knock
for k, text in OLD.items():
    if k < 7: tune(36 + k, text, HIGH, -6, 2)
for k in range(7):
    stacked(36 + k, '0D5,.4 .5D5,.4 1D5,.4 2F#5,1.8 4F#5,.7 5F#5,.7 6F#5,.7 7F#5,.7' if k % 4 < 2 else '0F#5,.7 1F#5,.7 2F#5,.7 3F#5,.7 4A5,.95 5F#5,1.8 7D5,.8', HORNS, -1)
tune(43, '0E6,.7 1E6,.7 2E6,.7 3E6,.7 4D6,.45 4.5B5,.45 5G#5,.45 5.5B5,.45 6D6,.45 6.5B5,.45 7G#5,.45 7.5B5,.45', BRASS, -4); stacked(43, '0E6,.7 1E6,.7 2E6,.7 3E6,.7 4D6,.9 5B5,.9 6D6,.9 7B5,.9', HORNS, -2)

# ----- The arpeggio in sixteenths. It never stops, and its top note is the one that creeps
for b in range(s.BARS):
    for k in range(16):
        a = k / 2; t = tones(b, a, 'E4' if b < 12 else 'G4' if b < 36 else 'A4')
        if b < 4 and a < 4 and a in (0, .5, 1, 1.5, 2, 3, 3.5): continue
        i = (0, 1, 2, 1, 0, 1, 2, 3, 0, 1, 2, 1, 3, 2, 1, 2)[k] if 4 <= b < 12 else (0, 2, 1, 3, 2, 1, 3, 2)[k % 8]
        s.fm(3, b, a, .47, t[i], CREEP, (1 if 4 <= b < 12 else 6) + (0 if k % 4 == 0 else 3), 0)

# ----- The bass: low, low, high, high, in sixteenths, as if somebody was after it. He is. It always runs into the next bar
def bass(b, a, l, n, loud): s.fm(1, b, a, l * .92, n + 12, HAMMER, -5 if loud else -3)
for b in range(s.BARS):
    if b < 4:
        for a, l in ((0, .45), (.5, .45), (1, 1.6), (3, .45), (3.5, .45)): bass(b, a, l, root(b, 0), True)
        for k in range(8):
            r = root(b, 4); nx = root(b + 1); bass(b, 4 + k / 2, .5, (r + (0, 0, 12, 12, 0, 0, 12, 12)[k]) if b % 2 == 0 or k < 5 else r + (0, 0, 0, 0, 0, 7, 10, 12)[k], k % 4 == 0)
        continue
    for k in range(16):
        a = k / 2; r = root(b, a); n = r + (0, 0, 12, 12)[k % 4]; nx = root(b + 1)
        if b % 4 == 3 and k >= 12: n = [r + 12, r + 10, r + 7, nx - 1 if nx - 1 != r else nx + 2][k - 12]
        elif b % 2 == 1 and k >= 14: n = nx + (-2, -1)[k - 14] if nx >= r else nx + (2, 1)[k - 14]
        elif 20 <= b < 28 and k in (6, 7): n = r + (7, 10)[k - 6]
        bass(b, a, .5, n, k % 4 == 0)

# ----- The squares: chords on the off beats, and a tick-tock two octaves up
for b in range(s.BARS):
    for a in (1, 3, 5, 7):
        if b < 4 and a < 4: continue
        s.psg(1, b, a, .6, tones(b, a)[2] + 12, 3, 4); s.psg(2, b, a, .6, tones(b, a)[1] + 12, 3, 5)
    for a in (0, 2, 4, 6):
        if b >= 12: s.psg(2, b, a, .4, tones(b, a)[3] + 12, 2, 5)
        if b >= 20: s.psg(1, b, a + .5, .3, tones(b, a)[0] + 24, 2, 7)

# ----- The drums: four on the floor as in the original, a snare that answers, and he falls over the toms at the end of each line
for b in range(s.BARS):
    if b < 4: hits = [(0, SLAM if b % 2 == 0 else BIG), (.5, SNARE), (1, BIG), (3, SNARE), (3.5, SNARE), (4, STOMP), (5, SNARE), (6, KICK), (6.5, SNARE), (7, SNARE)] if b != 3 else [(0, SLAM), (.5, SNARE), (1, BIG), (3, SNARE), (3.5, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    elif b < 12: hits = [(0, STOMP), (1, KICK), (2, SNARE), (3, KICK), (4, KICK), (4.5, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, KICK), (1, KICK), (2, SNARE), (3, KICK), (4, KICK), (5, SNARE), (6, SNARE), (6.5, SNARE), (7, SNARE)]
    elif b < 20 or b >= 36: hits = [(0, KICK), (.5, SNARE), (1, SNARE), (2, STOMP), (3, SNARE), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)] if b % 4 < 2 else [(0, STOMP), (1, SNARE), (2, KICK), (3, SNARE), (4, KICK), (4.5, KICK), (5, SNARE), (6, KICK), (7, SNARE), (7.5, SNARE)]
    elif b < 28: hits = [(0, STOMP), (1, KICK), (2, BIG), (3, KICK), (4, BIG), (5, KICK), (5.5, KICK), (6, SNARE), (7, KICK), (7.5, SNARE)]
    else: hits = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)] if b % 2 == 0 else [(0, STOMP), (1, SNARE), (1.5, KICK), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (6, SNARE), (7, SNARE)]
    if b in (4, 12, 20, 28, 36): hits[0] = (0, SLAM)
    if b in (11, 19, 27, 35, 43): hits = [(0, STOMP), (1, SNARE), (2, KICK), (3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, SNARE), (7, HEY if b in (19, 35) else BIG)]
    done = {}
    for a, n in hits: done[a] = n
    for a, n in sorted(done.items()): s.drum(b, a, n)
    for k in range(16):
        if b < 4 and k < 8: continue
        s.psg(3, b, k / 2, .45, 0, 2 if k % 4 == 2 else 1, 1 if k % 4 == 2 else 3 if k % 2 == 0 else 6)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + 4, pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
if __name__ == '__main__': s.finish(sys.argv[1])
