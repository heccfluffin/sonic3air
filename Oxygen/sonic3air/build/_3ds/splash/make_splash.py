#!/usr/bin/env python3
"""
Generates the 3DS loading screen (shown on the top screen from the moment the game opens until the first frame).

Output:
  s3air_splash.bin   400 x 240 pixels, RGBA (bytes R, G, B, A per pixel, rows top to bottom), zlib-compressed.
                     Embedded into the game by CMakeLists.txt; the game decompresses it at startup.
  splash_preview.png What it looks like.

Usage:
  python3 make_splash.py                   -> the default design (like the Sonic Gear and the bottom screen's part of the loading screen)
  python3 make_splash.py --design aero     -> the first one (Frutiger Aero style). Both are drawn from scratch, without game artwork
  python3 make_splash.py --image my.png    -> use your own 400 x 240 picture instead

Needs Pillow (pip install pillow).
"""

import argparse
import math
import os
import re
import zlib

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 400, 240
HERE = os.path.dirname(os.path.abspath(__file__))


def load_font(size, bold=True):
	candidates = ["DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf",
				  "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
				  "arialbd.ttf" if bold else "arial.ttf"]
	for name in candidates:
		try:
			return ImageFont.truetype(name, size)
		except OSError:
			pass
	return ImageFont.load_default()


def centered_text(draw, y, text, font, fill, shadow=None):
	box = draw.textbbox((0, 0), text, font=font)
	x = (WIDTH - (box[2] - box[0])) // 2 - box[0]
	if shadow:
		draw.text((x + 2, y + 2), text, font=font, fill=shadow)
	draw.text((x, y), text, font=font, fill=fill)


def load_pixel_font():
	"""The Sonic Gear's font, right from the game's source code: letter -> (width, eight rows of bits, the lowest one is on the left)"""
	path = os.path.join(HERE, "../../../../oxygenengine/source/oxygen/platform/3ds/N3DSPixelFont.cpp")
	glyphs = {}
	with open(path, encoding="utf-8") as file:
		for letter, width, rows in re.findall(r"\{ '(\\?.)', (\d+), \{ ([^}]*) \} \}", file.read()):
			glyphs[letter[-1]] = (int(width), [int(row, 16) for row in rows.split(",")])
	return glyphs


def gear_design():
	"""Like the bottom screen (see N3DSSplash.cpp): hexagons on a dark blue screen, a ring, and blocky letters."""
	def rgb(value):
		return ((value >> 16) & 0xff, (value >> 8) & 0xff, value & 0xff)

	def mix(a, b, share):
		return tuple(int(x + (y - x) * share) for x, y in zip(a, b))

	black, white, line = (0, 0, 0), (255, 255, 255), rgb(0x3aa0ff)
	img = Image.new("RGB", (WIDTH, HEIGHT))
	px = img.load()
	for y in range(HEIGHT):
		color = mix(rgb(0x030a1e), line, max(34 - y / 5, 6) / 256)
		if y % 2 == 1:
			color = mix(color, black, 60 / 256)
		for x in range(WIDTH):
			px[x, y] = color

	def hexagon(center_x, center_y, size, color, lit):
		"""Filled, or just an outline with lit = None"""
		for y in range(max(int(center_y - size), 0), min(int(center_y + size) + 1, HEIGHT)):
			for x in range(max(int(center_x - size), 0), min(int(center_x + size) + 1, WIDTH)):
				dx, dy = abs(x - center_x), abs(y - center_y)
				depth = size * 0.866 - max(dy, dx * 0.866 + dy * 0.5)
				if depth < 0:
					continue
				if lit is None:
					if depth < 2.5:
						px[x, y] = mix(px[x, y], color, (30 if depth < 1 or depth >= 2 else 70) / 256)
				elif depth < 1:
					px[x, y] = mix(px[x, y], mix(black, color, 0.35), 0.8)
				elif depth < 2.8:
					px[x, y] = mix(mix(black, color, 0.43), mix(color, white, 0.31), lit)
				elif depth < 4.2:
					px[x, y] = mix(black, color, 0.2)
				else:
					px[x, y] = mix(mix(mix(black, color, 0.12), color, lit * 0.875), white, max((center_y - y) * lit / 200, 0))

	# The same pattern as below, in the same places. Its middle is 40 further to the right here
	colors = [0x2878ff, 0xffc818, 0xf83850]
	middle_x, middle_y = 200, 78
	filled = {(-5, -1): 0, (-4, 0): 1, (-5, 1): 2, (5, -1): 0, (4, 0): 1, (5, 1): 2, (-4, -2): 0, (4, -2): 0, (-4, 2): 2, (4, 2): 2}
	for column in range(-6, 7):
		for row in range(-6, 9):
			if (column + row) & 1:
				continue
			x, y = middle_x + column * 36, middle_y + row * 21
			if (column, row) in filled:
				hexagon(x, y, 23, rgb(colors[filled[(column, row)]]), 0.9 if abs(column) == 5 or row == 0 else 0.25)
			elif not (abs(column) <= 3 and -3 <= row <= 5):
				hexagon(x, y, 23, line, None)

	# A big ring
	hexagon(middle_x, middle_y, 62, line, 0.16)
	for y in range(-36, 37):
		for x in range(-36, 37):
			off = abs(math.hypot(x, y) - 25)
			if off >= 10.5:
				continue
			light = -(x + y) / 36
			color = rgb(0x402800) if off > 8.3 else mix(rgb(0xffdc30), rgb(0xfff8c0), min(light, 1)) if light > 0 else mix(rgb(0xffdc30), rgb(0xd87808), min(-light, 1))
			if off < 2 and -1.45 < light < -0.2:
				color = mix(color, rgb(0xffe880), 0.6)
			px[middle_x + x, middle_y + y] = color
	for x, y, size in ((middle_x - 21, middle_y - 21, 9), (middle_x + 27, middle_y + 9, 5)):
		for k in range(-size, size + 1):
			for i in range(-(1 if abs(k) < size / 2 else 0), (1 if abs(k) < size / 2 else 0) + 1):
				px[x + k, y + i] = white
				px[x + i, y + k] = white

	glyphs = load_pixel_font()

	def text(y, content, scale, top, bottom, outline):
		width = sum(glyphs[letter][0] + 1 for letter in content) * scale - scale
		for around in ((scale // 2 + 1) if outline else 0, 0):
			x = (WIDTH - width) // 2
			for letter in content:
				glyph_width, rows = glyphs[letter]
				for row in range(8 * scale):
					for column in range(glyph_width * scale):
						if not rows[row // scale] >> (column // scale) & 1:
							continue
						for dy in range(-around, around + (3 if around else 1)):
							for dx in range(-around, around + 1):
								if 0 <= x + column + dx < WIDTH and 0 <= y + row + dy < HEIGHT:
									px[x + column + dx, y + row + dy] = outline if around else mix(top, bottom, row / (8 * scale - 1))
				x += (glyph_width + 1) * scale

	# A band for the title, with lines like those on the bottom screen
	for y in range(144, 202):
		for x in range(WIDTH):
			px[x, y] = mix(black, line, 0.59) if y in (144, 201) else mix(px[x, y], rgb(0x02081a), 0.82)
	text(154, "SONIC 3 A.I.R.", 3, rgb(0xfff6a0), rgb(0xf8a010), rgb(0x102a80))
	text(186, "FOR NEW 3DS", 1, white, white, rgb(0x0a2a60))
	text(218, "LOADING...", 1, mix(line, white, 0.5), mix(line, white, 0.5), None)
	return img


def aero_design():
	"""Frutiger Aero style: glossy sky, light rays, bubbles, a green hill and a glass panel - all drawn from scratch."""
	from PIL import ImageFilter
	import random

	rng = random.Random(3)
	img = Image.new("RGBA", (WIDTH, HEIGHT))
	px = img.load()

	# Sky: deep blue at the top to bright cyan near the horizon
	for y in range(HEIGHT):
		t = y / (HEIGHT - 1)
		r = int(20 + 120 * t)
		g = int(90 + 140 * t)
		b = int(200 + 50 * t)
		for x in range(WIDTH):
			px[x, y] = (r, g, b, 255)

	def overlay(layer, blur=0):
		nonlocal img
		if blur:
			layer = layer.filter(ImageFilter.GaussianBlur(blur))
		img = Image.alpha_composite(img, layer)

	# Soft light rays from the top left
	rays = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(rays)
	origin = (-40, -60)
	for i in range(7):
		angle = math.radians(18 + i * 9)
		spread = math.radians(2.2)
		far = 700
		p1 = (origin[0] + far * math.cos(angle - spread), origin[1] + far * math.sin(angle - spread))
		p2 = (origin[0] + far * math.cos(angle + spread), origin[1] + far * math.sin(angle + spread))
		d.polygon([origin, p1, p2], fill=(255, 255, 255, 38))
	overlay(rays, blur=6)

	# Sun glow
	glow = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(glow)
	d.ellipse([-70, -90, 90, 70], fill=(255, 255, 240, 150))
	overlay(glow, blur=30)

	# Flowing aurora ribbons
	ribbons = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(ribbons)
	for k, (base, amp, alpha) in enumerate([(120, 18, 70), (135, 14, 50), (150, 22, 40)]):
		points = [(x, base + amp * math.sin(x / 55.0 + k * 1.3)) for x in range(-10, WIDTH + 11, 5)]
		d.line(points, fill=(255, 255, 255, alpha), width=3)
	overlay(ribbons, blur=1.5)

	# Green glossy hill at the bottom
	hill = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(hill)
	d.ellipse([-120, 188, 520, 420], fill=(70, 185, 40, 255))
	d.ellipse([-60, 196, 300, 330], fill=(110, 215, 60, 255))
	overlay(hill)
	shine = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(shine)
	d.ellipse([20, 198, 240, 222], fill=(220, 255, 180, 120))
	overlay(shine, blur=4)

	# Bubbles: translucent, with a rim and a highlight
	bubbles = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(bubbles)
	placed = []
	for _ in range(16):
		r = rng.randint(6, 22)
		cx = rng.randint(10, WIDTH - 10)
		cy = rng.randint(10, 190)
		if 40 < cx < 360 and 30 < cy < 175:		# Keep the panel area clear
			continue
		if any(math.hypot(cx - x, cy - y) < r + size + 3 for x, y, size in placed):		# One of them was on top of another
			continue
		placed.append((cx, cy, r))
		d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(255, 255, 255, 30), outline=(255, 255, 255, 140), width=1)
		h = max(2, r // 3)
		d.ellipse([cx - r // 2 - h // 2, cy - r // 2 - h // 2, cx - r // 2 + h, cy - r // 2 + h], fill=(255, 255, 255, 200))
	overlay(bubbles, blur=0.6)

	# Glass panel: rounded, translucent, with a gloss highlight on its upper half
	panel_box = [50, 38, 350, 168]
	shadow = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	ImageDraw.Draw(shadow).rounded_rectangle([panel_box[0] + 3, panel_box[1] + 5, panel_box[2] + 3, panel_box[3] + 5], radius=20, fill=(0, 40, 90, 90))
	overlay(shadow, blur=5)
	panel = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(panel)
	d.rounded_rectangle(panel_box, radius=20, fill=(255, 255, 255, 70), outline=(255, 255, 255, 190), width=2)
	overlay(panel)
	gloss = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d = ImageDraw.Draw(gloss)
	d.rounded_rectangle([panel_box[0] + 6, panel_box[1] + 4, panel_box[2] - 6, panel_box[1] + 52], radius=16, fill=(255, 255, 255, 70))
	overlay(gloss, blur=1)

	# Text
	d = ImageDraw.Draw(img)
	title_font = load_font(34)
	sub_font = load_font(16)
	small_font = load_font(11, bold=False)
	centered_text(d, 58, "Sonic 3 A.I.R.", title_font, fill=(255, 255, 255), shadow=(20, 70, 140))
	centered_text(d, 102, "for New 3DS", sub_font, fill=(235, 248, 255), shadow=(20, 70, 140))

	# Glossy "Loading..." pill
	pill_box = [150, 128, 250, 152]
	pill = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
	d2 = ImageDraw.Draw(pill)
	d2.rounded_rectangle(pill_box, radius=12, fill=(40, 170, 60, 255), outline=(220, 255, 210, 255), width=1)
	d2.rounded_rectangle([pill_box[0] + 3, pill_box[1] + 2, pill_box[2] - 3, pill_box[1] + 11], radius=8, fill=(255, 255, 255, 110))
	overlay(pill)
	d = ImageDraw.Draw(img)
	pill_font = load_font(13)
	centered_text(d, 133, "Loading...", pill_font, fill=(255, 255, 255), shadow=(20, 90, 30))

	centered_text(d, 212, "Unofficial port by heccfluffin", small_font, fill=(255, 255, 255), shadow=(30, 90, 20))
	centered_text(d, 225, "Original game by Eukaryot & contributors", small_font, fill=(235, 255, 225), shadow=(30, 90, 20))
	return img.convert("RGB")


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--image", help="Your own 400 x 240 picture to use instead of the default design")
	parser.add_argument("--design", choices=["gear", "aero"], default="gear", help="Which one of the two designs")
	args = parser.parse_args()

	if args.image:
		img = Image.open(args.image).convert("RGB")
		if img.size != (WIDTH, HEIGHT):
			raise SystemExit(f"The picture must be exactly {WIDTH} x {HEIGHT} pixels (it is {img.size[0]} x {img.size[1]})")
	else:
		img = aero_design() if args.design == "aero" else gear_design()

	img.save(os.path.join(HERE, "splash_preview.png"))
	raw = img.convert("RGBA").tobytes()		# R, G, B, A per pixel, rows top to bottom
	with open(os.path.join(HERE, "s3air_splash.bin"), "wb") as file:
		file.write(zlib.compress(raw, 9))
	print(f"Wrote s3air_splash.bin ({len(raw)} bytes uncompressed) and splash_preview.png")


if __name__ == "__main__":
	main()
