#!/usr/bin/env python3
"""Makes update.txt, a file of each release: the game's updater (N3DSUpdater.cpp) reads it to find out if there's a newer build,
how large the downloads are, whether they arrived in one piece (SHA-256), and what's new."""

import argparse
import hashlib
import os
import struct
import sys

NUM_BUILDS = 6		# Of What's New

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--label', required=True, help='like b139-1234567')
parser.add_argument('--build', required=True, type=int, help="CI's run number")
parser.add_argument('--cia', required=True)
parser.add_argument('--3dsx', required=True, dest='dsx')
parser.add_argument('--output', required=True)
args = parser.parse_args()


def get_title_version(data):
	"""The version the 3DS sees: it's in the title's metadata, after the certificates and the ticket"""
	header, _, _, certificates, ticket = struct.unpack_from('<IHHII', data)
	position = 0
	for size in (header, certificates, ticket):
		position += (size + 63) & ~63
	return struct.unpack_from('>H', data, position + 0x140 + 0x9c)[0]


def describe(path):
	with open(path, 'rb') as file:
		data = file.read()
	if data[:4] == b'\x20\x20\0\0' and get_title_version(data) != args.build:
		sys.exit(f'{path} has the title version {get_title_version(data)}, not {args.build}: the 3DS could refuse to install it over an older build')
	return f'{len(data)} {hashlib.sha256(data).hexdigest()}'


lines = ['sonic3air-3ds update 1', f'label={args.label}', f'build={args.build}', f'cia={describe(args.cia)}', f'3dsx={describe(args.dsx)}', '']
builds = 0
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'whatsnew.txt'), encoding='utf-8') as file:
	for line in file.read().splitlines():
		if line.startswith('## '):
			builds += 1
			if builds > NUM_BUILDS:
				break
		if builds > 0 and line:
			lines.append(line)
with open(args.output, 'w', encoding='utf-8', newline='\n') as file:
	file.write('\n'.join(lines) + '\n')
print(f'{args.output}: build {args.build}')
