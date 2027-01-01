# Big Arms, longer. The game plays its own final boss theme from the player's ROM; there's not a note of that in here. Only its last two bars, where it climbs up and stops dead before it
# starts over, have to wait: it climbs on instead, into what's below, still with the same instruments and the same long, long, short. Then the lead takes over, and new melodies follow, at
# the theme's own pace and with somebody running right behind. At the end comes the same way of stopping dead, and the theme takes over again. Wish by heccfluffin, and "base it strongly on
# the original, the new parts as an extension of it" is how celi wanted it. E minor, 198 beats per minute.
# Writes a file for the game's own sound driver: python3 bigarms.py bigarms.smps
# What the file has: a header, the new parts, where the instruments are, and "JOIN": what to take from the ROM, and from where in there it goes on here instead.
import sys
from songkit import p, notes, N
ROM, BANK, SONG, END = 0x0e774c, 0x0e0000, 0x774c, 0x7c61
E8, BAR = 6, 48
# Each track of the theme: where it starts, its volume; where it leaves for here; where it goes on afterwards; and how it has to be left there: instrument, volume, side
TRACKS = {'dac': (0x7a8a, 0, 0x7b19, 0x7ab0), 1: (0x777c, 14, 0x783b, 0x77cd, 3, 14, 0), 2: (0x7842, 12, 0x7901, 0x7856, 1, 12, 0), 3: (0x790b, 14, 0x795b, 0x7921, 4, 14, 1), 4: (0x7965, 14, 0x79b6, 0x797b, 4, 14, -1),
          5: (0x79c0, 18, 0x7a83, 0x7a13, 3, 18, 0), 'a': (0x7b25, 2, 0x7b78, 0x7b37, 0, 2), 'b': (0x7b83, 3, 0x7c58, 0x7b93, 0, 3)}
EARLY = {'a': 192}                      # Four bars of silence in a loop: this one leaves before them
FIRST, LOOP = 2208, 2208 - 636           # How long the theme is, and the part of it that comes back
BLADE, HAMMER, CREEP, SCREAM, TOWER = range(5)
KICK, SNARE, TOM1, TOM2, TOM3 = 0x86, 0x81, 0x82, 0x83, 0x84

# ----- The chords: the low note, then three in the middle, where the theme has them, too
CH = {'Em': 'E2 G4 D4 B3', 'E': 'E2 G4 E4 B3', 'D': 'D2 F#4 D4 A3', 'C': 'C2 G4 E4 C4', 'C2': 'C2 G4 D4 C4', 'Am': 'A2 E4 C4 A3', 'F': 'F2 A4 F4 C4', 'G': 'G2 G4 D4 B3', 'F#m': 'F#2 A4 F#4 C#4', 'A': 'A2 A4 E4 C#4',
      'Bb': 'A#2 A#4 F4 D4', 'B': 'B2 F#4 D#4 B3', 'B7': 'B2 A4 F#4 D#4', 'Bm': 'B2 F#4 D4 B3', 'G/B': 'B2 G4 D4 B3'}
LIFT   = 'Bb B7'
RISE   = 'Em D C D G D C B7 Em D C D Am Bm C D'
RUNS   = 'Am Em F C Am Em F B'
ANSWER = 'Em D C D Em D C B7'
CHORUS = 'Em Em D D C C D B7'
STAIRS = 'Em F#m G A Bb B B B'
PROG = ' '.join((LIFT, RISE, RUNS, ANSWER, CHORUS, STAIRS)).split(); BARS = len(PROG)
R0, U0, A0, C0, S0 = 2, 18, 26, 34, 42
def at(b): n = [p(x) for x in CH[PROG[b]].split()]; return n[0], n[1:]
FM = {k: [] for k in range(1, 6)}; PSG = {'a': [], 'b': [], 'c': []}; DAC = []
def fm(ch, b, a, l, n, ins, vol, pan=0): FM[ch].append((b * BAR + round(a * E8), max(round(l * E8), 1), n, ins, vol, pan))
def psg(ch, b, a, l, n, vol, env=0): PSG[ch].append((b * BAR + round(a * E8), max(round(l * E8), 1), n, env, vol, 0))
def lead(b, text, ins=BLADE, vol=14, echo=True):
    for a, n, l in notes(text):
        fm(1, b, a, l, n, ins, vol)
        if echo: fm(5, b, a, l, n, ins, 18)
def three(b, hits, vol=14, ins=CREEP):
    c = at(b)[1]
    if ins == TOWER: c = [c[0], c[2] + 12, c[1]]
    for a, l in hits: fm(3, b, a, l, c[0], ins, vol, 1); fm(4, b, a, l, c[1], ins, vol, -1); psg('a', b, a, l, c[2] + 12, 3)
def bass(b, steps):
    # Eighths, as in the theme: the root, and what's above it on the way
    low, c = at(b); up = sorted(x - 12 * k for x in c for k in (1, 2) if low + 3 < x - 12 * k < low + 13)
    for k, x in enumerate(steps): 
        if x != '.': fm(2, b, k, .92, low + (12 if x == '8' else 0) if x in '18' else up[min('357'.index(x), len(up) - 1)], HAMMER, 12)
def bells(b, order, vol=4):
    c = sorted(at(b)[1]); c = c + [c[0] + 12]
    for k, x in enumerate(order): 
        if x != '.': psg('b', b, k, .9, c[int(x)] + 12, vol)
def run(b, a, text, ins=BLADE, vol=14):
    # Three notes in an eighth, a run up as the theme likes them
    for k, x in enumerate(text.split()): fm(1, b, a + k / 3, 1 / 3, p(x), ins, vol); fm(5, b, a + k / 3, 1 / 3, p(x), ins, 18)

# ----- The lift (0-1): the theme's stairs have two more steps. Every track goes on from the very note it has there, and the last step leads into the first note of what follows
def step(b, low, high, bells):
    fm(3, b, 0, 7.9, p(low), TOWER, 14, 1); fm(4, b, 0, 7.9, p(high), TOWER, 14, -1); bass(b, '11815181')
    for a, n in zip((0, 1, 2, 3, 5, 7), bells.split()): psg('b', b, a, .5, p(n), 3)
lead(0, '0D6,2.9 3A#5,2.9 6D6,1.9', SCREAM); step(0, 'F5', 'A#5', 'A#5 D5 F5 A#5 D6 A#5')
lead(1, '0D#6,2.9 3B5,1.9', SCREAM); step(1, 'F#5', 'B5', 'B5 D#5 F#5 B5 D#6 B5')
for k, n in enumerate('F#5 G5 A5 B5 C#6 D#6'.split()): fm(1, 1, 5 + k / 2, .5, p(n), BLADE, 12 + k // 3)
for k, n in enumerate('F#5 A5 B5'.split()): fm(5, 1, 5 + k, 1, p(n), BLADE, 18)

# ----- And there it is (2-17): the theme's own lead, and long, long, short, as before
CLIMB = ['0E6,2.9 3B5,2.9 6A5,1.9', '0F#5,2.9 3A5,2.9 6D6,1.9', '0E6,2.9 3C6,2.9 6G5,1.9', '0A5,3.9 4F#5,.9 5G5,.9 6A5,1.9', '0B5,2.9 3D6,2.9 6B5,1.9', '0A5,2.9 3D6,2.9 6C6,1.9', '0G5,2.9 3C6,2.9 6E6,1.9', '0D#6,3.9 4B5,.9 5A5,.9 6F#5,1.9',
         '0E5,2.9 3B5,2.9 6E6,1.9', '0D6,2.9 3A5,2.9 6B5,1.9', '0C6,2.9 3G5,2.9 6C6,1.9', '0A5,2.9 3F#5,2.9 6A5,1.9', '0C6,2.9 3A5,2.9 6C6,1.9', '0D6,2.9 3B5,2.9 6D6,1.9', '0E6,2.9 3C6,2.9 6E6,1.9', '0F#6,2.9 3D6,1.9 5A5,.9 6F#5,.9 7D5,.9']
for k in range(16):
    b = R0 + k; lead(b, CLIMB[k]); bass(b, '11815181' if k < 4 else '11518158' if k < 8 else '11818158')
    three(b, [(0, 7.8)] if k < 4 else [(0, 2.8), (3, 2.8), (6, 1.8)], 14, TOWER); bells(b, '0213.213' if k < 8 else '01230123', 4 if k < 8 else 3)

# ----- Somebody is in a hurry (18-25): runs up into a note that stays, and each time from somewhere else
UPS = [('A3 B3 C4 D4 E4 G4', 'A4'), ('E4 F#4 G4 A4 B4 D5', 'E5'), ('F4 G4 A4 B4 C5 E5', 'F5'), ('G4 A4 B4 C5 D5 E5', 'G5'), ('A4 B4 C5 D5 E5 G5', 'A5'), ('B4 D5 E5 F#5 G5 A5', 'B5'), ('A5 G5 F5 E5 D5 C5', 'A4'), ('B4 C#5 D#5 E5 F#5 A5', 'B5')]
TAILS = ['4.5C5,.9 5.5B4,.45 6A4,1.8', '4.5G5,.9 5.5F#5,.45 6E5,1.8', '4.5A5,.9 5.5G5,.45 6F5,1.8', '4.5E5,.9 5.5D5,.45 6C5,1.8', '4.5E5,.9 5.5D5,.45 6C5,1.8', '4.5G5,.9 5.5F#5,.45 6E5,1.8', '4C5,.9 5F5,.9 6C5,1.8', '4.5F#5,.9 5.5D#5,.45 6B4,1.8']
for k in range(8):
    b = U0 + k; run(b, 0, UPS[k][0]); lead(b, '2%s,%s ' % (UPS[k][1], 1.8 if k == 6 else 2.3) + TAILS[k])
    bass(b, '18118118' if k % 2 == 0 else '18118181'); three(b, [(0, 1.8), (3, 1.8), (6, 1.8)]); bells(b, '31203120', 4)

# ----- The answer (26-33): a moment to breathe, and up again at its end
LINE = ['0B4,1.9 2E5,3.9 6D5,1.9', '0A4,1.9 2F#5,2.9 5E5,.9 6D5,1.9', '0E5,1.9 2C5,1.9 4G5,2.9 7F#5,.9', '0F#5,2.9 3E5,.9 4D5,1.9 6A4,1.9', '0B4,1.9 2E5,1.9 4B5,2.9 7A5,.9', '0A5,1.9 2F#5,1.9 4D5,1.9 6F#5,1.9', '0G5,2.9 3E5,.9 4C5,1.9 6E5,1.9']
for k in range(8):
    b = A0 + k; bass(b, '11518158' if k % 2 == 0 else '11518537'); three(b, [(0, 2.8), (3, 2.8), (6, 1.8)] if k >= 4 else [(0, 7.8)], 14, TOWER if k < 4 else CREEP); bells(b, '0213.213', 5 if k < 4 else 4)
    if k < 7: lead(b, LINE[k])
lead(A0 + 7, '0D#5,1.9 2F#5,1.9 4A5,1.9'); run(A0 + 7, 6, 'B4 C#5 D#5 F#5 A5 D#6')

# ----- And the big one (34-41): long steps with everything it has
BIG = ['0E6,2.8 3B5,.9 4G5,1.8 6B5,1.8', '0D6,.9 1B5,.9 2G5,.9 3E5,1.8 5G5,.9 6B5,1.8', '0A5,2.8 3F#5,.9 4D6,3.7', '0C6,.9 1A5,.9 2F#5,1.8 4A5,1.8 6D5,1.8',
       '0E5,2.8 3G5,.9 4C6,1.8 6G5,1.8', '0B5,.9 1C6,.9 2G5,1.8 4E5,1.8 6G5,1.8', '0A5,2.8 3F#5,.9 4D6,1.8 6A5,1.8', '0B5,.9 1B5,.9 2D#6,.9 3B5,1.8 5A5,.9 6F#5,1.8']
for k in range(8): b = C0 + k; lead(b, BIG[k], BLADE, 13); bass(b, '18118518' if k % 2 == 0 else '18118537'); three(b, [(0, 1.8), (2, .9), (3, 1.8), (5, .9), (6, 1.8)]); bells(b, '32103210', 3)

# ----- The stairs (42-49), one more than in the theme, and there it stops as well
UPSTAIRS = ['0E5,1.8 2B4,1.8 4G5,1.8 6B5,1.8', '0A5,1.8 2F#5,1.8 4C#5,1.8 6F#5,1.8', '0G5,1.8 2D5,1.8 4B5,1.8 6D6,1.8', '0C#6,1.8 2A5,1.8 4E5,1.8 6A5,1.8', '0D6,1.8 2A#5,1.8 4F5,1.8 6D6,1.8']
for k in range(5): b = S0 + k; lead(b, UPSTAIRS[k], BLADE, 13); bass(b, '11818518' if k % 2 == 0 else '11818187'); three(b, [(0, 1.8), (2, 1.8), (4, 1.8), (6, 1.8)]); bells(b, '01230123', 3)
b = S0 + 5; lead(b, '0D#6,.9 1D#6,.9 2B5,.9 3D#6,.9 4F#5,.9 5D#6,2.7', BLADE, 13); bass(b, '11111118'); three(b, [(0, .9), (1, .9), (2, .9), (3, .9), (4, .9), (5, 2.7)])
b = S0 + 6; lead(b, '0B5,1.4', BLADE, 13); fm(2, b, 0, 1.4, p('B1'), HAMMER, 12); three(b, [(0, 1.4)]); psg('b', b, 0, 1.4, p('B5'), 3)

# ----- Drums: the theme's own beat goes right on, with a little more going on later
A, B2, C, D = 'K...S...K.K.S...', 'K...S.K...K.S...', 'K.K.S...K.K.S.K.', 'K...S.K.K.S.SSSS'
SPECIAL = {1: 'K...S.K...K.S.SS', R0 + 7: D, U0 - 1: 'K.S.K.S.K.S.SSSS', A0 - 1: D, C0 - 1: 'K...S.K.S.S.SSSS', S0 - 1: D, S0 + 4: 'K.S.K.S.K.S.K.SS', S0 + 5: 'S.S.S.S.S.S.SSSS', S0 + 6: 'X...............', S0 + 7: '............S...'}
for b in range(BARS):
    line = SPECIAL.get(b) or ((C if b % 2 == 0 else 'K...S.K.K.K.S...') if b >= C0 or R0 + 8 <= b < U0 else A if b % 2 == 0 else B2)
    for i, c in enumerate(line):
        if c in 'KSX': DAC.append((b * BAR + i * 3, SNARE if c == 'S' else KICK))

# ----- And all of it as bytes
def word(v): v += 0x8000; return bytes((v & 0xff, v >> 8))
def rest(out, n):
    while n > 0: out.extend((0x80, min(n, 0x7f))); n -= min(n, 0x7f)
def part(kind, events, total, leave=None, to=None):
    out = bytearray(); state = {}; now = 0
    def flag(name, value, *data):
        if state.get(name) != value: state[name] = value; out.extend(data)
    if kind == 'psg': out.extend((0xfb, 24))
    events = sorted(events)
    for k, (start, length, n, ins, vol, pan) in enumerate(events):
        end = min(start + length, events[k + 1][0] if k + 1 < len(events) else total)
        if end <= start: continue
        rest(out, start - now)
        if kind == 'fm': flag('ins', ins, 0xef, ins); flag('vol', vol, 0xe4, 0x7f - vol); flag('pan', pan, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan]); note = 0x81 - 12 + n
        else: flag('ins', ins, 0xf5, ins); flag('vol', vol, 0xe4, (15 - vol) << 3); note = 0x81 - 36 + n
        assert 0x81 <= note < 0xe0, (kind, n)
        out.extend((note, end - start)); now = end
    rest(out, total - now)
    if leave:
        ins, vol, *pan = leave
        if kind == 'fm': out.extend((0xef, ins, 0xe4, 0x7f - vol, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan[0]]))
        else: out.extend((0xf5, ins, 0xe4, (15 - vol) << 3, 0xfb, 0x100 - 24))
    if to: out.extend(b'\xf6' + word(to))
    return bytes(out)
def build():
    total = BARS * BAR; data = bytearray(6 + 6 * 4 + 3 * 6); joins = []
    drums = bytearray(); hits = sorted(DAC) + [(total, None)]; rest(drums, hits[0][0])
    for (s, n), (e, _) in zip(hits, hits[1:]): drums.extend((n, e - s))
    joins.append((TRACKS['dac'][2], len(data))); data += bytes(drums) + b'\xf6' + word(TRACKS['dac'][3])
    for k in range(1, 6):
        t = TRACKS[k]; joins.append((t[2], len(data))); data += part('fm', FM[k], total - (k == 5), t[4:], t[3])        # The one who runs behind comes back one step earlier, or it would fall behind more each time
    for k in 'ab': t = TRACKS[k]; joins.append((t[2], len(data))); data += part('psg', [(e[0] + EARLY.get(k, 0),) + e[1:] for e in PSG[k]], total + EARLY.get(k, 0), t[4:], t[3])
    silent = len(data); data += b'\xf2'
    voices = len(data)
    for k in range(5): data += b'FROM' + (BANK + END + k * 25).to_bytes(3, 'big') + bytes(18)
    head = word(voices) + bytes((6, 3, 1, 0x57)) + word(TRACKS['dac'][0]) + bytes(2) + b''.join(word(TRACKS[k][0]) + bytes((0, TRACKS[k][1])) for k in range(1, 6)) + b''.join(word(TRACKS[k][0]) + bytes((0xe8, TRACKS[k][1], 0, 0)) for k in 'ab') + word(silent) + bytes((0xe8, 2, 0, 0))
    data[:len(head)] = head
    data += b'JOIN' + ROM.to_bytes(3, 'big') + SONG.to_bytes(2, 'big') + (END - SONG).to_bytes(2, 'big') + bytes((len(joins),)) + b''.join(a.to_bytes(2, 'big') + word(v) for a, v in joins)
    assert len(data) < SONG
    return bytes(data)
if __name__ == '__main__':
    data = build(); open(sys.argv[1], 'wb').write(data); print(len(data), 'bytes,', round(BARS * BAR * 1.5147 / 60, 1), 'seconds of new parts')
