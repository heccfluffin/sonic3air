# What the songs of the Act Machine's own zones share: notes as text, the game's instruments, and the way to its sound driver's bytes.
# There's no sound in here, only numbers: the driver takes the instruments that most of the game's songs share, and the drums, from the player's ROM.
import re, sys

N = {n: i for i, n in enumerate('C C# D Eb E F F# G G# A Bb B'.split())}; N.update({'Db': 1, 'D#': 3, 'Gb': 6, 'Ab': 8, 'A#': 10})
def p(s): return N[s[:-1]] + 12 * (int(s[-1]) + 1)
def notes(s): return [(float(a), p(n), float(l)) for a, n, l in re.findall(r'([\d.]+)([A-G][#b]?\d),([\d.]+)', s)]

SHARED, CARNIVAL = 0x2e77d8, 0x2ceb5b     # Where the instruments are in the ROM. The song only has their addresses, whoever plays it puts them in there
KICK, SNARE, TOM1, TOM2, TOM3, TOM4, CRASH, BOOM = 0x86, 0x81, 0x82, 0x83, 0x84, 0x85, 0x88, 0x9d
UP = {}
SINGS = set()

# Chords by their names: the note of the bass, and four others close to each other in the middle
KINDS = {'': (0, 4, 7), 'm': (0, 3, 7), '7': (0, 4, 7, 10), 'm7': (0, 3, 7, 10), 'M7': (0, 4, 7, 11), 'dim': (0, 3, 6)}
def chord(name, low='D4'):
    root, kind = re.match(r'([A-G][#b]?)(.*)', name).groups(); root = N[root]
    steps = sorted((root + k - p(low)) % 12 + p(low) for k in KINDS[kind])
    low = 24 + root + (12 if root < 5 else 0)
    return low, (steps + [steps[0] + 12])[:4]

class Song:
    def __init__(self, frames, bars):
        self.E8, self.BAR, self.BARS = frames, frames * 8, bars
        self.swing = False
        self.FM = {k: [] for k in range(1, 6)}; self.PSG = {k: [] for k in range(1, 4)}; self.DAC = []; self.VOICES = []
    def voice(self, bank, k, sings=False):
        self.VOICES.append(bank + k * 25); n = len(self.VOICES) - 1
        if sings: SINGS.add(n)
        return n
    # With a swing, each second eighth comes late
    def at(self, a):
        if not self.swing: return a
        rest = a % 2
        return a - rest + (rest * 4 / 3 if rest <= 1 else 4 / 3 + (rest - 1) * 2 / 3)
    def fm(self, ch, b, a, l, n, ins, vol, pan=0):
        a, l = self.at(a), self.at(a + l) - self.at(a)
        self.FM[ch].append((b * self.BAR + round(a * self.E8), max(round(l * self.E8), 2), n + UP.get(ins, 0), ins, vol + 4, pan, 0))
    def bend(self, ch, b, a, l, n, ins, vol, pan=0, by=2):
        self.fm(ch, b, a, l, n, ins, vol, pan); self.FM[ch][-1] = self.FM[ch][-1][:6] + (by,)
    def psg(self, ch, b, a, l, n, env, vol):
        a, l = self.at(a), self.at(a + l) - self.at(a)
        self.PSG[ch].append((b * self.BAR + round(a * self.E8), max(round(l * self.E8), 2), n, env, vol, 0, 0))
    def drum(self, b, a, n): self.DAC.append((b * self.BAR + round(self.at(a) * self.E8), n))
    def play(self, ch, start, part, ins, vol, pan=0, up=0, short=.95):
        for k, s in part.items():
            for a, n, l in notes(s): self.fm(ch, start + k, a, l * short, n + up, ins, vol, pan)
    def echo(self, of, to, late, quieter):
        for s, l, n, ins, vol, pan, x in sorted(self.FM[of]): self.FM[to].append((s + late, l, n, ins, vol + quieter, 1 if (s // self.BAR) % 2 else -1, 0))
    def finish(self, name):
        global FM, PSG, DAC, BARS, BAR, E8, VOICES
        FM, PSG, DAC, BARS, BAR, E8, VOICES = self.FM, self.PSG, self.DAC, self.BARS, self.BAR, self.E8, self.VOICES
        data = make_data()
        open(name, 'wb').write(data)
        print(len(data), 'bytes,', round(BARS * BAR / 60, 1), 'seconds')

# ----- And all of it as bytes
HEADER = 6 + 6 * 4 + 3 * 6
def at_echo(kind): return kind == "fm" and len(places) == 4
places = []
def track(events, kind, at):
    out = bytearray(); now = 0; state = {}
    def flag(name, value, *data):
        if state.get(name) != value:
            state[name] = value; out.extend(data)
    def rest(frames):
        while frames > 0:
            out.extend((0x80, min(frames, 0x7f))); frames -= min(frames, 0x7f)
    if kind == 'psg3': out.extend((0xf3, 0xe7))
    if at_echo(kind): out.extend((0xe1, 0x03))
    begin = len(out)
    events = sorted(events, key=lambda e: e[0])
    total = BARS * BAR
    events = [(e[0] % total,) + tuple(e[1:]) for e in events]; events.sort(key=lambda e: e[0])
    for k, e in enumerate(events):
        start, length, n, ins, vol, pan, slide = e
        end = min(start + length, events[k + 1][0] if k + 1 < len(events) else total)
        if end <= start: continue
        rest(start - now)
        if kind == 'fm':
            flag('ins', ins, 0xef, ins)
            flag('vol', vol, 0xe4, 0x7f - vol)
            flag('pan', pan, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan])
            sings = ins in SINGS
            held = sings and length >= 18
            flag('mod', held, *((0xf0, 0x0a, 0x01, 0x09, 0x04) if held else (0xfa,)))      # Vibrato, wide and shameless, but only on notes that stay for a while
            base = 0x81 - 12
        else:
            flag('ins', ins, 0xf5, ins); flag('vol', vol, 0xe4, (15 - vol) << 3); base = 0x81 - 36
        left = end - start
        note = 0xc6 if kind == 'psg3' else base + n
        assert 0x81 <= note < 0xe0, (kind, n)
        for k in range(slide if left > 2 * slide + 2 else 0, 0, -1): out.extend((note - k, 2, 0xe7)); left -= 2       # A guitar bends its way up into a note
        out.extend((note, min(left, 0x7f))); left -= min(left, 0x7f)
        while left > 0:
            out.extend((0xe7, min(left, 0x7f))); left -= min(left, 0x7f)
        now = end
    rest(total - now)
    target = 0x8000 + at + begin
    out.extend((0xf6, target & 0xff, target >> 8))
    return bytes(out)
def drums(at):
    out = bytearray(); now = 0
    hits = sorted(DAC) + [(BARS * BAR, None)]
    def wait(first, frames):
        out.extend((first, min(frames, 0x7f))); frames -= min(frames, 0x7f)
        while frames > 0: out.extend((0x80, min(frames, 0x7f))); frames -= min(frames, 0x7f)
    if hits[0][0] > 0: wait(0x80, hits[0][0])
    for (s, n), (e, _) in zip(hits, hits[1:]):
        if e > s: wait(n, e - s)
    target = 0x8000 + at
    out.extend((0xf6, target & 0xff, target >> 8))
    return bytes(out)
def make_data():
    data = bytearray(HEADER); places.clear()
    def add(make):
        places.append(len(data)); data.extend(make(len(data)))
    add(drums)
    for k in range(1, 6): add(lambda at: track(FM[k], 'fm', at))
    for k in range(1, 4): add(lambda at: track(PSG[k], 'psg%d' % k, at))
    word = lambda v: bytes((v + 0x8000 & 0xff, v + 0x8000 >> 8))
    voices = len(data)
    for at in VOICES: data.extend(b'FROM' + at.to_bytes(3, 'big') + bytes(18))
    head = word(voices) + bytes((6, 3, 1, 0)) + b''.join(word(q) + bytes(2) for q in places[:6]) + b''.join(word(q) + bytes(4) for q in places[6:])
    assert len(head) == HEADER and len(data) < 0x8000
    data[:HEADER] = head
    return data
