# Wawario Land, where those end up who he catches. A fairground that one man built in an afternoon: a happy old tune for organ, slap bass and far too many whistles, and nobody checked
# the music box. His four knocks are in there, for once in a good mood. Own composition, wish by heccfluffin. C major, and D flat once he gets excited.
# Writes a file for the game's own sound driver: python3 wawaland.py wawaland.smps
import sys
from songkit import *
import songkit
s = Song(11, 32); s.swing = True
KNUCKLES = 0x0ef7c6
FAIR, SLAP = s.voice(CARNIVAL, 0, True), s.voice(CARNIVAL, 1)
PIPE, WHISTLE = s.voice(CARNIVAL, 3, True), s.voice(CARNIVAL, 4)
STAB, BRASS, BELLS, ORGAN = s.voice(SHARED, 0x06), s.voice(SHARED, 0x0a, True), s.voice(SHARED, 0x10), s.voice(SHARED, 0x18)
HORNS = s.voice(KNUCKLES, 6, True)
UP.update({PIPE: -12, WHISTLE: -12})
SNARE2, WOO, HEY, COMEON, SLAM = 0x93, 0xa9, 0xb6, 0xa5, 0xc0

A = 'C A7 D7 G7 C C7 F|Fm C|G7'
SLY = 'Am Am E7 E7 Am D7 Ab G7'
BOX = 'C G7 C F#'
UPA = 'Db Bb7 Eb7 Ab7 Db Db7 F#|F#m Db|Ab7'
PROG = ('C G7 ' + A + ' ' + SLY + ' ' + BOX + ' ' + UPA + ' Ab7 G7').split(); assert len(PROG) == s.BARS, len(PROG)
INTRO, A0, B0, C0, D0, END = 0, 2, 10, 18, 22, 30
def ch(b, a): c = PROG[b].split('|'); return chord(c[-1] if a >= 4 else c[0], 'E4')

def oompah(b, loud=0, offs=(1, 3, 5, 7)):
    # Low on the beat, the chord after it, as old as fairgrounds are. But the bass player would rather be in a funk band
    low, _ = ch(b, 0); low2, _ = ch(b, 4); fifth = low + 7 if low < p('G2') else low - 5
    for a, n, l in ((0, low, 1.2), (2, fifth, .8), (4, low2 if low2 != low else low, 1.2), (6, fifth if low2 == low else low2 + (7 if low2 < p('G2') else -5), .8)): s.fm(1, b, a, l, n, SLAP, 2)
    for a, n in (((3.5, low + 12), (7, low + 10), (7.5, low + 11)) if b % 2 else ((1.5, low + 12), (5.5, low + 12), (7.5, fifth))): s.fm(1, b, a, .45, n, SLAP, 5)
    for a in offs:
        c = ch(b, a)[1]; s.fm(3, b, a, .45, c[0], STAB, 9 - loud, 1); s.fm(4, b, a, .45, c[1], STAB, 9 - loud, -1); s.psg(1, b, a, .45, c[2] + 12, 0, 4)
def tune(start, part, ins, vol, under=None, up=0):
    s.play(2, start, part, ins, vol, 0, up)
    if under:
        for k, t in part.items():
            for a, n, l in notes(t):
                c = [x + o for x in ch(start + k, a)[1] for o in (-24, -12, 0, 12)]; s.fm(5, start + k, a, l * .95, max(x for x in c if x <= n + up - 3), under, vol + 5, 1)
def beat(b, line):
    for k, c in enumerate(line.replace(' ', '')):
        if c != '.': s.drum(b, k / 2, {'K': 0x97, 'S': SNARE2, 'B': BOOM, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'C': CRASH, 'W': WOO, 'H': HEY, 'O': COMEON, 'X': SLAM}[c])
def hats(b, line='x.x.x.x.x.x.x.x.'):
    for k, c in enumerate(line):
        if c == 'x': s.psg(3, b, k / 2, .4, p('B5'), 2 if k % 4 else 1, 6)
for b in range(A0, C0): hats(b)
for b in range(D0, END): hats(b, 'x.xxx.xxx.xxx.xx')

# ----- Step right up (0-1)
tune(INTRO, {0: '0C5,.6 1C5,.6 2C5,.6 3C5,.6 4D5,.8 5C5,1.6', 1: '0G5,.45 .5F#5,.45 1F5,.45 1.5E5,.45 2D5,.45 2.5C5,.45 3B4,.9 4G4,.9 5A4,.9 6B4,.9 7D5,.9'}, FAIR, 2, ORGAN)
for a in (0, 1, 2, 3, 4, 5):
    low, c = ch(0, a); s.fm(1, 0, a, .6, low, SLAP, 1); s.fm(3, 0, a, .6, c[0], STAB, 7, 1); s.fm(4, 0, a, .6, c[1], STAB, 7, -1)
beat(0, 'X.S.X.S.X.X...H.'); oompah(1); beat(1, 'K...S...K.K.1234')

# ----- The tune (2-9), and the one that comes back half a step higher, because he wants it bigger (22-29)
TUNE = {0: '0G4,.6 1G4,.6 2G4,.6 3G4,.6 4A4,.9 5G4,1.6 7E4,.45 7.5G4,.45', 1: '0C#5,.6 1C#5,.6 2C#5,.6 3C#5,.6 4E5,.9 5C#5,1.6 7A4,.45 7.5C#5,.45',
        2: '0D5,1.4 1.5C5,.45 2A4,.9 3F#4,.9 4A4,.9 5C5,.9 6D5,1.4 7.5E5,.45', 3: '0F5,.9 1D5,.45 1.5B4,.45 2F5,.9 3D5,.45 3.5B4,.45 4G4,.9 5A4,.45 5.5B4,.45 6D5,1.6',
        4: '0E5,.6 1E5,.6 2E5,.6 3E5,.6 4G5,.9 5E5,1.6 7C5,.45 7.5E5,.45', 5: '0G5,1.4 1.5E5,.45 2Bb4,.9 3C5,.9 4E5,.9 5G5,.9 6Bb5,1.6',
        6: '0A5,.9 1F5,.45 1.5A5,.45 2C6,1.8 4G#5,.9 5F5,.45 5.5G#5,.45 6C6,1.6', 7: '0G5,.9 1E5,.9 2C5,.9 3E5,.45 3.5D5,.45 4D5,.9 5B4,.9 6G4,1.6'}
BEATS = ['K..K S..K K.K. S..K', 'K..K S... K.KK S.S.']
tune(A0, TUNE, FAIR, 2, ORGAN); tune(D0, TUNE, FAIR, 0, BRASS, 1)
for k in range(8):
    oompah(A0 + k); beat(A0 + k, 'K..KS...K.K.S1W.' if k == 7 else 'K..KS...K.K.S.H.' if k == 3 else BEATS[k % 2]); oompah(D0 + k, 3); beat(D0 + k, 'C..KS..KK.K.S..K' if k == 0 else 'K..KS..KK.KKS.SS' if k % 4 == 3 else BEATS[k % 2])
# Whistles that have an opinion on everything, the second time
for k, t in {0: '5.5C6,.3 6E6,.3 6.5G6,.9', 1: '5.5C#6,.3 6E6,.3 6.5G6,.9', 3: '2.5D6,.4 3.5F6,.4 6.5G6,.4 7F6,.4 7.5D6,.4', 4: '5.5G6,.3 6E6,.3 6.5C6,.9', 7: '1.5G6,.4 2.5E6,.4 3.5C6,.4 6.5B5,.4 7D6,.4 7.5G6,.4'}.items():
    for a, n, l in notes(t): s.psg(2, D0 + k, a, l, n + 1, 0, 2)

# ----- Behind the tents (10-17): what it costs, and who pays for it
SLYER = {0: '0A3,.9 1C4,.45 1.5E4,.45 2A4,.9 3G#4,.9 4A4,.45 4.5E4,.45 5C4,.9 6A3,1.6', 1: '0.5A3,.45 1C4,.45 1.5D4,.45 2D#4,.45 2.5E4,1.4 4C5,.9 5B4,.45 5.5A4,.45 6E4,1.6',
         2: '0G#3,.9 1B3,.45 1.5D4,.45 2G#4,.9 3E4,.9 4B4,.45 4.5G#4,.45 5E4,.9 6D4,1.6', 3: '0.5E4,.45 1G#4,.45 1.5B4,.45 2D5,1.8 4C5,.45 4.5B4,.45 5G#4,.9 6E4,1.6',
         4: '0A4,.6 1A4,.6 2A4,.6 3A4,.6 4C5,.9 5A4,1.6', 5: '0F#4,.6 1F#4,.6 2F#4,.6 3F#5,.9 4D5,.9 5C5,.45 5.5A4,.45 6F#4,1.6', 6: '0C5,.9 1G#4,.45 1.5C5,.45 2D#5,1.8 4G#5,.9 5D#5,.45 5.5C5,.45 6G#4,1.6', 7: '0G4,.45 .5G4,.45 1B4,.9 2D5,.9 3F5,.9 4G5,2.6'}
tune(B0, SLYER, HORNS, -2, BRASS)
for k in range(8):
    oompah(B0 + k, 0, (1, 3, 5, 6.5) if k % 2 else (1, 3, 5, 7)); beat(B0 + k, 'K..KS..K..K.S...' if k % 2 == 0 else 'K..KS.K.K...S.K.' if k != 7 else 'K.K.S.S.X...1234')
for k in (1, 3): 
    for a, n in ((7, 'E5'), (7.5, 'G#5')): s.fm(2, B0 + k, a, .4, p(n), WHISTLE, 2)

# ----- The music box (18-21). It has one bent tooth, and nobody told him
for k, t in {0: '0G5,.9 1E5,.9 2C5,.9 3E5,.9 4G5,.9 5A5,.9 6G5,1.6', 1: '0F5,.9 1D5,.9 2B4,.9 3D5,.9 4F5,.9 5G5,.9 6F5,1.6', 2: '0E5,.9 1G5,.9 2C6,.9 3G5,.9 4E5,.9 5D5,.9 6C5,.9'}.items():
    for a, n, l in notes(t): s.fm(2, C0 + k, a, l, n, BELLS, 1)
    low, c = ch(C0 + k, 0)
    for a, n in ((0, low + 12), (2, c[0]), (4, c[1]), (6, c[0])): s.fm(5, C0 + k, a, 1.6, n, BELLS, 7, 1); s.psg(1, C0 + k, a, 1.2, c[2] + 12, 0, 6)
    s.drum(C0 + k, 2, 0x86); s.drum(C0 + k, 6, 0x86)
s.fm(2, C0 + 2, 7, 1, p('F#5'), BELLS, -2); s.fm(5, C0 + 2, 7, 1, p('C5'), BELLS, 2, 1)      # There it is
low, c = ch(C0 + 3, 0)
for a in (2, 2.5, 3): s.fm(2, C0 + 3, a, .4, p('F#5'), BELLS, -2)                          # He hits it, and it gets worse
for a in (4,): s.fm(1, C0 + 3, a, 1, low, SLAP, 0); s.fm(3, C0 + 3, a, 1, c[0], STAB, 4, 1); s.fm(4, C0 + 3, a, 1, c[1], STAB, 4, -1); s.fm(5, C0 + 3, a, 1, c[2], BRASS, 4)
for k, n in enumerate('G#4 C5 D#5 F#5'.split()): s.fm(2, C0 + 3, 6 + k / 2, .45, p(n), FAIR, 2)     # So he turns everything up instead
beat(C0 + 3, '....1.1.X.O.1234')

# ----- And down again, in two steps, to where it starts (30-31)
tune(END, {0: '0C5,.6 1C5,.6 2C5,.6 3C5,.6 4D#5,.9 5C5,.9 6G#4,1.6', 1: '0B4,.6 1B4,.6 2B4,.6 3B4,.6 4D5,.45 4.5F5,.45 5G5,2.4'}, FAIR, 1, ORGAN)
for k in (0, 1): oompah(END + k, 2); hats(END + k)
beat(END, 'K..KS...K.K.S.K.'); beat(END + 1, 'X.S.X.S.K.S1234C'[:16])
if __name__ == '__main__': s.finish(sys.argv[1])
