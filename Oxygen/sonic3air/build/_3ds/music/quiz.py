# "Final Answer", the song of Robotnik's Quiz. A sneaky A minor, and a game show in C.
# The call of the chorus is a nod to the quiz song of Deltarune's third chapter by Toby Fox, with other chords and another arrangement.
# And look who's in there: reworked bits of the boss song that the doctor has in this very game, a riff from David Javelosa's versus song
# from his Mean Bean Machine. And in the middle, everybody plays the melody of Falk's "Ode to Shattered Illusions" (Sonic Before the Sequel). The rest is new.
# Writes a file for the game's own sound driver: python3 quiz.py quiz.smps
# There's no sound in here, only numbers: the driver takes the instruments that most of the game's songs share, and the drums, from the player's ROM.
import re, sys

E8 = 10                                   # Frames of an eighth note: 180 beats per minute
BAR = 8 * E8
BARS = 68
N = {n: i for i, n in enumerate('C C# D Eb E F F# G G# A Bb B'.split())}; N.update({'Db': 1, 'D#': 3, 'Gb': 6, 'Ab': 8, 'A#': 10})
def p(s): return N[s[:-1]] + 12 * (int(s[-1]) + 1)
def notes(s): return [(float(a), p(n), float(l)) for a, n, l in re.findall(r'([\d.]+)([A-G][#b]?\d),([\d.]+)', s)]

# ----- The game's instruments
# Where they are in the ROM. The song only has their addresses, whoever plays it puts them in there (see N3DS_VOICE_MARK)
SHARED, CARNIVAL = 0x2e77d8, 0x2ceb5b     # What most songs share, and Carnival Night's own set
VOICES = []
def rom(bank, k): VOICES.append(bank + k * 25); return len(VOICES) - 1
BASS, POP, STAB, LEAD, BRASS = [rom(SHARED, k) for k in (0x15, 0x14, 0x06, 0x03, 0x0a)]
FLUTE, PLUCK, ORGAN, STRINGS, BELLS = [rom(SHARED, k) for k in (0x0f, 0x12, 0x18, 0x19, 0x10)]
CITY, LIGHTS = rom(SHARED, 0x1c), rom(SHARED, 0x21)                      # Hydrocity's lead, and what answers it there
FAIR, SLAP, PIPE, WHISTLE = [rom(CARNIVAL, k) for k in (0, 1, 3, 4)]      # Carnival Night's lead, bass, second lead and whistle
SINGS = (LEAD, BRASS, FLUTE, STRINGS, ORGAN, CITY, FAIR, PIPE, WHISTLE)
UP = {CITY: -12, PIPE: -12, WHISTLE: -12}                                # Those sound an octave higher than they're written

# ----- What everybody plays: (first frame, frames, note, instrument, volume, side)
FM = {k: [] for k in range(1, 6)}
PSG = {k: [] for k in range(1, 4)}
DAC = []
QUIETER = 4                               # Room for the drums
def fm(ch, b, a, l, n, ins, vol, pan=0): FM[ch].append((b * BAR + round(a * E8), max(round(l * E8), 2), n + UP.get(ins, 0), ins, vol + QUIETER, pan, 0))
def psg(ch, b, a, l, n, env, vol): PSG[ch].append((b * BAR + round(a * E8), max(round(l * E8), 2), n, env, vol + (1 if ch < 3 else 0), 0, 0))
def drum(b, a, n): DAC.append((b * BAR + round(a * E8), n))
KICK, SNARE, TOM1, TOM2, TOM3, TOM4, LOWHIT, HIT, HIGHHIT, CRASH = 0x86, 0x81, 0x82, 0x83, 0x84, 0x85, 0x8a, 0x8b, 0x8c, 0x88
BOOM = 0x9d                               # Carnival Night's kick, the biggest one there is, for the start of a bar

# Chords: the bass, its seventh, and what's on top of it. With a | there are two in a bar
CH = {'Am': ('A1', 10, 'A3 C4 E4'), 'Am7': ('A1', 10, 'G3 C4 E4'), 'F9': ('F1', 10, 'A3 Eb4 G4'), 'E7': ('E1', 10, 'G#3 D4 E4'), 'D9': ('D2', 10, 'F#3 C4 E4'), 'Bb9': ('Bb1', 10, 'Ab3 D4 F4'),
      'C9': ('C2', 10, 'Bb3 D4 E4'), 'Gm7': ('G1', 10, 'Bb3 D4 F4'), 'F': ('F1', 9, 'A3 C4 F4'), 'Fm6': ('F1', 9, 'Ab3 D4 F4'), 'Dm7': ('D2', 10, 'A3 C4 F4'), 'Eb': ('Eb2', 9, 'Bb3 D4 G4'), 'G7': ('G1', 10, 'B3 D4 F4'),
      'Cmaj': ('C2', 9, 'G3 B3 E4'), 'A7': ('A1', 10, 'G3 C#4 E4'), 'C': ('C2', 9, 'G3 C4 E4'), 'G': ('G1', 9, 'G3 B3 D4')}
INTRO = 'Am C|G Am C|E7'
SNEAK = 'Am Am|G F9 E7 Am D9 Bb9 E7'
DOCTOR = 'Am C|G F|Am E7 Am D9|F9 Dm7|F G7'
SHOW = 'C9 Gm7 F Fm6 Am7 Dm7 Eb '
THINK = 'Dm7 G7 Cmaj A7 D9 E7 Am|D9 C|A7 Dm7 G7 Cmaj A7 D9 E7 F9 E7 '
CLIMB = 'F G7 Am|F G7'
MARCH = 'Am C|G F|Am E7 Am F|G Dm7|E7 G7'
PROG = ' '.join((INTRO, SNEAK, DOCTOR, SHOW + 'A7', THINK + CLIMB, SHOW + 'E7', MARCH, 'C9 Am7|G F9 E7')).split()
assert len(PROG) == BARS
def chord(b, a): c = PROG[b % BARS].split('|'); return CH[c[-1] if a >= 4 else c[0]]

def play(ch, start, part, ins, vol, pan=0, up=0, short=.95):
    for k, s in part.items():
        for a, n, l in notes(s): fm(ch, start + k, a, l * short, n + up, ins, vol, pan)
def lead(start, part, ins, vol, up=0, short=.95): play(2, start, part, ins, vol, 0, up, short)

# ----- The intro has one idea, and that's him: twice, the second time up to the chord that leads on
lead(0, {0: '0A4,5 5B4,1 6C5,1 7D5,1', 1: '0E5,2 2D5,2 4C5,2 6B4,2', 2: '0A4,5 5B4,1 6C5,1 7D5,1', 3: '0E5,2 2F5,2 4G#5,3.6'}, BRASS, 0x08)

# ----- Somebody's up to something. The brass asks, the pluck answers
lead(4, {0: '0A4,.9 1C5,.9 3E5,.9 4Eb5,1 5D5,1 6C5,1 7A4,.9', 1: '0C5,1.6', 2: '0A4,.9 1C5,.9 3Eb5,.9 4D5,1 5C5,1 6A4,1 7G4,.9', 3: '0G#4,1.6',
         4: '0A4,.9 1C5,.9 3E5,.9 4G5,1 5F#5,1 6E5,1 7C5,.9', 5: '0F#5,1.6', 6: '0D5,.9 1F5,.9 3Ab5,.9 4F5,1 5D5,1 6C5,1 7Bb4,.9', 7: '0B4,1 1D5,1 2F5,1 3E5,1.8'}, FAIR, 0x04)
lead(4, {1: '2E5,.5 2.5G5,.5 3A5,.5 3.5G5,.5 4D5,1 5B4,.5 5.5D5,.5 6G5,.5 6.5D5,.5 7B4,.8', 3: '2B4,.5 2.5D5,.5 3F5,.5 3.5D5,.5 4E5,1 5D5,.5 5.5B4,.5 6G#4,.5 6.5B4,.5 7E4,.8',
         5: '2A5,.5 2.5F#5,.5 3E5,.5 3.5C5,.5 4D5,1 5C5,.5 5.5D5,.5 6F#5,.5 6.5E5,.5 7C5,.8', 7: '5G#4,.5 5.5B4,.5 6D5,.5 6.5E5,.5 7G#5,.9'}, LIGHTS, 0x0a)

# ----- There he is! His own song, and the organ can't stop giggling in between
lead(12, {0: '0A4,4.8 5B4,1 6C5,1 7D5,1', 1: '0E5,2 2D5,2 4C5,2 6B4,2', 2: '0C5,1 1A4,.6 2A4,.6 3A4,1 4E4,.6 5E4,.6 6A4,1 7B4,.8', 3: '0D5,1 1C5,1 2B4,1 3D5,1.8',
          4: '0A4,4.8 5B4,1 6C5,1 7D5,1', 5: '0E5,2 2D5,2 4C5,2 6B4,2', 6: '0C5,1 1A4,.6 2A4,.6 3A4,1 4E4,.6 5E4,.6 6A4,1 7C5,.8', 7: '0D5,1 1B4,1 2D5,1 3F5,1.8'}, BRASS, 0x07)
lead(12, {3: '5B5,.5 5.5G#5,.5 6E5,.5 6.5D5,.5 7B4,.5 7.5G#4,.5', 7: '5G4,.5 5.5B4,.5 6D5,.5 6.5F5,.5 7G5,.5 7.5B5,.5'}, ORGAN, 0x10)

# ----- And the show begins! The call, the same one higher up, and the band's answers
CALL = {0: '2E5,1.6 4C5,1 5G4,1.7 7Bb4,1', 1: '1Bb4,1 2A4,1.7 4G4,1.7 6F4,1 7G4,1', 2: '0G4,3.4', 4: '2E5,1.6 4C5,1 5E5,1.7 7F5,1', 5: '1F5,1 2E5,1.7 4F5,1.7 6G5,1 7G5,1', 6: '0G5,3.4'}
lead(20, CALL, CITY, 0x07)
lead(20, {2: '4A4,.5 4.5C5,.5 5E5,.5 5.5F5,.5 6G5,.5 6.5A5,.5 7C6,.9', 3: '0Ab5,1 1F5,.5 1.5Ab5,.5 2F5,1 3D5,1.4 4.5C5,.5 5D5,.5 5.5F5,.5 6Ab5,1 7G5,1', 6: '4Bb4,.5 4.5D5,.5 5Eb5,.5 5.5G5,.5 6Bb5,1 7G5,1',
          7: '0E5,1 1G5,.5 1.5E5,.5 2C#5,1 3A4,1.4 4.5E5,.5 5G5,.5 5.5A5,.5 6C#5,.9'}, FAIR, 0x04)
lead(48, CALL, CITY, 0x05)
lead(48, {2: '4A5,.5 4.5G5,.5 5E5,.5 5.5C5,.5 6D5,.5 6.5E5,.5 7G5,.9', 3: '0Ab5,1.4 1.5G5,.5 2F5,1 3D5,1 4F5,.5 4.5Ab5,.5 5G5,.5 5.5F5,.5 6D5,1 7C5,1', 6: '4G5,.5 4.5Bb5,.5 5D6,.5 5.5Bb5,.5 6G5,1 7Eb5,1',
          7: '0D5,1 1E5,.5 1.5D5,.5 2B4,1 3G#4,1 4B4,.5 4.5D5,.5 5E5,.5 5.5G#5,.5 6B5,1 7G#5,1'}, PIPE, 0x04)

# ----- Thinking time: Falk's melody, all of it. It starts with a pickup, and leans on the third eighth like the drums and the bass do
SIGH = {-1: '7E5,1', 0: '0G5,1.4 1.5G5,1.4 3F5,7.5', 1: '5.5D5,.5 6F5,1 7G5,1', 2: '0F5,1.4 1.5F5,1.4 3E5,7.5', 3: '5.5C#5,.5 6E5,1 7F5,1', 4: '0E5,1.4 1.5E5,1.4 3D5,7.5', 5: '5.5B4,.5 6C5,1 7D5,1',
        6: '0C5,1.4 1.5C5,1.4 3D5,4 7D5,1', 7: '0E5,4.6'}
# The second time around it's somebody else, and a second voice joins in
RISE = {7: '5A4,1 6C5,1 7E5,1', 8: '0G5,1.4 1.5G5,1.4 3F5,7.5', 9: '4F5,1.4 5.5F5,.5 6G5,2', 10: '0F5,1.4 1.5F5,1.4 3E5,7.5', 11: '4E5,1.4 5.5E5,.5 6F5,2', 12: '0E5,1.4 1.5E5,1.4 3D5,4 7B4,3.6', 13: '4C5,1.4 5.5C5,.5 6B4,2',
        14: '0A4,1.4 1.5B4,1.4 3A4,6.5', 15: '2E5,2 4D5,1 5B4,1 6G#4,1 7B4,1'}
lead(28, SIGH, FLUTE, 0x02, 0, .99)
lead(28, RISE, PIPE, 0x00, 0, .97)
for k, v in RISE.items():
    for a, n, l in notes(v):
        if (28 + k) < 36: continue
        t = [p(x) + o for x in chord(28 + k, a)[2].split() for o in (-12, 0, 12)]
        fm(5, 28 + k, a, l * .97, max(x for x in t if x <= n - 3), STAB, 0x06, 1)
# It doesn't stop there: the same player goes on in the same rhythm, step by step up to the top and home again, right where the show's call begins
lead(44, {0: '0A4,1.4 1.5A4,1.4 3C5,4 7D5,1', 1: '0D5,1.4 1.5D5,1.4 3F5,4 7G5,1', 2: '0A5,1.4 1.5G5,1.4 3E5,1 4F5,3 7A5,1', 3: '0G5,1.4 1.5F5,1.4 3D5,1.4 4.5F5,1.4 6D5,1 7B4,1', 4: '0C5,1.8'}, PIPE, 0x00, 0, .97)

# ----- Nobody has known that one, so he gets the whole band
THEME = {0: '0A4,3 3A4,1 4A4,1 5B4,1 6C5,1 7D5,1', 1: '0E5,2 2D5,2 4C5,2 6B4,2', 2: '0C5,1 1A4,.6 2A4,.6 3A4,1 4E4,.6 5E4,.6 6A4,1 7B4,.8', 3: '0D5,1 1C5,1 2B4,1 3D5,2.6'}
lead(56, THEME, BRASS, 0x05); play(5, 56, THEME, STAB, 0x0a, 1, -12)
lead(56, {3: '6E5,.5 6.5G#5,.5 7B5,.8'}, PLUCK, 0x08)
FINALE = {0: '0A4,3 3A4,1 4A4,1 5B4,1 6C5,1 7D5,1', 1: '0E5,2 2D5,2 4C5,2 6B4,2', 2: '0C5,1 1A4,.6 2A4,.6 3A4,1 4E4,.6 5E4,.6 6A4,1 7B4,.8', 3: '0D5,1 1C5,1 2B4,1 3D5,2 5B4,1 6G4,1 7F4,1'}
lead(60, FINALE, CITY, 0x01, 12); play(5, 60, FINALE, STAB, 0x08, 1, 0)

# ----- One last call, and round again
LAST = {0: '0E5,1.6 2C5,1 3G4,1.7 5Bb4,1 6C5,1 7E5,1', 1: '0G5,1.6 2E5,1 3C5,1.7 5A4,1 6B4,1 7D5,1', 2: '0Eb5,1.6 2C5,1 3A4,1 4F5,1.7 6Eb5,1 7C5,1', 3: '0G#4,.7 1B4,.7 2D5,.7 3E5,1.6 5E4,.5 5.5F#4,.5 6G#4,.5 6.5B4,.5 7D5,.9'}
lead(64, LAST, BRASS, 0x00)

# ----- The echo: a second player, a bit late, out of tune by a hair, and further away
for s, l, n, ins, vol, pan, x in sorted(FM[2]):
    FM[3].append((s + 15, l, n, ins, vol + (0x0a if ins != FLUTE else 0x08), 1 if (s // BAR) % 2 else -1, 0))

# ----- The bass has got a riff of its own: what's added to the root, 's' its seventh, 'n' right next to the one that follows
GROOVES = {
    'sneak': [[(0, 0, .9), (1.5, 0, .4), (2, 12, .4), (3, 7, .4), (3.5, 's', .4), (4, 0, .9), (5.5, 12, .4), (6, 's', .4), (6.5, 7, .4), (7, 'n', .9)],
              [(0, 0, .9), (1.5, 0, .4), (2, 12, .4), (2.5, 0, .4), (3.5, 12, .4), (4, 0, .9), (5, 0, .4), (5.5, 7, .4), (6, 's', .4), (6.5, 12, .4), (7, 'n', .9)]],
    'show':  [[(0, 0, .9), (1, 12, .4), (1.5, 0, .4), (2.5, 0, .4), (3, 12, .9), (4, 0, .4), (4.5, 0, .4), (5, 12, .4), (6, 7, .4), (6.5, 's', .4), (7, 'n', .9)],
              [(0, 0, .9), (1, 12, .4), (1.5, 's', .4), (2, 7, .9), (3, 0, .4), (3.5, 0, .4), (4.5, 12, .4), (5, 's', .9), (6, 7, .4), (6.5, 12, .4), (7, 'n', .9)]],
    'think': [[(0, 0, 1.3), (1.5, 0, 1.3), (3, 7, .8), (4, 12, 1.3), (5.5, 7, .4), (6, 's', .8), (7, 'n', .8)]],
    'rise':  [[(0, 0, .9), (1.5, 0, .9), (2.5, 12, .4), (3, 7, .8), (4, 0, .9), (5, 12, .4), (5.5, 7, .4), (6, 's', .8), (7, 'n', .8)]],
    'climb': [[(k, 0 if k % 2 == 0 else 12, .6) for k in range(7)] + [(7, 'n', .8)]],
    'march': [[(0, 0, .7), (1, 12, .4), (1.5, 12, .4), (2, 0, .7), (3, 12, .7), (4, 0, .7), (5, 12, .4), (5.5, 12, .4), (6, 0, .7), (7, 'n', .8)]],
    'stop':  [[(0, 0, .7), (1, 7, .7), (2, 's', .7), (3, 12, 1.4), (5, 0, .4), (5.5, 2, .4), (6, 4, .4), (6.5, 7, .4), (7, 's', .8)]],
}
def groove(b):
    if b == 67: return 'stop'
    if b < 4 or 56 <= b < 64: return 'march'
    if b < 20: return 'sneak'
    return 'think' if 28 <= b < 36 else 'rise' if 36 <= b < 46 else 'climb' if 46 <= b < 48 else 'show'
for b in range(BARS):
    g = GROOVES[groove(b)]
    for a, i, l in g[b % len(g)]:
        root, seventh, _ = chord(b, a); r = p(root); r += 12 if r < p('F1') else 0
        nx = p(chord(b + 1, 0)[0]); nx += 12 if nx < p('F1') else 0
        n = (nx - 1 if nx > r else nx + 1) if i == 'n' else r + (seventh if i == 's' else i)
        fm(1, b, a, l, n + 12, POP if i == 12 and groove(b) != 'climb' else SLAP if groove(b) in ('show', 'stop') else BASS, 0x03 if a in (0, 4) else 0x06)

# ----- Chords that go somewhere: which two of their notes, from low to high
HITS = {
    'sneak': [[(1, .4, 0), (1.5, .4, 1), (3, .8, 0), (4.5, .4, 2), (5, .8, 1), (7, .4, 1), (7.5, .4, 0)], [(0, .4, 1), (1, .4, 0), (2.5, .8, 2), (4, .4, 1), (4.5, .4, 0), (6, .4, 1), (6.5, .4, 2), (7.5, .4, 1)]],
    'show':  [[(0, .9, 0), (1.5, .9, 1), (3, .8, 2), (4.5, .4, 1), (5, .8, 0), (6.5, .4, 1), (7, .8, 2)], [(0, .9, 1), (1.5, .4, 2), (2, .8, 1), (3.5, .9, 0), (5, .4, 1), (5.5, .4, 2), (6, .8, 1), (7.5, .4, 0)]],
    'march': [[(0, .9, 2), (1, .4, 1), (2, .4, 1), (3, .9, 1), (4, .4, 0), (5, .4, 0), (6, .9, 1), (7, .4, 2)]],      # What the boss song has below its first bars
    'stop':  [[(0, .7, 0), (1, .7, 1), (2, .7, 2), (3, 1.4, 2)]],
}
for b in range(BARS):
    g = groove(b)
    if g in ('think', 'rise', 'climb'):
        # Waves of notes, up over two octaves and down again
        for a in range(16):
            if b < 32 and a % 2: continue       # Calm at first
            w = sorted(p(x) + o for x in chord(b, a / 2)[2].split() for o in (12, 24))
            fm(4, b, a * .5, .47 if b >= 32 else .95, w[([0, 1, 2, 3, 4, 5, 4, 3, 2, 3, 4, 5, 4, 3, 2, 1] if b % 2 == 0 else [2, 1, 2, 3, 4, 3, 4, 5, 4, 5, 4, 3, 2, 3, 2, 1])[a]], PLUCK, (0x0b if a % 4 == 0 else 0x0f) + (2 if b < 36 else 1 if b < 46 else 0), -1)
        continue
    for a, l, i in HITS[g][b % len(HITS[g])]:
        v = [p(x) for x in chord(b, a)[2].split()]; v += [v[0] + 12]
        fm(4, b, a, l, v[i], STAB, (0x05 if a in (0, 4) else 0x08) + (4 if b >= 60 else 0), -1)
        if not 56 <= b < 64: fm(5, b, a, l, v[i + 1], STAB, (0x05 if a in (0, 4) else 0x08) + (4 if b >= 60 else 0), 1)
# The strings below the melody, and their runs while it holds a note
play(5, 28, {0: '0A4,8', 1: '0B4,4', 2: '0G4,8', 3: '0G4,1.9', 4: '0F#4,8', 5: '0G#4,1.9', 6: '0A4,4 4F#4,4', 7: '0G4,4', 16: '0F4,4 4A4,4', 17: '0B4,8', 18: '0A4,4 4C5,4'}, STRINGS, 0x09, 1, 0, .98)
RUN = {1: '4D4,.5 4.5F4,.5 5G4,.5 5.5B4,.5 6D5,.5 6.5B4,.5', 3: '2A4,.5 2.5Bb4,.5 3C#5,.5 3.5E5,.5 4G5,.5 4.5E5,.5 5C#5,.5 5.5A4,.5', 5: '2E4,.5 2.5G#4,.5 3B4,.5 3.5D5,.5 4G#5,.5 4.5E5,.5 5D5,.5 5.5B4,.5',
       19: '0G4,.5 .5A4,.5 1B4,.5 1.5C5,.5 2D5,.5 2.5E5,.5 3F5,.5 3.5G5,.5 4F5,.5 4.5E5,.5 5D5,.5 5.5E5,.5 6F5,.5 6.5G5,.5 7A5,.5 7.5B5,.5'}
play(5, 28, RUN, STRINGS, 0x0a, 1, 0, 1)
# ----- The versus riff runs below each long note of his, in the squares. And lights all around the stage
VERSUS = [(0, 'A4'), (.5, 'B4'), (1, 'C5'), (1.5, 'A4'), (2, 'E5'), (3, 'A4'), (3.5, 'B4'), (4, 'C5'), (4.5, 'A4'), (5, 'F5'), (6, 'A4'), (6.5, 'B4'), (7, 'C5'), (7.5, 'A4')]
for b in (0, 2, 12, 16, 56, 60):
    for a, n in VERSUS: psg(1, b, a, .45 if a not in (2, 5) else .9, p(n), 0x02, 0 if b >= 12 else 2); psg(2, b, a + .75, .45, p(n), 0x02, 5)
for b in range(BARS):
    g = groove(b)
    if g not in ('show', 'march') or b in (0, 2, 12, 16, 56, 60): continue
    for a in range(16):
        v = [p(x) for x in chord(b, a / 2)[2].split()]; up = [x + 24 for x in v] + [v[0] + 36]; n = up[[0, 1, 2, 3, 2, 1, 2, 3][a % 8]]
        if a % 2 == 0 or b >= 48: psg(1, b, a * .5, .45, n, 0x02, 3 if a % 4 == 0 else 5)
        if a % 2 == 0: psg(2, b, a * .5 + .75, .45, n, 0x02, 8)

# ----- The drums. The first groove is what Angel Island's are made of: congas all the way, so nothing ever stops
def beat(b, s):
    for a, n in s: drum(b, a, BOOM if n == KICK and a == 0 else n)
CONGAS = [(1, HIGHHIT), (1.5, TOM3), (3, TOM2), (3.5, LOWHIT), (5, HIGHHIT), (5.5, TOM3), (7, TOM1), (7.5, HIT)]
for b in range(BARS):
    g = groove(b); o = b - 12 if b >= 44 else b
    if o == 55: s = [(0, KICK), (1, SNARE), (2, SNARE), (3, KICK), (5, TOM1), (5.5, TOM1), (6, TOM2), (6.5, TOM3), (7, SNARE), (7.5, SNARE)]
    elif o in (3, 35): s = [(0, KICK), (1, SNARE), (2, KICK), (3, SNARE), (4, SNARE), (4.5, SNARE), (5, SNARE), (5.5, SNARE), (6, TOM1), (6.5, TOM2), (7, TOM3), (7.5, TOM4)]
    elif g not in ('think', 'rise') and o % 8 == 3: s = [(0, KICK), (1, HIGHHIT), (2, SNARE), (3, KICK), (4, KICK), (5, SNARE), (5.5, SNARE), (6, TOM1), (6.5, TOM2), (7, TOM3), (7.5, SNARE)]
    elif g == 'march': s = [(0, SNARE), (1, KICK), (2, KICK), (3, SNARE), (4, KICK), (5, KICK), (6, SNARE), (7, KICK)] if b % 2 == 0 else [(0, SNARE), (1, KICK), (2, KICK), (3, SNARE), (4, KICK), (5, SNARE), (5.5, SNARE), (6, SNARE), (7, SNARE)]
    elif g == 'think':      # Half as much at first, so there's room for the melody
        s = [(0, KICK), (1.5, KICK), (3, KICK), (4, SNARE)] + ([(1, HIGHHIT), (5, TOM3), (5.5, TOM2), (7, HIGHHIT)] if b < 32 else [e for e in CONGAS if e[0] not in (1.5, 3)])
        if b == 35: s = [(0, KICK), (3, KICK), (4, SNARE), (5, TOM1), (5.5, TOM1), (6, TOM2), (6.5, TOM3), (7, SNARE), (7.5, SNARE)]
    elif g == 'rise':
        s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE)] + [e for e in CONGAS if e[0] not in (1.5, 3)]
        if b == 43: s = [(0, KICK), (1.5, KICK), (2, SNARE), (3, KICK), (4, KICK), (5, TOM1), (5.5, TOM2), (6, SNARE), (7, TOM2), (7.5, TOM3)]
    elif g == 'climb': s = [(0, KICK), (2, KICK), (4, KICK), (6, KICK)] + CONGAS if o < 35 else [(k, SNARE) for k in range(8)] + [(7.5, SNARE)]
    elif g == 'sneak': s = [(0, KICK), (2, SNARE if b >= 12 else KICK), (4, KICK), (6, SNARE)] + CONGAS
    else: s = [(0, KICK), (2, SNARE), (3, KICK), (4, KICK), (6, SNARE)] + [e for e in CONGAS if e[0] != 3] + ([(4.5, KICK)] if b % 2 else [])
    beat(b, s)
    if b in (4, 12, 20, 28, 36, 48, 56, 64): DAC[:] = [e for e in DAC if e[0] != b * BAR]; drum(b, 0, CRASH)
    for a in range(16):
        if b == 67 and a in (3, 4, 5): continue
        if b < 32 and g == 'think' and a % 4: continue
        if a % 2 and g not in ('show',): continue
        hit = any(x == a * .5 and n == SNARE for x, n in s)
        psg(3, b, a * .5, .48, 0, 0x02 if hit or a == 14 and b % 2 == 0 else 0x01, 0 if hit else 2 if a % 4 == 2 else 4 if a % 2 == 0 else 6)

# ----- And all of it as bytes
HEADER = 6 + 6 * 4 + 3 * 6
def at_echo(kind, at): return kind == 'fm' and len(places) == 4
def track(events, kind, at):
    out = bytearray(); now = 0; state = {}
    def flag(name, value, *data):
        if state.get(name) != value:
            state[name] = value; out.extend(data)
    def rest(frames):
        while frames > 0:
            out.extend((0x80, min(frames, 0x7f))); frames -= min(frames, 0x7f)
    if kind == 'psg3': out.extend((0xf3, 0xe7))
    if at_echo(kind, at): out.extend((0xe1, 0x03))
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
            flag('mod', sings, *((0xf0, 0x0d, 0x01, 0x05, 0x04) if sings else (0xfa,)))      # Vibrato, once a note has been there for a moment
            base = 0x81 - 12
        else:
            flag('ins', ins, 0xf5, ins); flag('vol', vol, 0xe4, (15 - vol) << 3); base = 0x81 - 36
        left = end - start
        note = 0xc6 if kind == 'psg3' else base + n
        assert 0x81 <= note < 0xe0, (kind, n)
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
data = bytearray(HEADER)
places = []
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
if __name__ == '__main__':
    open(sys.argv[1], 'wb').write(data)
    print(len(data), 'bytes,', BARS * BAR / 60, 'seconds')
