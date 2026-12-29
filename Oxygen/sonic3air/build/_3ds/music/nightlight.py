# Nightlight: a lullaby in D, for whoever is still awake. All of it is new.
# Writes a file for the game's own sound driver: python3 nightlight.py nightlight.smps
from songkit import *

song = Song(20, 32)                       # 90 beats per minute, three in a bar
song.BAR = 20 * 6
v = lambda k, s=False: song.voice(SHARED, k, s)
BASS, BELLS, FLUTE, STRINGS, PLUCK = v(0x15), v(0x10), v(0x0f, 1), v(0x19, 1), v(0x12)
UP[BELLS] = -12
fm, psg, play = song.fm, song.psg, song.play

PROG = 'D Bm7 G A7 D F#m G A7 D Bm7 G A7 Bm G A7 D G A F#m Bm G A D D7 G Gm D Bm Em7 A7 D D'.split()
assert len(PROG) == song.BARS

A = {0: '0F#5,1.9 2A5,3.8', 1: '0B5,1.9 2A5,1.9 4F#5,1.9', 2: '0G5,1.9 2B5,3.8', 3: '0A5,1.9 2G5,1.9 4E5,1.9',
     4: '0F#5,1.9 2A5,1.9 4D6,1.9', 5: '0C#6,1.9 2A5,3.8', 6: '0B5,1.9 2D6,1.9 4B5,1.9', 7: '0A5,5.7',
     8: '0F#5,1.9 2A5,3.8', 9: '0B5,1.9 2A5,1.9 4F#5,1.9', 10: '0G5,1.9 2B5,3.8', 11: '0A5,1.9 2C#6,1.9 4E6,1.9',
     12: '0F#6,1.9 2D6,3.8', 13: '0E6,1.9 2D6,1.9 4B5,1.9', 14: '0A5,1.9 2G5,1.9 4E5,1.9', 15: '0D5,5.7'}
B = {0: '0B5,2.9 3D6,2.9', 1: '0C#6,1.9 2E6,3.8', 2: '0A5,2.9 3C#6,2.9', 3: '0D6,1.9 2B5,3.8', 4: '0B5,1.9 2D6,1.9 4G6,1.9', 5: '0F#6,1.9 2E6,1.9 4C#6,1.9', 6: '0D6,3.8 4F#6,1.9', 7: '0A6,1.9 2F#6,1.9 4C6,1.9',
     8: '0B5,1.9 2D6,3.8', 9: '0Bb5,1.9 2D6,3.8', 10: '0A5,1.9 2F#5,1.9 4A5,1.9', 11: '0B5,3.8 4F#5,1.9', 12: '0G5,1.9 2B5,1.9 4E6,1.9', 13: '0C#6,1.9 2A5,1.9 4G5,1.9', 14: '0D5,1.9 2F#5,1.9 4A5,1.9', 15: '0D6,5.7'}
play(2, 0, A, BELLS, 0x05, up=12)
play(2, 16, {k: B[k] for k in range(14)}, FLUTE, 0x0a)
play(2, 16, {k: B[k] for k in (14, 15)}, BELLS, 0x07, up=12)
song.echo(2, 3, 30, 0x0e)
for b, name in enumerate(PROG):
    low, t = chord(name)
    fm(1, b, 0, 5.6, low + 12, BASS, 0x0b)
    order = (0, 1, 2, 3, 2, 1)
    if b >= 4:
        for a, k in enumerate(order): fm(4, b, a, 1.4, t[k] + (12 if b >= 16 else 0), PLUCK, 0x0c + (0 if a == 0 else 4), -1 if a % 2 else 1)
    if b >= 8: fm(5, b, 0, 5.8, t[1] if b % 2 else t[2], STRINGS, 0x0d, 0)
    # A clock somewhere in the house
    for a in (0, 3): psg(3, b, a, .3, 0, 0x01, 10 if a == 0 else 12)
if __name__ == '__main__': song.finish(sys.argv[1])
