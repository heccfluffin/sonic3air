# Big Arms, the long version: puts the additional parts of a MIDI file of the Sonic Generations (3DS) arrangement in between the game's own final boss theme, for the game's own sound driver:
#     python3 bigarms.py "Big Arm.mid" <ROM> bigarms.smps
# The MIDI file is "Big Arm ~ Sonic Generations (Nintendo 3DS)" (Cash Cash & Jun Senoue), arranged by VetoedCarotene. It isn't here, and neither are any notes of the game's: the theme comes from
# the player's ROM while the game is running, and wherever its own notes go on behind the new parts, bigarms.smps only knows which ones of them it takes ("TAKE").
# The plan of it all (by heccfluffin and celi): the theme stays what it is, from beginning to end. A channel that it never uses gets the other one's countermelodies. The second time around,
# its climb doesn't stop but goes on into all the sections that only the long arrangement has, note by note; then the theme's own climb comes back, with its stop, and the last sections follow.
import sys, struct
SONG, ROM, BANK, END = 0x774c, 0x0e774c, 0x0e0000, 0x7c61
BAR = 48
# Each track of the theme: where it starts, its volume; what has to move to make room for the way out, right before the climb's second half, and when that's over; where the climb starts;
# its last jump, and where that goes; and how it has to be left: instrument, volume, side
TRACKS = {'dac': (0x7a8a, 0, 0x7afe, 0x7b01, 1812, 0x7b03, 0x7b21, 0x7ab0), 1: (0x777c, 14, 0x7824, 0x7828, 2016, 0x7813, 0x783e, 0x77cd, 3, 14, 0), 2: (0x7842, 12, 0x78de, 0x78e1, 2016, 0x78c0, 0x7907, 0x7856, 1, 12, 0),
          3: (0x790b, 14, 0x7954, 0x7957, 2016, 0x7950, 0x7961, 0x7921, 4, 14, 1), 4: (0x7965, 14, 0x79af, 0x79b2, 2016, 0x79ab, 0x79bc, 0x797b, 4, 14, -1), 5: (0x79c0, 18, 0x7a6c, 0x7a70, 2016, 0x7a5b, 0x7a86, 0x7a13, 3, 18, 0),
          'a': (0x7b25, 2, 0x7b74, 0x7b78, 2016, 0x7b4e, 0x7b7f, 0x7b37, 0, 2), 'b': (0x7b83, 3, 0x7c14, 0x7c17, 2016, 0x7bf5, 0x7c5b, 0x7b93, 0, 3)}
LATE = 10                               # So many ticks the theme's fifth track is behind: it's the echo
BLADE, HAMMER, CREEP, SCREAM, TOWER = range(5)
KICK, SNARE = 0x86, 0x81


PSG3 = {'a': 2, 'b': 3, 'c': 4}

# ----- The MIDI file: (start, length, note, velocity) for each track, in the driver's steps
def read(name):
    d = open(name, 'rb').read(); count, div = struct.unpack('>HH', d[10:14]); pos = 14; out = {}
    for _ in range(count):
        size = struct.unpack('>I', d[pos + 4:pos + 8])[0]; b = d[pos + 8:pos + 8 + size]; pos += 8 + size
        i = tick = status = 0; title = ''; on = {}; found = []
        def number():
            nonlocal i; x = 0
            while True:
                c = b[i]; i += 1; x = x << 7 | c & 127
                if c < 128: return x
        while i < len(b):
            tick += number(); c = b[i]
            if c == 255:
                kind = b[i + 1]; i += 2; n = number()
                if kind == 3: title = b[i:i + n].decode('latin1')
                i += n; continue
            if c in (0xf0, 0xf7): i += 1; n = number(); i += n; continue
            if c & 128: status = c; i += 1
            what = status >> 4; a = b[i]; i += 1; v = 0
            if what not in (12, 13): v = b[i]; i += 1
            if what == 9 and v: on.setdefault(a, []).append((tick, v))
            elif what in (8, 9) and on.get(a): s, w = on[a].pop(0); found.append((s, tick - s, a, w))
        if found: out[title] = sorted(found)
    step = div * 4 / BAR; first = 8.5 * BAR                  # Its intro is slower, and the theme has one of its own
    return {k: [(round(s / step - first), max(round(l / step), 1), n, v) for s, l, n, v in t] for k, t in out.items()}
M = {}
def cut(track, a, b): return [x for x in M[track] if a * BAR <= x[0] < b * BAR]
def voices(track, a, b):
    # Who starts together, from high to low
    at = {}
    for s, l, n, v in cut(track, a, b): at.setdefault(s, {})[n] = (l, v)
    return [(s, sorted(((n,) + at[s][n] for n in at[s]), reverse=True)) for s in sorted(at)]
def voice(track, a, b, which=0, up=0):
    # One of them: the highest, the next one...
    return [(s, x[which][1], x[which][0] + up, x[which][2]) for s, x in voices(track, a, b) if len(x) > which]
def two(track, a, b):
    # A track that answers itself: what overlaps goes to a second channel
    first, second = [], []; end = [0, 0]
    for s, l, n, v in sorted(cut(track, a, b), key=lambda x: (x[0], -x[2])):
        k = 0 if end[0] <= s else 1 if end[1] <= s else 0 if end[0] < end[1] else 1
        out = (first, second)[k]
        if out and out[-1][0] + out[-1][1] > s: out[-1] = (out[-1][0], s - out[-1][0]) + out[-1][2:]
        if out and out[-1][1] <= 0: out.pop()
        out.append((s, l, n, v)); end[k] = s + l
    return first, second
def join(*tracks):
    # Both guitars together
    at = {}
    for t, a, b in tracks:
        for s, l, n, v in cut(t, a, b): at.setdefault(s, {})[n] = max((l, v), at.get(s, {}).get(n, (0, 0)))
    return [(s, sorted(((n,) + at[s][n] for n in at[s]), reverse=True)) for s in sorted(at)]

BLADE, HAMMER, CREEP, SCREAM, TOWER = range(5)
KICK, SNARE, TOM1, TOM2, TOM3 = 0x86, 0x81, 0x82, 0x83, 0x84
FM = [{k: [] for k in range(1, 6)} for _ in range(2)]; PSG = [{'a': [], 'b': []} for _ in range(2)]; DAC = [[], []]; EXTRA = []
LENGTH = [44 * BAR, 36 * BAR + 12]
START = [64, 118]                       # Where in the MIDI file the two new stretches begin
def quiet(v, soft=100): return max(0, min(2, round((soft - v) / 10)))
def fm(ch, line, ins, vol, pan=0, late=0):
    for s, l, n, v in line: part = s >= START[1] * BAR; FM[part][ch].append((s - START[part] * BAR + late, l, n, ins, vol + (quiet(v) if ch in (1, 5) else 0), pan))
def psg(ch, line, vol):
    for s, l, n, v in line:
        while n > 93: n -= 12
        while n < 46: n += 12
        part = s >= START[1] * BAR; PSG[part][ch].append((s - START[part] * BAR, l, n, 0, vol, 0))
def echo(line, vol=18): fm(5, line, CUR, vol)
def extra(line, move, vol, up=0):
    # The theme's spare channel. "move" gets from the MIDI file's time to its own
    for s, l, n, v in line:
        n += up
        while n < 46: n += 12
        while n > 93: n -= 12
        EXTRA.append((s + move, l, n, 0, vol, 0))
def guitars(a, b):
    # A root and a fifth; the lowest ones are with the bass already
    for s, x in join(('Overdriven Guitar', a, b), ('Distorted Guitar', a, b)):
        x = sorted(((y[0] if y[0] >= 40 else y[0] + 12,) + y[1:] for y in x), reverse=True); top = x[0]; other = next((y for y in x[1:] if y[0] % 12 != top[0] % 12), top)
        fm(3, [(s, top[1], top[0], top[2])], CREEP, 14, 1); fm(4, [(s, other[1], other[0], other[2])], CREEP, 14, -1)
# ----- The theme itself, as far as it's needed: what its own channels play, read from the ROM: (start, length, note)
SIZES = {0xe0: 1, 0xe1: 1, 0xe2: 1, 0xe3: 0, 0xe4: 1, 0xe5: 2, 0xe6: 1, 0xe7: 0, 0xe8: 1, 0xe9: 0, 0xec: 1, 0xed: 1, 0xef: 1, 0xf0: 4, 0xf2: 0, 0xf3: 1, 0xf4: 1, 0xf5: 1, 0xfa: 0, 0xfb: 1}
OWN = {}
def follow(rom, key):
    d = rom[BANK:BANK + 0x8000]; place = TRACKS[key][0]; t = length = note = 0; loops = {}; back = []; out = []
    up = 12 - 0x81 if key != 'dac' else 0
    word = lambda k: (d[k] | d[k + 1] << 8) & 0x7fff
    while t < 48 * BAR:
        c = d[place]; place += 1
        if c == 0xf6: place = word(place); continue
        if c == 0xf7:
            n = d[place]; loops[n] = (loops.get(n) or d[place + 1]) - 1; place = word(place + 2) if loops[n] else place + 4; continue
        if c == 0xf8: back.append(place + 2); place = word(place); continue
        if c == 0xf9: place = back.pop(); continue
        if c == 0xfb: up += (d[place] ^ 128) - 128
        if c >= 0xe0: place += SIZES[c]; continue
        if c >= 0x80:
            note = c
            if d[place] < 0x80: length = d[place]; place += 1
        else: length = c
        if note != 0x80: out.append((t, length, note + up))
        t += length
    return out
def own(key, a, count, to, late=0):
    # Some ticks of it from "a" on, at another place. What's still sounding there is cut off
    return [(s - a + to, min(l, a + count - s), n, 100) for s, l, n in OWN[key] if a <= s < a + count]
BEAT = [[], []]
def beat(a, count, to, only=None):
    part = to >= START[1] * BAR
    BEAT[part].extend((s - START[part] * BAR, n) for s, l, n, v in own('dac', a, count, to) if not only or n in only)

CLIMB = lambda bar: 38 * BAR + bar % 4 * BAR
RIFF = lambda bar: 13 * BAR + 12 + bar % 16 * BAR
def climb_backing(a, b, pads=(3, 4)):
    # The chords of everything up to the climb's return are those of the climb itself, so all that's behind it there just goes on
    for bar in range(a, b):
        t = bar * BAR; c = CLIMB(bar); fm(2, own(2, c, BAR, t), HAMMER, 12); psg('b', own('b', c, BAR, t), 3)
        # Where the tune stays on the fourth, the chord leaves out its third, like the guitars do
        fm(pads[0], [(x[0], x[1], x[2] - 4 if bar >= 72 and bar % 2 else x[2], 100) for x in own(3, c, BAR, t)], TOWER, 14, 1)
        if pads[1] == 'a': psg('a', own(4, c, BAR, t), 6)
        else: fm(4, own(4, c, BAR, t), TOWER, 14, -1); psg('a', own('a', c, BAR, t), 2)
HOLD = {'C': (64, 67), 'D': (66, 69), 'B': (66, 71), 'F': (66, 70)}
def riff_backing(bar, chords):
    # And here it's those of the riff. Some bars have others, half a bar each
    t = bar * BAR; n = bar - START[1]
    if chords == 'riff':
        for k, v, p in ((3, CREEP, 1), (4, CREEP, -1)): fm(k, [(t + 24 if s == t + 18 else s, min(l, 18) if s == t + 18 else 24 if n % 2 and s == t else l, x, v2) for s, l, x, v2 in own(k, RIFF(n % 2 + 2), BAR, t)], v, 14, p)
        psg('a', [(t + 24 if s == t + 18 else s, min(l, 18) if s == t + 18 else 24 if n % 2 and s == t else l, x, v2) for s, l, x, v2 in own('a', RIFF(n % 2 + 2), BAR, t)], 4)
        fm(2, own(2, RIFF(n % 8), BAR, t), HAMMER, 12); psg('b', own('b', RIFF(12 + n % 2), BAR, t), 5)
    elif chords == 'E':
        fm(3, own(3, RIFF(2), BAR, t), CREEP, 14, 1); fm(4, own(4, RIFF(2), BAR, t), CREEP, 14, -1); psg('a', own('a', RIFF(2), BAR, t), 4)
        fm(2, own(2, RIFF(n * 2 % 8), BAR, t), HAMMER, 12); psg('b', own('b', RIFF(12), BAR, t), 5)
    else:
        for h, x in enumerate(chords):
            fm(3, [(t + h * 24, 24, HOLD[x][0], 100)], CREEP, 14, 1); fm(4, [(t + h * 24, 24, HOLD[x][1], 100)], CREEP, 14, -1)
            if x in 'CD': psg('b', own('b', (40 if x == 'C' else 39) * BAR + h * 24, 24, t + h * 24), 5)
        fm(2, voice('Bass Lead', bar, bar + 1, 0), HAMMER, 12)
def guitar(ch, a, b, ins, vol, pan=0, which=0):
    # Both guitars are one channel here: their lowest note that isn't down where the bass is, or the one above it
    late = -LATE if ch == 5 else 0
    for s, x in join(('Overdriven Guitar', a, b), ('Distorted Guitar', a, b)):
        x = sorted(y if y[0] >= 50 else (y[0] + 12,) + y[1:] if y[0] >= 38 else (y[0] + 24,) + y[1:] for y in x); y = next((z for z in x if z[0] % 12 != x[0][0] % 12), x[0]) if which else x[0]
        fm(ch, [(s, y[1], y[0], 100)], ins, vol, pan, late)
def theme_tracks():
    # The climb goes on: the same backing, and an octave above its tune somebody joins in. Then the run, and the tune after the beat with another one an octave below
    climb_backing(64, 80); climb_backing(80, 88, (3, 'a'))
    fm(1, voice('Sawtooth', 64, 68, 0, -12), SCREAM, 14); fm(5, voice('Sawtooth', 64, 68), BLADE, 19, 0, -LATE)
    fm(1, voice('Sawtooth', 68, 88, 0, -12), BLADE, 12); fm(5, voice('Charang', 68, 80), SCREAM, 21, 0, -LATE)
    # The second time, another one sings against it, and the guitars come in
    fm(5, voice('Distortion Lead', 80, 88), SCREAM, 17, 0, -LATE); guitar(4, 80, 88, CREEP, 19, -1)
    # The guitars alone, then with an answer, and then that one for two
    climb_backing(88, 100); climb_backing(100, 108, (3, 'a'))
    guitar(1, 88, 91, CREEP, 17); guitar(5, 88, 91, CREEP, 20, 0, 1); guitar(5, 91, 100, CREEP, 23, 0, 1)
    fm(1, voice('Distortion Lead', 91, 92) + voice('Overdrive Lead', 91, 100), SCREAM, 12)
    fm(1, voice('Distortion Lead', 100, 108), BLADE, 11); fm(5, voice('Overdrive Lead', 100, 108), SCREAM, 17, 0, -LATE); guitar(4, 100, 108, CREEP, 19, -1)
    # The riff. Here the guitars and the theme's own chords are one: its notes, their rhythm. The bass is with them, and the lead has its echo, as always
    for bar in range(118, 134):
        t = bar * BAR; psg('b', own('b', RIFF(12 + bar % 2), BAR, t), 5)
    for s, x in join(('Overdriven Guitar', 118, 134), ('Distorted Guitar', 118, 134)):
        root = min(x)[0] % 12; chord = {4: (62, 67, 59), 2: (62, 69, 57), 6: (66, 70, 61), 5: (65, 69, 60)}.get(root)
        if not chord: continue
        fm(3, [(s, x[0][1], chord[1], 100)], CREEP, 14, 1); fm(4, [(s, x[0][1], chord[0], 100)], CREEP, 14, -1); psg('a', [(s, x[0][1], chord[2], 100)], 5)
    fm(2, voice('Bass Lead', 118, 134, 0), HAMMER, 12)
    x = voice('Sawtooth', 118, 134); fm(1, x, BLADE, 12); fm(5, x, BLADE, 18)
    # A break, and nobody but the guitars
    fm(1, voice('Sawtooth', 134, 136), SCREAM, 14); fm(5, voice('Sawtooth', 134, 136, 1), BLADE, 18, 0, -LATE); fm(2, voice('Sawtooth', 134, 136, 1, -12), HAMMER, 12)
    # ...but the theme's own chords hit with them, so that the sound stays full
    for s, l, n, v in voice('Sawtooth', 134, 136):
        chord = {0: (64, 67, 60), 2: (62, 69, 57), 5: (65, 69, 60)}[n % 12]
        fm(3, [(s, l, chord[1], 100)], CREEP, 14, 1); fm(4, [(s, l, chord[0], 100)], CREEP, 14, -1); psg('a', [(s, l, chord[2], 100)], 4)
    guitar(1, 136, 144, CREEP, 17); guitar(5, 136, 144, CREEP, 20, 0, 1)
    # The finale
    for bar, chords in zip(range(136, 154), ('E', 'E', 'E', 'CB', 'E', 'E', 'E', 'CD', 'E', 'E', 'E', 'CF', 'E', 'E', 'E', 'CD', 'CD', 'CD')): riff_backing(bar, chords)
    fm(1, voice('Sawtooth', 144, 155), BLADE, 11); guitar(5, 144, 152, CREEP, 22); fm(5, voice('Charang', 152, 154), SCREAM, 15, 0, -LATE)
    guitars(154, 155); fm(2, voice('Bass Lead', 154, 155, 0), HAMMER, 12)
    for a, b in ((64, 88), (126, 134), (144, 155)): extra([(s, l, n - 12 if n > 93 else n, v) for s, l, n, v in voice('Square', a, b)], WHERE[a >= 118], 7, -12)
    # A soft echo where there's nothing else for it to do
    for track, a, b in (('Overdrive Lead', 91, 100),): extra([(s + LATE, l, n, v) for s, l, n, v in voice(track, a, b)], WHERE[a >= 118], 7)
def spare():
    # What the long arrangement adds to the theme itself: an octave above the riff, its answers between the theme's own bells, and the guitar that plays along under the fast part
    FIRST = 13 * BAR - 12                                    # Its first bar is there in the theme
    AGAIN = LOOP - 22 * BAR                                  # And its second time around
    def answers(a, b, move): extra(two('Square', a, b)[1], move, 5)
    answers(8, 16, FIRST); extra(voice('Overdrive Lead', 16, 24), FIRST, 5); answers(24, 34, FIRST)
    extra(voice('Strings', 35, 43), AGAIN, 5, -12); answers(43, 52, AGAIN); extra(voice('Overdrive Lead', 52, 60), AGAIN, 4); answers(60, 64, AGAIN)
    answers(108, 117, WHERE[0])
    # The cymbals that swell in the quiet part are what the console's noise is for
    at = {}
    for s, l, n, v in cut('Electronic', 88, 92):
        if n in (49, 52, 55, 57): at[s] = max(v, at.get(s, 0))
    for k, s in enumerate(sorted(at)):
        if k == 0: EXTRA.extend((s + WHERE[0] + q * 6, 6, 93, NOISE, 3 + q * 2, 0) for q in range(5))
        elif s >= 89 * BAR: EXTRA.append((s + WHERE[0], 2, 93, NOISE, max(4, 12 - (s - 89 * BAR) * 8 // (3 * BAR)), 0))
NOISE = -1
LOOP = 48 * BAR - 13 * BAR - 12
WHERE = [LOOP + 42 * BAR - 64 * BAR, 0]
WHERE[1] = 48 * BAR + (LOOP + 42 * BAR + LENGTH[0] - 38 * BAR) - 118 * BAR
def drums():
    # The theme's own beat goes on and on. Only the snare rolls and tom fills are the other one's, and the half-time bars
    other = [[], []]
    for track in ('Electronic', 'Synth Drum'):
        for s, l, n, v in M[track]:
            what = {35: KICK, 36: KICK, 28: SNARE, 38: SNARE, 40: SNARE, 57: TOM3, 62: TOM2, 63: TOM2, 66: TOM1, 68: TOM1}.get(n)
            if what is None or n == 57 and track == 'Electronic': continue
            for part in (0, 1):
                t = s - START[part] * BAR
                if (0 if part else -4 * BAR) <= t < LENGTH[part]: other[part].append((t, what))
    for bar in range(60, 108): beat(CLIMB(bar), BAR, bar * BAR, (KICK,) if 88 <= bar < 90 else None)
    for bar in range(118, 154): beat(RIFF(2 + (bar - 118) % 8), BAR, bar * BAR)
    for part in (0, 1):
        at = dict(BEAT[part]); order = [SNARE, TOM1, TOM2, TOM3, KICK]
        for first, last in (((79, 80), (96, 100), (103, 104), (107, 108)), ((134, 135), (136, 140), (152, 155)))[part]:
            a, b = ((x - START[part]) * BAR for x in (first, last))
            for t in [t for t in at if a <= t < b and (first, last) not in ((79, 80), (134, 135))]: del at[t]
            for t, what in other[part]:
                if a <= t < b and (t not in at or order.index(what) < order.index(at[t])): at[t] = what
        DAC[part][:] = sorted(at.items())

# ----- And all of it as bytes
def word(v): v += 0x8000; return bytes((v & 0xff, v >> 8))
def rest(out, n):
    while n > 0: out.extend((0x80, min(n, 0x7f))); n -= min(n, 0x7f)
def part(kind, events, total, leave):
    out = bytearray(); state = {}; now = 0
    def flag(name, value, *data):
        if state.get(name) != value: state[name] = value; out.extend(data)
    if kind == 'psg': out.extend((0xfb, 24))
    events = sorted(events)
    for k, (start, length, n, ins, vol, pan) in enumerate(events):
        end = min(start + length, events[k + 1][0] if k + 1 < len(events) else total)
        start = max(start, now)
        if end <= start: continue
        while end - start > 0x7f: end -= 1
        rest(out, start - now)
        if kind == 'fm': flag('ins', ins, 0xef, ins); flag('vol', vol, 0xe4, 0x7f - vol); flag('pan', pan, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan]); note = 0x81 - 12 + n
        else:
            if ins == NOISE: flag('ins', ins, 0xf3, 0xe7)
            elif state.get('ins') == NOISE: flag('ins', ins, 0xf3, 0, 0xf5, ins)
            else: flag('ins', ins, 0xf5, ins)
            flag('vol', vol, 0xe4, (15 - vol) << 3); note = 0x81 - 36 + n
        assert 0x81 <= note < 0xe0, (kind, n)
        out.extend((note, end - start)); now = end
    rest(out, total - now)
    ins, vol, *pan = leave
    if kind == 'fm': out.extend((0xef, ins, 0xe4, 0x7f - vol, 0xe0, {-1: 0x80, 0: 0xc0, 1: 0x40}[pan[0]]))
    else: out.extend((0xf5, ins, 0xe4, (15 - vol) << 3, 0xfb, 0x100 - 24))
    return bytes(out)
def drumming(hits, start, total):
    out = bytearray(); hits = sorted(hits) + [(total, None)]; rest(out, hits[0][0] - start)
    for (s, n), (e, _) in zip(hits, hits[1:]): out.extend((n, min(e - s, 0x7f))); rest(out, e - s - 0x7f)
    return bytes(out)
def notes(rom, key):
    # Every note and rest of one of the theme's tracks, the way the driver gets to them
    d = rom[BANK:BANK + 0x8000]; place = TRACKS[key][0]; t = length = note = 0; loops = {}; back = []; out = []
    word = lambda k: (d[k] | d[k + 1] << 8) & 0x7fff
    while t < 48 * BAR:
        c = d[place]; place += 1
        if c == 0xf6: place = word(place)
        elif c == 0xf7: n = d[place]; loops[n] = (loops.get(n) or d[place + 1]) - 1; place = word(place + 2) if loops[n] else place + 4
        elif c == 0xf8: back.append(place + 2); place = word(place)
        elif c == 0xf9: place = back.pop()
        elif c >= 0xe0: place += SIZES[c]
        else:
            if c >= 0x80:
                note = c
                if d[place] < 0x80: length = d[place]; place += 1
            else: length = c
            out.append((note, length)); t += length
    return out
def take(data, pairs, rom):
    # What the theme has already is taken from there: where it goes, which note of it is the first, and how many. The file keeps how far up or down they move, if they do
    theme = []; ends = []
    for key in TRACKS: theme += notes(rom, key); ends.append(len(theme))
    def run(n, e, end):
        count = 0; move = None
        while n + count < len(pairs) and e + count < end and count < 255 and pairs[n + count] == pairs[n] + 2 * count:
            (a, l), (x, y) = data[pairs[n + count]:pairs[n + count] + 2], theme[e + count]
            if l != y or (a == 0x80) != (x == 0x80) or a != 0x80 and move not in (None, a - x): break
            if a != 0x80: move = a - x
            count += 1
        return count
    runs = []; n = 0
    while n < len(pairs):
        count, e = max((run(n, e, next(x for x in ends if x > e)), -e) for e in range(len(theme)))
        if count < 3: n += 1; continue
        runs.append((pairs[n], -e, count))
        for k in range(count):
            for j in (0, 1): data[pairs[n + k] + j] = (data[pairs[n + k] + j] - theme[k - e][j]) & 0xff
        n += count
    return b'TAKE' + bytes((len(TRACKS),)) + (48 * BAR).to_bytes(2, 'big') + b''.join(word(t[0]) for t in TRACKS.values()) + len(runs).to_bytes(2, 'big') + b''.join(a.to_bytes(2, 'big') + e.to_bytes(2, 'big') + bytes((n,)) for a, e, n in runs)
def find_pairs(data, joins, end):
    sizes = {0xef: 1, 0xe4: 1, 0xe0: 1, 0xf5: 1, 0xf3: 1, 0xfb: 1, 0xf6: 2, 0xf7: 4}; moved = {k: n for _, _, k, n in joins if n}; out = []; i = 6 + 6 * 4 + 3 * 6
    while i < end:
        if i in moved: i += moved.pop(i)
        elif data[i] >= 0xe0: i += 1 + sizes[data[i]]
        else: out.append(i); i += 2
    return out
TAKE = True
def build(rom):
    # Every second time the theme gets to the climb's second half, and to its end, it goes on here instead. The driver counts for us: "on the first time jump there, on the second don't"
    data = bytearray(6 + 6 * 4 + 3 * 6); joins = []
    def every_second_time(counter, otherwise): return bytes((0xf7, counter, 2)) + word(otherwise)
    for key, t in TRACKS.items():
        start, vol, place, after, tick, climb, jump, again = t[:8]; kind = 'dac' if key == 'dac' else 'psg' if key in ('a', 'b') else 'fm'
        # The fifth track loses a tick each time around; here it gets it back
        first, second = LENGTH[0] - (key == 5), LENGTH[1] - (key == 5)
        joins.append((place, len(data), len(data), after - place)); data += bytes(after - place) + every_second_time(1, after)
        if kind == 'dac': data += bytes((SNARE, 12)) + drumming(DAC[0], -4 * BAR, first)      # Its part of the climb is a loop that can't be left halfway: four bars more
        else: data += part(kind, (FM if kind == 'fm' else PSG)[0][key], first, t[8:])
        data += b'\xf6' + word(climb)
        joins.append((jump, len(data), 0, 0)); data += every_second_time(2, again)
        if kind == 'dac': data += drumming(DAC[1], 0, second)
        else: data += part(kind, (FM if kind == 'fm' else PSG)[1][key], second, t[8:])
        if kind != 'dac': data += every_second_time(1, 0); data[-2:] = word(len(data))          # They have been by there three times now. One more, so that it's even again
        data += b'\xf6' + word(again)
    # The spare one has nothing in the ROM: silence, and then around and around like everybody else
    silent = len(data); line = sorted(EXTRA); intro = 48 * BAR - LOOP
    data += part('psg', [x for x in line if x[0] < intro], intro, (0, 4)); again = len(data)
    whole = WHERE[1] + 154 * BAR + 12
    data += part('psg', [(x[0] - intro,) + x[1:] for x in line if intro <= x[0] < whole], whole - intro, (0, 4)) + b'\xf6' + word(again)
    voices = len(data)
    for k in range(5): data += b'FROM' + (BANK + END + k * 25).to_bytes(3, 'big') + bytes(18)
    head = word(voices) + bytes((6, 3, 1, 0x57)) + word(TRACKS['dac'][0]) + bytes(2) + b''.join(word(TRACKS[k][0]) + bytes((0, TRACKS[k][1])) for k in range(1, 6)) + b''.join(word(TRACKS[k][0]) + bytes((0xe8, TRACKS[k][1], 0, 0)) for k in 'ab') + word(silent) + bytes((0xe8, 4, 0, 0))
    data[:len(head)] = head; taken = take(data, find_pairs(data, joins, voices), rom) if TAKE else b''
    data += b'JOIN' + ROM.to_bytes(3, 'big') + SONG.to_bytes(2, 'big') + (END - SONG).to_bytes(2, 'big') + bytes((len(joins),)) + b''.join(a.to_bytes(2, 'big') + word(v) + k.to_bytes(2, 'big') + bytes((n,)) for a, v, k, n in joins)
    data += taken
    assert len(data) < SONG
    return bytes(data)
if __name__ == '__main__':
    if len(sys.argv) != 4 or not sys.argv[3].endswith('.smps'): sys.exit('bigarms.py <MIDI file> <ROM> <new file>.smps')
    M.update(read(sys.argv[1])); rom = open(sys.argv[2], 'rb').read(); OWN.update((k, follow(rom, k)) for k in TRACKS); theme_tracks(); spare(); drums(); data = build(rom); open(sys.argv[3], 'wb').write(data); print(len(data), 'bytes,', round(sum(LENGTH) * 1.5147 / 60, 1), 'seconds of new parts')
