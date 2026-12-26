#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The CW band pass table of src/adsp.c (cw_k): two equal RBJ constant-peak band passes in cascade at 8000 Hz, b0, a1, a2
# in Q14. Each Q is solved so the cascade is the menu's width at -3 dB for every note (Settings > CW filter and CW pitch).
# Before (2026-12-22) Q = 450 / width for every note: the width was right only at 700 Hz (106 Hz for "250 Hz" at 300 Hz,
# 320 Hz at 1000 Hz). Prints the C table: python3 tools/gen_cw_filters.py
import math

FS = 8000.0
PITCH = [700] + list(range(300, 700, 50)) + list(range(750, 1050, 50))	# index 0 = 700 (the default)
WIDTH = [250, 50, 100, 150, 350, 500]					# index 0 = 250 (the default)

def coef(f0, q):
	w = 2 * math.pi * f0 / FS
	al = math.sin(w) / (2 * q)
	return al / (1 + al), 2 * math.cos(w) / (1 + al), (1 - al) / (1 + al)	# b0, -a1, a2

def gain2(c, f):	# |H(f)|^2 of the two sections in cascade
	b0, a1, a2 = c
	z = complex(math.cos(2 * math.pi * f / FS), -math.sin(2 * math.pi * f / FS))
	h = b0 * (1 - z * z) / (1 - a1 * z + a2 * z * z)
	return abs(h) ** 4

def width(c, f0):	# the -3 dB width of the cascade, Hz
	def edge(a, b):	# a inside the band, b outside
		for _ in range(60):
			m = (a + b) / 2
			if gain2(c, m) > 0.5: a = m
			else: b = m
		return (a + b) / 2
	return edge(f0, FS / 2 - 1) - edge(f0, 1)

def solve(f0, bw):	# the Q that gives bw: wider as Q drops
	lo, hi = 0.05, 200.0
	for _ in range(80):
		q = math.sqrt(lo * hi)
		if width(coef(f0, q), f0) > bw: lo = q
		else: hi = q
	return math.sqrt(lo * hi)

def q14(c):
	return tuple(int(round(v * 16384)) for v in c)

if __name__ == "__main__":
	print("static const int16_t cw_k[15][6][3] = {")
	for f0 in PITCH:
		row = ", ".join("{%d,%d,%d}" % q14(coef(f0, solve(f0, bw))) for bw in WIDTH)
		print("\t{ %s },\t// %d Hz" % (row, f0))
	print("};")
