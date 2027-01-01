# Tax season in Wawario's office: a typewriter that never stops, a bass that sneaks past the door, and a tune that sighs, counts, counts again, and wins. His four knocks are in there.
# Own composition, wish by heccfluffin. A minor, and A major for as long as he believes that there's a refund.
# Writes a file for the game's own sound driver: python3 wawatax.py wawatax.smps
import sys
from songkit import *
import songkit
s = Song(14, 40)
KNUCKLES = 0x0ef7c6
FAIR, SLAP = s.voice(CARNIVAL, 0, True), s.voice(CARNIVAL, 1)
PIPE = s.voice(CARNIVAL, 3, True)
STAB, BRASS, BELLS, PLUCK = s.voice(SHARED, 0x06), s.voice(SHARED, 0x0a, True), s.voice(SHARED, 0x10), s.voice(SHARED, 0x12)
HORNS = s.voice(KNUCKLES, 6, True)
UP.update({PIPE: -12})
SNARE2, WOO, HEY, SLAM = 0x93, 0xa9, 0xb6, 0xc0

OFFICE = 'Am Am Dm Am F E7 Am E7'
COUNT = 'Dm7 G7 C F Dm E7 Am E7'
REFUND = 'A F#7 Bm7 E7 A A7 D|Dm A|E7'
AUDIT = 'Am Ab G F#dim'
PROG = ('Am E7 ' + OFFICE + ' ' + OFFICE + ' ' + COUNT + ' ' + REFUND + ' ' + AUDIT + ' F E7').split(); assert len(PROG) == s.BARS, len(PROG)
INTRO, A0, A1, B0, C0, D0, END = 0, 2, 10, 18, 26, 34, 38
def ch(b, a): c = PROG[b].split('|'); return chord(c[-1] if a >= 4 else c[0], 'E4')

def bass(b, kind=0):
    # A riff with holes in it: one, the "and" of two, and then on tiptoe into the next bar
    low, _ = ch(b, 0); low2, _ = ch(b, 4); fifth = low + 7 if low < p('G2') else low - 5; to, _ = ch((b + 1) % s.BARS, 0); near = to - 1 if to > low else to + 1
    if kind == 0: part = ((0, low, .9), (1.5, low + 12, .4), (2.5, fifth, .4), (3, low, .8), (4.5, low2, .4), (5, low2 + 12, .4), (6, fifth if low2 == low else low2 + 7, .8), (7.5, near, .4))
    elif kind == 1: part = ((0, low, .8), (1, low + 12, .4), (2, fifth, .8), (3, low + 12, .4), (4, low2, .8), (5, low2 + 12, .4), (6, low2 + 4 if 'm' not in PROG[b].split('|')[-1] else low2 + 3, .8), (7, near, .8))
    else: part = ((0, low, .4), (2, low + 7, .4), (4, low, .4), (6, low + 6, .4))
    for a, n, l in part: s.fm(1, b, a, l, n, SLAP, 2 if a in (0, 4.5) else 4)
def stabs(b, at=(1, 2.5, 4, 5.5, 7), loud=0):
    for a in at: c = ch(b, a)[1]; s.fm(3, b, a, .4, c[0], STAB, 9 - loud, 1); s.fm(4, b, a, .4, c[1], STAB, 9 - loud, -1); s.psg(1, b, a, .4, c[2] + 12, 0, 5)
def tune(start, part, ins, vol, under=None, up=0):
    s.play(2, start, part, ins, vol, 0, up)
    if under is not None:
        for k, t in part.items():
            for a, n, l in notes(t):
                c = [x + o for x in ch(start + k, a)[1] for o in (-24, -12, 0, 12)]; s.fm(5, start + k, a, l * .95, max(x for x in c if x <= n + up - 3), under, vol + 5, 1)
def beat(b, line):
    for k, c in enumerate(line.replace(' ', '')):
        if c != '.': s.drum(b, k / 2, {'K': 0x97, 'S': SNARE2, 'B': BOOM, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'C': CRASH, 'W': WOO, 'H': HEY, 'X': SLAM}[c])
# Somebody's typing. Never quite the same line twice, but always to the end of it
TYPING = ['xx.xxx.xxx.xx.x.', 'x.xxxx.xx.xxx.x.', 'xxx.xx.x.xxxx.x.', 'xx.x.xxx.xx.xxx.']
def typing(b, last=False):
    for k, c in enumerate(TYPING[b % 4]):
        if c == 'x' and not (last and k >= 12): s.psg(3, b, k / 2, .3, p('B5'), 2, 5 if k % 4 == 0 else 7)
def ding(b, a=6, ins=True):      # ... and there's the bell, and back to the left it goes
    s.fm(5, b, a, .9, p('E6'), BELLS, 1, 1)
    for k, n in enumerate('E6 D6 C6 B5 A5 G#5'.split()): s.psg(2, b, a + .75 + k / 5, .15, p(n), 0, 4)

# ----- Clocking in (0-1)
for k, n in enumerate((0, 1, 2, 3)): s.fm(2, 0, n, .5, p('A4'), HORNS, 0)
s.fm(2, 0, 4, 1.4, p('E4'), HORNS, 0); typing(0); typing(1, True); beat(0, 'K.K.K.K.S.......'); beat(1, 'K..KS...K.K.1234'); bass(1); stabs(1, (1, 2.5, 4))
ding(1)

# ----- The form (2-9). And its copy, with remarks in the margin (10-17)
FORM = {0: '0A4,.5 1A4,.5 2A4,.5 3A4,.5 4C5,.9 5B4,.45 5.5A4,.45 6E4,1.6', 1: '1.5E4,.45 2G#4,.45 2.5A4,1.3 4B4,.45 4.5C5,1.4 6.5B4,.45 7A4,.45 7.5G#4,.45',
        2: '0D5,.5 1D5,.5 2D5,.5 3D5,.5 4F5,.9 5E5,.45 5.5D5,.45 6A4,1.6', 3: '1.5C5,.45 2B4,.45 2.5A4,1.3 4E5,.45 4.5D#5,.45 5E5,1.8',
        4: '0F5,1.3 1.5E5,.45 2C5,.9 3A4,.9 4D5,1.3 5.5C5,.45 6A4,1.6', 5: '0E5,1.3 1.5D5,.45 2B4,.9 3G#4,.9 4D5,1.3 5.5B4,.45 6G#4,1.6',
        6: '0A4,.45 .5B4,.45 1C5,.45 1.5B4,.45 2A4,.9 3E5,1.8 5.5D#5,.45 6E5,1.6', 7: '0G#4,.5 1B4,.5 2D5,.5 3E5,1.2'}
tune(A0, FORM, HORNS, 0)
for k in range(8):
    b = A0 + k; bass(b); stabs(b); typing(b, k in (3, 7)); beat(b, 'K..KS...K.K.S.S.' if k == 3 else 'K..KS...K...1234' if k == 7 else ('K..KS..KK.K.S...', 'K..KS...K.KKS..K')[k % 2])
    if k in (3, 7): ding(b, 7 if k == 3 else 5)
tune(A1, FORM, FAIR, 1, PLUCK)
MARGIN = {0: '6.5E6,.3 7D#6,.3 7.5E6,.3', 1: '0E6,.45 .5C6,.45 1A5,.45', 2: '6.5A6,.3 7G#6,.3 7.5A6,.3', 3: '0A6,.45 .5F6,.45 1D6,.45 6.9E6,.3 7.4G#6,.3', 5: '7E6,.3 7.5F6,.3', 6: '4.6A6,.4', 7: '4.5E6,.3 5D6,.3 5.5B5,.3 6G#5,.3 6.5E5,.6'}
for k, t in MARGIN.items():
    for a, n, l in notes(t): s.psg(2, A1 + k, a, l, n, 0, 3)
for k in range(8):
    b = A1 + k; bass(b); stabs(b, loud=1); typing(b, k == 7); beat(b, 'C..KS..KK.K.S...' if k == 0 else 'K..KS..SK.K.S.H.' if k == 3 else 'K.K.S.S.K.1.2.34' if k == 7 else ('K..KS..KK.K.S...', 'K..KS...K.KKS..K')[k % 2])

# ----- Adding it all up (18-25): one, two, three, carry the garlic
SUMS = {0: '0D4,.4 .5D4,.4 1F4,.4 1.5F4,.4 2A4,.4 2.5A4,.4 3C5,1.4 5D5,.45 5.5C5,.45 6A4,.9 7F4,.9', 1: '0D4,.4 .5D4,.4 1G4,.4 1.5G4,.4 2B4,.4 2.5B4,.4 3D5,1.4 5F5,.45 5.5D5,.45 6B4,.9 7G4,.9',
        2: '0E4,.4 .5E4,.4 1G4,.4 1.5G4,.4 2C5,.4 2.5C5,.4 3E5,1.4 5G5,.45 5.5E5,.45 6C5,.9 7G4,.9', 3: '0F4,.4 .5F4,.4 1A4,.4 1.5A4,.4 2C5,.4 2.5C5,.4 3F5,1.4 5A5,.45 5.5F5,.45 6C5,.9 7A4,.9',
        4: '0A4,.4 .5A4,.4 1D5,.4 1.5D5,.4 2F5,.4 2.5F5,.4 3A5,1.4 5A5,.45 5.5F5,.45 6D5,1.6', 5: '0G#5,.9 1E5,.9 2D5,.9 3B4,.9 4G#4,.45 4.5B4,.45 5D5,.45 5.5E5,.45 6G#5,1.6',
        6: '0A5,.5 1A5,.5 2A5,.5 3A5,.5 4G#5,.9 5A5,1.4', 7: '0E5,.45 .5D#5,.45 1E5,.45 1.5F5,.45 2E5,.45 2.5D5,.45 3B4,.9'}
tune(B0, SUMS, PLUCK, -1, BELLS)
for k in range(8):
    b = B0 + k; bass(b, 1); stabs(b, (1, 3, 5, 7) if k < 6 else (1, 2.5, 4)); typing(b); beat(b, 'K...S...K...S.1.' if k % 2 == 0 else 'K...S...K.K.S.12' if k < 7 else 'K.K.K.K.X.H.1234')
for a, n in ((3.5, 'E3'), (4.5, 'E3'), (6, 'G#3'), (7, 'B3')): s.fm(2, B0 + 7, a + .5, .4, p(n), HORNS, 0)      # Hang on. That can't be right... or can it?

# ----- A refund! (26-33)
WIN = {0: '0E5,.5 1E5,.5 2E5,.5 3E5,.5 4F#5,.9 5E5,1.4 6.5C#5,.45 7E5,.9', 1: '0A#4,.5 1A#4,.5 2A#4,.5 3A#4,.5 4C#5,.9 5E5,1.4 6.5C#5,.45 7A#4,.9',
       2: '0B4,1.3 1.5D5,.45 2F#5,.9 3A5,1.8 5F#5,.45 5.5D5,.45 6B4,1.6', 3: '0G#5,.9 1F#5,.45 1.5E5,.45 2D5,.9 3B4,.9 4E5,.45 4.5F#5,.45 5G#5,.9 6B5,1.6',
       4: '0A5,.5 1A5,.5 2A5,.5 3A5,.5 4B5,.9 5A5,1.4 6.5E5,.45 7C#5,.9', 5: '0G5,1.3 1.5E5,.45 2C#5,.9 3A4,.9 4C#5,.45 4.5E5,.45 5G5,.9 6A5,1.6',
       6: '0F#5,.9 1A5,.9 2D6,1.8 4F5,.9 5A5,.9 6D6,1.6', 7: '0C#6,.9 1A5,.9 2E5,.9 3C#5,.9 4B4,.45 4.5D5,.45 5G#5,.9 6E5,1.2'}
tune(C0, WIN, BRASS, -1, FAIR)
for k in range(8):
    b = C0 + k; bass(b, 1 if k % 4 == 1 else 0); stabs(b, loud=2); typing(b); beat(b, 'C..KS..KK.K.S.H.' if k == 0 else 'K..KS..KK.KKS.W.' if k == 3 else 'K.K.S.S.K.S.1234' if k == 7 else ('K..KS..KK.K.S..K', 'K..KS..KK.KKS.S.')[k % 2])
for k, t in {0: '5.5A6,.3 6C#7,.3 6.5E7,.5', 2: '5B6,.3 5.5D7,.3 6F#7,.8', 4: '5.5A6,.3 6C#7,.3 6.5E7,.5', 6: '2.5A6,.3 3F#6,.3 3.5D6,.3 6.5A6,.3 7F6,.3 7.5D6,.3'}.items():
    for a, n, l in notes(t): s.psg(2, C0 + k, a, l, n - 12, 0, 3)

# ----- Steps in the corridor (34-37). Look busy
STEPS = {0: '0A3,.5 1A3,.5 2A3,.5 3A3,.5 4C4,1.2 6A3,.9', 1: '0G#3,.5 1G#3,.5 2G#3,.5 3G#3,.5 4D#4,1.2 6C4,.9', 2: '0G3,.5 1G3,.5 2G3,.5 3G3,.5 4D4,1.2 6B3,.9', 3: '0F#3,.5 1F#3,.5 2F#3,.5 3F#3,.5 4A3,.9 5C4,2.4'}
tune(D0, STEPS, HORNS, -1)
for k in range(4):
    b = D0 + k; bass(b, 2); beat(b, 'K...1...K...1...' if k < 3 else 'K...1...K.......')
    for a in (1, 3, 5, 7): s.psg(3, b, a, .3, p('B5'), 2, 6)
    for a, n in ((5, 'E6'), (5.5, 'D#6'), (7, 'E6')) if k < 3 else (): s.psg(2, b, a, .3, p(n) - k, 0, 5)
s.fm(5, D0 + 3, 7, .9, p('E6'), BELLS, 1, 1)

# ----- He's gone. Where were we? (38-39)
tune(END, {0: '0F5,.5 1F5,.5 2F5,.5 3F5,.5 4A5,.9 5F5,.45 5.5C5,.45 6A4,1.6', 1: '0G#4,.45 .5B4,.45 1D5,.45 1.5E5,.45 2G#5,1.6 4E5,.9'}, FAIR, 1, PLUCK)
for k in (0, 1): bass(END + k); stabs(END + k, (1, 2.5, 4, 5.5) if k == 0 else (1, 2.5)); typing(END + k, k == 1)
beat(END, 'C..KS...K.K.S.K.'); beat(END + 1, 'K.K.S.S.K...1234'); ding(END + 1, 6)
if __name__ == '__main__': s.finish(sys.argv[1])
