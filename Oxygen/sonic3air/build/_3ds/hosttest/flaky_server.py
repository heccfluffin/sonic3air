#!/usr/bin/env python3
"""For the host test: a server whose connections break off. /cut/<n> ends each answer after n bytes, /whole/<n> can't continue either
(it always starts over, and only the first try is cut), /files/<name> slowly sends a file from the current folder."""

import http.server
import os
import re
import sys
import time

DATA = bytes((k * 7 + k // 251) & 0xff for k in range(1000000))
tries = {}


class Handler(http.server.BaseHTTPRequestHandler):
	protocol_version = 'HTTP/1.1'

	def log_message(self, *args):
		pass

	def send_slowly(self, name):
		if not os.path.exists(name):
			self.send_response(404)
			self.send_header('Content-Length', '0')
			self.end_headers()
			return
		with open(name, 'rb') as file:
			data = file.read()
		self.send_response(200)
		self.send_header('Content-Length', str(len(data)))
		self.end_headers()
		try:
			for start in range(0, len(data), 20000):
				self.wfile.write(data[start:start + 20000])
				time.sleep(0.02)
		except OSError:
			pass			# Cancelled

	def do_GET(self):
		tries[self.path] = tries.get(self.path, 0) + 1
		kind, _, cut = self.path[1:].partition('/')
		if kind == 'files':
			self.send_slowly(os.path.basename(cut))
			return
		cut = int(cut or 1000)
		start = 0
		match = re.match(r'bytes=(\d+)-$', self.headers.get('Range', ''))
		if match and kind != 'whole':
			start = int(match.group(1))
			self.send_response(206)
			self.send_header('Content-Range', f'bytes {start}-{len(DATA) - 1}/{len(DATA)}')
		else:
			self.send_response(200)
		if kind == 'whole' and tries[self.path] > 1:
			cut = len(DATA)
		self.send_header('Content-Length', str(len(DATA) - start))
		self.end_headers()
		self.wfile.write(DATA[start:start + cut])
		self.close_connection = True


server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
with open(sys.argv[1], 'w') as file:
	file.write(str(server.server_port))
server.serve_forever()
