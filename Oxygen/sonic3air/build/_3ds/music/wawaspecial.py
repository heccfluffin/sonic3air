# The special stage while Wawario is in there. The game plays its own special stage theme from the player's ROM, all of it and as it is; there's not a note of that in here.
# What changes is who plays it: he brought his band, so the lead goes to the horns of Knuckles' theme and the solo to an organ, as on a fairground. And each time around he
# gets ten bars of his own first: his four knocks, over the special stage's own groove, and then he hands it back. Wish by heccfluffin: his, but true to the original. A, with a flat seventh.
# Writes a file for the game's own sound driver: python3 wawaspecial.py wawaspecial.smps
# What the file has: a header, his part, where the instruments are, and "JOIN": what to take from the ROM, and from where in there it goes on here instead.
import sys
from songkit import p, notes, N
ROM, BANK, SONG, VOICES, END = 0x0ee223, 0x0e8000, 0x6223, 0x6a3e, 0x6abb
E8, BAR, TEMPO = 12, 96, 37
# Each track of the theme: where it starts over, which is where his part lets go of it, and the place that says so; then how it has to be left: instrument, volume (the horns need a bit more than the theme's own lead), side, detune
TRACKS = {'dac': (0x6988, 0x6a3a), 1: (0x6278, 0x629b, 1, 16, 0, 0), 2: (0x641e, 0x64c7, 0, 15, 0, 0), 3: (0x64f2, 0x65a2, 1, 23, 1, 0), 4: (0x65cd, 0x667d, 1, 23, -1, 0), 5: (0x66a8, 0x66d1, 2, 24, 0, 0xf8),
          'a': (0x66f6, 0x6792, 12, 5), 'b': (0x67b7, 0x6853, 12, 5), 'c': (0x68c4, 0x6950, 1, 4)}
SHARED, CARNIVAL, KNUCKLES = 0x2e77d8, 0x2ceb5b, 0x0ef7c6
OWN = lambda k: BANK + VOICES + k * 25
# The first five are who plays the theme. The others are only his
BAND = [OWN(0), OWN(1), OWN(2), KNUCKLES + 6 * 25, SHARED + 0x18 * 25, SHARED + 0x0a * 25, CARNIVAL + 4 * 25, KNUCKLES + 5 * 25, SHARED + 0x06 * 25]
BASS, FANFARE, COMP, HORNS, ORGAN, BRASS, WHISTLE, RIFF, STAB = range(9)
KICK, SNARE, TOM1, TOM2, TOM3, TOM4, STOMP, WOO, GO, HEY = 0x86, 0x9b, 0x82, 0x83, 0x84, 0x85, 0xc3, 0xa9, 0xaa, 0xb6

# The chords, two in a bar: the low note, then three in the middle
CH = {'A': 'A2 E4 C#4 A3', 'G': 'G2 D4 B3 G3', 'D': 'D2 F#4 D4 A3', 'F': 'F2 F4 C4 A3', 'E': 'E2 E4 D4 G#3', 'A5': 'A2 E4 A3 A3', 'C': 'C3 G4 E4 C4'}
PROG = 'A5|A5 A|G A|G A|G A|G A|G D|D A|A F|F E|E'.split(); BARS = len(PROG)
def at(b, a): n = [p(x) for x in CH[PROG[b].split('|')[a >= 4]].split()]; return n[0], n[1:]
FM = {k: [] for k in range(1, 6)}; PSG = {k: [] for k in 'abc'}; DAC = []
def fm(ch, b, a, l, n, ins, vol, pan=0): FM[ch].append((b * BAR + round(a * E8), max(round(l * E8), 1), n, ins, vol, pan))
def psg(ch, b, a, l, n, vol, env=12): PSG[ch].append((b * BAR + round(a * E8), max(round(l * E8), 1), n, env, vol, 0))
def lead(b, text, ins=HORNS, vol=14, echo=True, under=0):
    for a, n, l in notes(text):
        fm(1, b, a, l, n, ins, vol)
        if under: fm(5, b, a, l, n - under, ins, vol + 5)
        elif echo: fm(5, b, a + 1, l, n, ins, vol + 10)              # Half a beat later, as the theme has it
def comp(b):        # The theme's own way to keep the chords going, in his chords
    for a, i, j in ((0, 0, 1), (1, 3, 2), (1.5, 1, 0), (2.5, 0, 2), (3.5, 0, 1), (4.5, 2, 2), (5, 1, 2), (5.5, 0, 2), (6.5, 2, 0), (7, 3, 1), (7.5, 0, 1)):
        c = at(b, 4 if a == 3.5 else a)[1]; c = c + [c[2] + 12]; l = .9 if a % 1 == 0 and a != 0 else .5 if a not in (1.5, 2.5, 3.5) else .9
        fm(3, b, a, l, c[j], COMP, 23, 1); fm(4, b, a, l, c[i], COMP, 23, -1); psg('a', b, a, l, c[i] + 12, 5); psg('b', b, a, l, c[j] + 12, 5)
def bass(b, text):
    for a, n, l in notes(text): fm(2, b, a, l, n, BASS, 15)
GROOVE = '0A2,1 1.5E3,1 3A2,.9 4G2,1 5.5D3,1 7G2,.9'
def hits(b, places, l=.5):      # Everybody at once
    for a in places:
        low, c = at(b, a); fm(3, b, a, l, c[1], FANFARE, 20, 1); fm(4, b, a, l, c[0], FANFARE, 20, -1); fm(2, b, a, l, low, BASS, 13); psg('a', b, a, l, c[0] + 12, 4); psg('b', b, a, l, c[1] + 12, 4)
def beat(b, line):
    for k, c in enumerate(line):
        if c != '.': DAC.append((b * BAR + k * E8 // 2, {'K': KICK, 'S': SNARE, '1': TOM1, '2': TOM2, '3': TOM3, '4': TOM4, 'X': STOMP, 'W': WOO, 'G': GO, 'H': HEY}[c]))
def hats(b, line='1111111111111111'):
    for k, c in enumerate(line):
        if c == '1': PSG['c'].append((b * BAR + k * E8 // 2, E8 // 2, 0, 1 if k % 4 != 2 else 2, 4, 0))

# ----- His knocks (0-1). Nothing else dares to play
lead(0, '0A4,.6 1A4,.6 2A4,.6 3A4,.6 4C5,.8 5A4,1.6', under=12); hits(0, (0, 1, 2, 3, 4)); hits(0, (5,), 1.6); beat(0, 'X.X.X.X.X.X...H.')
fm(1, 0, 7, .5, p('E5'), WHISTLE, 21); fm(1, 0, 7.5, .5, p('G5'), WHISTLE, 21)
lead(1, '0C5,.45 .5C#5,1 2A4,.6 3E4,.9 4G4,.6 5B4,.6 6D5,1.8', under=12); hits(1, (.5, 3, 4, 5, 6)); beat(1, 'KX....X.X.X.1234')
# ----- The groove comes in, and he struts on it (2-5)
for b in range(2, 6): comp(b); bass(b, GROOVE); hats(b)
lead(2, '0A4,.6 1A4,.6 2A4,.6 3A4,.6 4D5,.9 5B4,1.6'); beat(2, 'K..KS..K.K..SK..')
lead(3, '0.5C#5,.45 1E5,.9 2C5,.45 2.5C#5,.45 3A4,.9 4B4,.45 4.5D5,.45 5B4,.9 6.5G4,1.2'); beat(3, 'K..KS..K.K..SK..')
lead(4, '0C#5,.6 1C#5,.6 2C#5,.6 3C#5,.6 4G5,.9 5D5,1.6'); beat(4, 'K..KS..K.K..SK..')
# A laugh, all the way down
for k, n in enumerate('A5 G5 E5 C#5 B4 G4'.split()): a = (0, 2 / 3, 4 / 3, 2, 4, 14 / 3)[k]; fm(1, 5, a, .55, p(n), HORNS, 14); fm(5, 5, a, .55, p(n) - 12, HORNS, 19)
fm(1, 5, 5.5, .5, p('D5'), WHISTLE, 20); fm(1, 5, 6, .5, p('G5'), WHISTLE, 20); fm(1, 5, 6.5, 1.3, p('B5'), WHISTLE, 20); beat(5, 'K..KS..K.K..S1W.')
# ----- Once more, higher, and the whistle has an opinion (6-7)
for b in (6, 7): comp(b); hats(b)
bass(6, '0D2,1 1.5A2,1 3D3,.9 4D2,1 5.5A2,1 7D2,.9'); bass(7, '0A2,1 1.5A2,1 3E2,.9 4A2,1 5.5E2,1 7A2,.9')
lead(6, '0F#5,.6 1F#5,.6 2F#5,.6 3F#5,.6 4A5,.9 5F#5,1.6'); beat(6, 'K..KS.K..K..SK..')
fm(1, 7, .5, .45, p('E5'), WHISTLE, 20); fm(1, 7, 1, .9, p('A5'), WHISTLE, 20); fm(1, 7, 2, .45, p('G5'), WHISTLE, 20); fm(1, 7, 2.5, 1.4, p('E5'), WHISTLE, 20)
for a, n, l in notes('4C5,.45 4.5C#5,.45 5E5,.9 6C#5,.45 6.5A4,1.2'): fm(1, 7, a, l, n, HORNS, 14); fm(5, 7, a, l, n - 12, HORNS, 19)
beat(7, 'K..KS.K..K.KS.H.')
# ----- Down the stairs as the theme does it, and up into its first note (8-9)
bass(8, '0F2,1 1.5A2,1 3C3,.9 4F2,1 5.5A2,1 7C3,.9'); comp(8); hats(8); lead(8, '0F4,.6 1F4,.6 2F4,.6 3F4,.6 4A4,.9 5C5,.9 6F5,.9'); beat(8, 'K..KS..K.K..SKSS')
lead(9, '0E5,.9 1E5,.45 1.5E5,.9 3D5,.45 3.5E5,1', under=12); hits(9, (0, 1, 1.5, 3, 3.5)); beat(9, 'X.X1X2X.X.1122SS')
for k, n in enumerate('E4 G#4 B4 D5 E5 G#5'.split()): fm(1, 9, 5 + k / 2, .5, p(n), FANFARE, 21 - k // 2); fm(5, 9, 5 + k / 2, .5, p(n) - 12, FANFARE, 25 - k // 2)
for k, n in enumerate('E2 E2 G#2'.split()): fm(2, 9, 5 + k, .8, p(n), BASS, 13)

# ----- And all of it as bytes
def word(v): v += 0x8000; return bytes((v & 0xff, v >> 8))
def rest(out, n):
    while n > 0: out.extend((0x80, min(n, 0x7f))); n -= min(n, 0x7f)
def part(kind, events, leave, to):
    out = bytearray(); state = {}; now = 0; total = BARS * BAR
    def flag(name, value, *data):
        if state.get(name) != value: state[name] = value; out.extend(data)
    if kind == 'fm': out.extend((0xfa, 0xe1, 0))
    if kind == 'noise': out.extend((0xf3, 0xe7))
    events = sorted(events)
    for k, (start, length, n, ins, vol, pan) in enumerate(events):
        end = min(start + length, events[k + 1][0] if k + 1 < len(events) else total)
        if end <= start: continue
        rest(out, start - now)
        if kind == 'fm':
            flag('ins', ins, 0xef, ins); flag('vol', vol, 0xe4, 0x7f - vol); flag('pan', pan, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan]); note = 0x81 - 12 + n
            held = ins in (HORNS, WHISTLE) and length >= 14; flag('mod', held, *((0xf0, 0x08, 0x01, 0x08, 0x04) if held else (0xfa,)))
        else: flag('ins', ins, 0xf5, ins); flag('vol', vol, 0xe4, (15 - vol) << 3); note = 0xc6 if kind == 'noise' else 0x81 - 48 + n
        assert 0x81 <= note < 0xe0, (kind, n)
        out.extend((note, end - start)); now = end
    rest(out, total - now)
    if kind == 'fm': ins, vol, pan, detune = leave; out.extend((0xfa, 0xe1, detune, 0xef, ins, 0xe4, 0x7f - vol, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan]))
    else: ins, vol = leave; out.extend((0xf5, ins, 0xe4, (15 - vol) << 3))
    return bytes(out) + b'\xf6' + word(to)
def build():
    total = BARS * BAR; data = bytearray(6 + 6 * 4 + 3 * 6); at = {}
    drums = bytearray(); beats = sorted(DAC) + [(total, None)]; rest(drums, beats[0][0])
    for (s, n), (e, _) in zip(beats, beats[1:]): drums.extend((n, e - s))
    at['dac'] = len(data); data += bytes(drums) + b'\xf6' + word(TRACKS['dac'][0])
    for k in (1, 2, 3, 4, 5): at[k] = len(data); data += part('fm', FM[k], TRACKS[k][2:], TRACKS[k][0])
    for k in 'abc': at[k] = len(data); data += part('noise' if k == 'c' else 'psg', PSG[k], TRACKS[k][2:], TRACKS[k][0])
    voices = len(data)
    for v in BAND: data += b'FROM' + v.to_bytes(3, 'big') + bytes(18)
    head = word(voices) + bytes((6, 3, 1, TEMPO)) + word(at['dac']) + bytes(2) + b''.join(word(at[k]) + bytes((0, TRACKS[k][3])) for k in range(1, 6)) + b''.join(word(at[k]) + bytes((12 if k != 'c' else 0, TRACKS[k][3], 0, TRACKS[k][2])) for k in 'abc')
    data[:len(head)] = head
    data += b'JOIN' + ROM.to_bytes(3, 'big') + SONG.to_bytes(2, 'big') + (END - SONG).to_bytes(2, 'big') + bytes((len(at),)) + b''.join(TRACKS[k][1].to_bytes(2, 'big') + word(at[k]) + bytes(3) for k in at)
    assert len(data) < SONG
    return bytes(data)
if __name__ == '__main__':
    data = build(); open(sys.argv[1], 'wb').write(data); print(len(data), 'bytes,', round(BARS * BAR * 7 / 6 / 60, 1), 'seconds of his own')
