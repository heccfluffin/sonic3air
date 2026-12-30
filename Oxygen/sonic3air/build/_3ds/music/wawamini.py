# When Wawario has beaten up a mini boss: Robotnik's smaller boss theme, on that theme's own instruments, only he has walked into it.
# From the original come its flow and its order of things: the stabs, the bass that hammers octaves in sixteenths without ever breathing, the arpeggio whose top note creeps up and
# back again (E, F, F sharp, F), the horns that hold their notes and come in an eighth too early, and its tune with a second player running after it. The tempo is the original's, too.
# From him comes everything on top: his four knocks, the step up, and back. Where the horns come in too early, his last note lands, so it's the knocks that push the creeping note up.
# Later there's the song with everybody's name in it (wawario.py), the fair that laughs about him, and in the end both tunes at once.
# A minor, 150 beats per minute.
# Writes a file for the game's own sound driver: python3 wawamini.py wawamini.smps
# There's no sound in here, only numbers: the driver takes the instruments and the drums from the player's ROM.
import sys
from songkit import *
MINI, BOSS = 0x0ece64, 0x0ed315           # Where the two boss themes have their instruments
song = s = Song(12, 42)
LEAD, HAMMER, CREEP, HIGH, WIDE = [s.voice(MINI, k, k != 1 and k != 2) for k in range(5)]
HORNS, GRUNT, BRASS = s.voice(BOSS, 3, True), s.voice(BOSS, 4), s.voice(BOSS, 5, True)
FAIR = s.voice(CARNIVAL, 0, True)
STOMP, SLAM, HEY, BIG = 0xc3, 0xc0, 0xb6, 0x9f

# With a | there are two chords in a bar, behind a / there's the note the bass stays on
PROG = ('Am Am ' +                                                  # The door: Robotnik's stabs, then his knocks
        'Am F/A D/A F/A ' * 2 +                                     # It creeps, and he pushes
        'F G Am Am|G F G Am E7 ' +                                  # The old tune. Behind it, somebody knocks
        'Am Am E7 Am Am Am C|F E7 ' +                                 # His song
        'Am F/A D/A F/A Dm Am F E7 ' +                              # It creeps again, and the fair laughs
        'F G Am Am|G F G Am E7').split()                            # Both of them at once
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
def horn(ch, b, text, vol=-1, up=0, below=0, ins=HORNS, short=.92):
    for a, n, l in notes(text): s.fm(ch, b, a, l * short, low(b, a, n + up, below) if below else n + up, ins, vol, 1 if ch == 5 else -1)

# His knocks. The last note belongs to the horns
def hook(top): return '0A4,.7 1A4,.7 2A4,.7 3A4,.7 4C5,.95 5A4,1.7 7%s,.9' % top

# ----- The door
STABS = '0E5,.4 .5E5,.4 1E5,.9 3E5,.4 3.5E5,.4 4E5,.9'
tune(0, STABS + ' 6E5,.45 6.5G5,.45 7G#5,.9', BRASS, -3); horn(5, 0, STABS + ' 6E5,.45 6.5G5,.45 7G#5,.9', -1, 0, 1); horn(4, 0, STABS, -1, 0, 2)
tune(1, hook('E5'), BRASS, -3, 12); horn(5, 1, hook('E5'), -2); horn(4, 1, hook('E5'), -1, 12, 1)

# ----- It creeps, always an eighth too early, and it's his last knock that pushes it
def creeping(at, bars, vol):
    for k in range(bars):
        top, under = (('E5', 'C5'), ('F5', 'C5'), ('F#5', 'D5'), ('F5', 'C5'))[k % 4]
        start = 0 if k == 0 else -1; l = 7 - start
        s.fm(5, at + k, start, l * .97, p(top), LEAD, vol, 1); s.fm(4, at + k, start, l * .97, p(under), LEAD, vol + 1, -1)
creeping(2, 8, -1)
for k, top in enumerate(('F5', 'F#5', 'F5', 'E5', 'F5', 'F#5', 'F5')): tune(2 + k, hook(top), HORNS if k < 4 else BRASS, -3 if k < 4 else -4, 0 if k < 4 else 12)
tune(9, '0A5,.7 1A5,.7 2A5,.7 3A5,.7 4C6,.95 5A5,.45 5.5F5,.45 6C5,.45 6.5D5,.45 7E5,.9', BRASS, -4)

# ----- The old tune as it was, and the second player who runs after it. The four knocks are behind it all the time
OLD = {0: '2A4,1.8 4G5,1.8 6F5,.9 7E5,1.8', 1: '2D5,1.8 4F5,1.8 6E5,.9 7C5,2.8', 2: '3C5,.45 3.5C5,.45 4C5,.9 5D5,.9 6C5,.9 7E5,4.6', 4: '2A4,1.8 4G5,1.8 6F5,.9 7E5,1.8', 5: '2D5,1.8 4F5,1.8 6E5,.9 7A5,4.6'}
def old(at, ins, vol, echo):
    for k, text in OLD.items():
        tune(at + k, text, ins, vol)
        if echo:
            for a, n, l in notes(text): s.fm(5, at + k, a + 1.5, min(l, 1.8) * .9, n, ins, vol + 9, 1)
old(10, HIGH, -5, True)
for b in range(10, 18):
    if b in (13, 17): continue
    for a, l in ((0, .7), (1, .7), (2, .7), (3, .7), (4, .95), (5, 1.7)): s.fm(4, b, a, l * .9, max(x + o for x in tones(b, a) for o in (-12, 0) if x + o <= (74 if a == 4 else 70)), HORNS, 1 if a == 4 else 3, -1)
# In its two long breaths, he answers
tune(13, '4B4,.95 5G4,1.4 6.5A4,.45 7B4,.9', HORNS, -2); horn(4, 13, '0A4,.7 1A4,.7 2A4,.7 3A4,.7 4B4,.95 5G4,1.4 6.5A4,.45 7B4,.9', -1)
tune(17, '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4G#5,.95 5E5,.9 6G#5,.45 6.5B5,.45 7D6,.9', BRASS, -3); horn(4, 17, '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4G#5,.95 5E5,.9 6G#5,.45 6.5B5,.45 7D6,.9', -1, 0, 1); horn(5, 17, '4B4,.95 5G#4,.9 6B4,.45 6.5D5,.45 7E5,.9', 0)

# ----- The song with everybody's name in it
SONG = ['0A4,.8 1A4,.8 2A4,.8 3A4,.8 4C5,.95 5A4,2.6', '0A4,.8 1A4,.45 1.5A4,.9 3A4,.45 3.5A4,.45 4C5,.95 5A4,1.6 7C5,.9', '0B4,.8 1B4,.8 2B4,.8 3B4,.8 4B4,.9 5G#4,.9 6B4,.9 7C5,.95', '0A4,3.2',
        '1A4,.8 2A4,1.6 4A4,.8 5A4,.8 6A4,.8 7A4,.8', '1A4,.45 1.5A4,.45 2A4,.8 3A4,1.6 5A4,.8 6C5,.8 7D5,.9', '0C5,.95 1C5,.8 2D5,.8 3E5,1.6 5F5,1.6 7E5,.9', '0D5,.45 .5E5,.45 1D5,.9 2B4,.9 3G#4,.9 4E5,3.4']
def singing(at):
    for k, text in enumerate(SONG):
        tune(at + k, text, BRASS, -4, 12); horn(5, at + k, text, -1); horn(4, at + k, text, 0, 12, 1)
singing(18)
tune(21, '4E6,.45 4.5D6,.45 5C6,.45 5.5A5,.45 6E5,.45 6.5G5,.45 7G#5,.9', FAIR, -3)

# ----- It creeps again, and the fair laughs at both of them
creeping(26, 4, 0)
LAUGH = ['0A5,.9 1.5A5,.45 2G#5,.45 2.5A5,.45 3C6,1.6 5A5,.45 5.5G#5,.45 6A5,.45 6.5E5,.45 7F5,.9', '0A5,1.4 2F5,.45 2.5E5,.45 3F5,.9 4C6,.45 4.5B5,.45 5A#5,.45 5.5A5,1.4 7F#5,.9', '0A5,.9 1.5A5,.45 2G#5,.45 2.5A5,.45 3D6,1.6 5A5,.45 5.5G#5,.45 6A5,.45 6.5F#5,.45 7F5,.9', '0C6,.9 1.5A5,.45 2G5,.45 2.5F5,.45 3A5,1.6 5F5,.45 5.5G5,.45 6A5,.9 7C6,.9']
for k, text in enumerate(LAUGH): tune(26 + k, text, FAIR, -4)
CLIMB = ['0D5,.7 1D5,.7 2D5,.7 3D5,.7 4F5,.95 5D5,1.7 7A5,.9', '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4A5,.95 5E5,1.7 7C6,.9', '0F5,.7 1F5,.7 2F5,.7 3F5,.7 4A5,.95 5F5,.9 6A5,.9 7C6,.9', '0B5,.7 1B5,.7 2B5,.7 3B5,.7 4D6,.95 5B5,.9 6G#5,.45 6.5B5,.45 7E6,.9']
for k, text in enumerate(CLIMB): tune(30 + k, text, BRASS, -4); horn(5, 30 + k, text, -1, 0, 1); horn(4, 30 + k, text, 0, 0, 2)

# ----- Both at once: the old tune on top, his knocks in all the horns
old(34, HIGH, -6, False)
tune(37, '4B5,.95 5G5,1.4 6.5A5,.45 7B5,.9', BRASS, -4); tune(41, '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4G#5,.95 5E5,.45 5.5G#5,.45 6B5,.45 6.5D6,.45 7E6,.9', BRASS, -3)
for k, text in enumerate(('0C5,.7 1C5,.7 2C5,.7 3C5,.7 4F5,.95 5C5,2.4', '0B4,.7 1B4,.7 2B4,.7 3B4,.7 4D5,.95 5B4,2.4', '0A4,.7 1A4,.7 2A4,.7 3A4,.7 4C5,.95 5A4,1.7 7E5,.9', '0E5,.7 1E5,.7 2E5,.7 3E5,.7 4D5,.95 5B4,1.4 6.5C5,.45 7D5,.9',
                          '0C5,.7 1C5,.7 2C5,.7 3C5,.7 4F5,.95 5C5,2.4', '0B4,.7 1B4,.7 2B4,.7 3B4,.7 4D5,.95 5B4,1.7 7C5,.9', '0A4,.7 1A4,.7 2A4,.7 3A4,.7 4C5,.95 5A4,1.7 7E5,.9', '0B4,.7 1B4,.7 2B4,.7 3B4,.7 4D5,.95 5B4,.9 6D5,.9 7G#5,.9')):
    horn(5, 34 + k, text, -1); horn(4, 34 + k, text, 0, 0, 1)

# ----- The arpeggio. While it creeps, it runs in sixteenths and its top note is the one that creeps. Under the tunes, it climbs in eighths, as in the original
CREEPS = [b for b in range(s.BARS) if 2 <= b < 10 or 26 <= b < 30]
for b in range(2, s.BARS):
    for k in range(16):
        a = k / 2
        if b in CREEPS: s.fm(3, b, a, .47, [p('A4'), p('C5') if b % 4 != 0 or b >= 26 and b != 28 else p('D5'), p(('E5', 'F5', 'F#5', 'F5')[(b - 2) % 4]), p('C5') if b % 4 != 0 or b >= 26 and b != 28 else p('D5')][k % 4], CREEP, 3 if k % 4 == 2 else 6, 0)
        elif k % 2 == 0: t = tones(b, a, 'F4' if b < 34 else 'G4'); s.fm(3, b, a, .92, t[(k // 2) % 4], CREEP, 4 if k % 8 == 0 else 7, 0)

# ----- The bass: low, low, high, high, in sixteenths, as if somebody was after it. At the end of each line it runs into the next one
def bass(b, a, l, n, loud): s.fm(1, b, a, l * .92, n + 12, HAMMER, -5 if loud else -3)
for b in range(s.BARS):
    if b == 0:
        for a, l in ((0, .45), (.5, .45), (1, .9), (3, .45), (3.5, .45), (4, .9)): bass(b, a, l, root(b), True)
        for a, i in ((6, 0), (6.5, 7), (7, 10), (7.5, 11)): bass(b, a, .45, root(b) + i, False)
        continue
    if b == 1:
        for a, i, l in ((0, 0, .7), (1, 0, .7), (2, 0, .7), (3, 0, .7), (4, 3, .9), (5, 0, .9), (6, 7, .45), (6.5, 10, .45), (7, 12, .45), (7.5, 11, .45)): bass(b, a, l, root(b) + i, True)
        continue
    for k in range(16):
        a = k / 2; r = root(b, a); n = r + (0, 0, 12, 12)[k % 4]; nx = root(b + 1)
        if b in (9, 17, 25, 33, 41) and k >= 12: n = [r + 12, r + 10, r + 7, nx - 1 if nx - 1 != r else nx + 2][k - 12]
        elif b not in CREEPS and b % 2 == 1 and k >= 14: n = nx + (-2, -1)[k - 14] if nx >= r else nx + (2, 1)[k - 14]
        elif 18 <= b < 26 and k in (8, 9) and b % 2 == 0 and name(b, 4) == 'Am': n = r + 3
        bass(b, a, .5, n, k % 4 == 0)

# ----- The squares: chords on the off beats, and a tick-tock two octaves up
for b in range(1, s.BARS):
    for a in (1, 3, 5, 7):
        if b == 1: continue
        s.psg(1, b, a, .6, tones(b, a)[2] + 12, 3, 4); s.psg(2, b, a, .6, tones(b, a)[1] + 12, 3, 5)
    for a in (0, 2, 4, 6):
        if b >= 10: s.psg(2, b, a, .4, tones(b, a)[3] + 12, 2, 5)
        if b >= 18 and b not in CREEPS: s.psg(1, b, a + .5, .3, tones(b, a)[0] + 24, 2, 7)

# ----- The drums: four on the floor as in the original. Under the tunes there's its broken beat, and at the end of each line somebody falls over the toms
for b in range(s.BARS):
    if b == 0: hits = [(0, SLAM), (.5, SNARE), (1, BIG), (3, SNARE), (3.5, SNARE), (4, BIG), (6, SNARE), (6.5, SNARE), (7, SNARE), (7.5, SNARE)]
    elif b == 1: hits = [(0, STOMP), (1, STOMP), (2, STOMP), (3, STOMP), (4, BIG), (5, KICK), (6, TOM1), (6.5, TOM1), (7, TOM2), (7.5, TOM3)]
    elif b < 10 or 26 <= b < 30: hits = [(0, KICK), (2, KICK), (4, KICK), (6, KICK)] if b < 6 else [(0, KICK), (2, SNARE), (4, KICK), (6, SNARE), (7, KICK)]
    elif b < 18: hits = [(0, KICK), (1, KICK), (2, SNARE), (3, KICK), (4, KICK), (4.5, KICK), (5, KICK), (6, SNARE), (7, KICK)]
    elif b < 26: hits = [(0, STOMP), (1, KICK), (2, SNARE), (3, KICK), (4, BIG), (5, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, KICK), (1, KICK), (2, SNARE), (3, KICK), (4, KICK), (4.5, KICK), (5, KICK), (6, SNARE), (7, KICK), (7.5, SNARE)]
    elif b < 34: hits = [(0, STOMP), (1, KICK), (2, SNARE), (3, KICK), (4, KICK), (5, SNARE), (6, KICK), (7, SNARE)]
    else: hits = [(0, STOMP), (1, KICK), (2, SNARE), (3, KICK), (4, KICK), (4.5, KICK), (5, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, KICK), (1, KICK), (2, SNARE), (3, KICK), (4, STOMP), (5, SNARE), (6, SNARE), (7, KICK), (7.5, SNARE)]
    if b in (2, 10, 18, 26, 34): hits[0] = (0, SLAM)
    if b in (5, 13, 21, 29, 37): hits = [x for x in hits if x[0] < 6] + [(6, SNARE), (6.5, SNARE), (7, SNARE)]
    if b in (9, 17, 25, 33, 41): hits = [(0, STOMP), (1, SNARE), (2, KICK), (3, SNARE), (4, TOM1), (4.5, TOM1), (5, TOM2), (5.5, TOM2), (6, TOM3), (6.5, SNARE), (7, HEY if b in (17, 33) else BIG)]
    done = {}
    for a, n in hits: done[a] = n
    for a, n in sorted(done.items()): s.drum(b, a, n)
    for k in range(16):
        if b < 2: continue
        s.psg(3, b, k / 2, .45, 0, 2 if k % 4 == 2 else 1, 1 if k % 4 == 2 else 3 if k % 2 == 0 else 6)
for k in s.FM: s.FM[k] = [(t, l, n, ins, vol + 4, pan, x) for t, l, n, ins, vol, pan, x in s.FM[k]]
if __name__ == '__main__': s.finish(sys.argv[1])
