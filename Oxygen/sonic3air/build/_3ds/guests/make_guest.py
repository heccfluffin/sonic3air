#!/usr/bin/env python3
"""Packs a character for this port's own modes (like Eggspionage) from a strip of 15 pictures, see N3DSGuests.h:
   standing, ducking, hurt, 8 for walking, 4 for rolling. Each cell is 64x64, with the character's middle at (32, 40).

   make_guest.py <strip.png> <out.guest> <NAME> <where it's from> <who made it>"""
import struct
import sys
from PIL import Image

CELL, MIDDLE = 64, (32, 40)
strip = Image.open(sys.argv[1]).convert('RGBA')
name, source, author = (text.encode('ascii') for text in sys.argv[3:6])
assert strip.size == (CELL * 15, CELL) and 0 < len(name) <= 12 and len(source) <= 60 and len(author) <= 60

palette = [(0, 0, 0)]
pictures = b''
for k in range(15):
	cell = strip.crop((k * CELL, 0, (k + 1) * CELL, CELL))
	left, top, right, bottom = cell.getchannel('A').getbbox()
	pictures += struct.pack('<BBhh', right - left, bottom - top, MIDDLE[0] - left, MIDDLE[1] - top)
	for y in range(top, bottom):
		for x in range(left, right):
			r, g, b, a = cell.getpixel((x, y))
			if a >= 128 and (r, g, b) not in palette[1:]:
				palette.append((r, g, b))
			pictures += bytes([(palette.index((r, g, b), 1) if a >= 128 else 0)])
assert len(palette) <= 256
with open(sys.argv[2], 'wb') as out:
	out.write(b'S3G1' + b''.join(bytes([len(text)]) + text for text in (name, source, author)))
	out.write(bytes([len(palette) - 1]) + b''.join(bytes(color) for color in palette) + pictures)
print(f'{sys.argv[2]}: {len(palette) - 1} colors, {len(pictures)} bytes of pictures')
