#!/usr/bin/env python3
"""Writes default_ir.wav: the response of a guitar speaker in a closed cabinet, calculated from a few filters.

It stands in for the original's resources/default_ir.wav, whose origin isn't documented. Not a recording, nor made from one.
Filters are the ones of the Audio EQ Cookbook, 44.1 kHz, stereo, 32 bit float.
"""
import math
import os
import struct

RATE = 44100
LENGTH = 2048

# type, frequency in Hz, Q, gain in dB
FILTERS = [
    ("highpass", 75, 0.9, 0),      # the closed cabinet
    ("peak", 115, 1.2, 4.0),       # its resonance
    ("peak", 420, 0.9, -5.0),      # less boxy
    ("peak", 1500, 1.0, 1.5),
    ("peak", 2700, 1.3, 6.0),      # the cone breaks up
    ("peak", 3900, 3.0, -3.5),
    ("lowpass", 4800, 0.9, 0),     # and radiates little above
    ("lowpass", 5600, 0.7, 0),
]


def coefficients(kind, frequency, q, gain):
    w = 2 * math.pi * frequency / RATE
    c, alpha, a = math.cos(w), math.sin(w) / (2 * q), 10 ** (gain / 40)
    if kind == "peak":
        b, d = (1 + alpha * a, -2 * c, 1 - alpha * a), (1 + alpha / a, -2 * c, 1 - alpha / a)
    elif kind == "lowpass":
        b, d = ((1 - c) / 2, 1 - c, (1 - c) / 2), (1 + alpha, -2 * c, 1 - alpha)
    else:
        b, d = ((1 + c) / 2, -(1 + c), (1 + c) / 2), (1 + alpha, -2 * c, 1 - alpha)
    return [x / d[0] for x in b], [x / d[0] for x in d]


signal = [1.0] + [0.0] * (LENGTH - 1)
for parameters in FILTERS:
    b, a = coefficients(*parameters)
    x1 = x2 = y1 = y2 = 0.0
    for i, x in enumerate(signal):
        y = b[0] * x + b[1] * x1 + b[2] * x2 - a[1] * y1 - a[2] * y2
        x2, x1, y2, y1 = x1, x, y1, y
        signal[i] = y

fade = LENGTH // 4
for i in range(fade):
    signal[LENGTH - fade + i] *= 0.5 + 0.5 * math.cos(math.pi * i / fade)
peak = max(abs(x) for x in signal)

data = b"".join(struct.pack("<ff", x / peak, x / peak) for x in signal)
header = b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 3, 2, RATE, RATE * 8, 8, 32) + b"data" + struct.pack("<I", len(data))
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "default_ir.wav"), "wb") as f:
    f.write(b"RIFF" + struct.pack("<I", len(header) + len(data)) + header + data)
