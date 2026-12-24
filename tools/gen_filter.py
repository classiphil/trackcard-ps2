#!/usr/bin/env python3
"""Erzeugt iop/filter.h: 8-Punkt-Filter in 160 Phasen fuer 44,1 -> 48 kHz (147/160).
Aufruf: gen_filter.py iop/filter.h"""
import sys
import numpy as np
L, T = 160, 8
def bank(fc, beta):
    B = np.zeros((L, T))
    for p in range(L):
        x = np.arange(T) - (T // 2 - 1) - p / L
        w = np.i0(beta * np.sqrt(np.clip(1 - (x / (T / 2)) ** 2, 0, 1))) / np.i0(beta)
        h = fc * np.sinc(fc * x) * w
        B[p] = h / h.sum()
    return B
if __name__ == '__main__':
    B = bank(0.95, 5)
    Q = np.round(B * 0.92 * 16384).astype(int) # 0,7 dB Reserve gegen Uebersteuern
    with open(sys.argv[1], 'w') as f:
        f.write('/* erzeugt von tools/gen_filter.py */\n#define F_PHASEN 160\n#define F_SCHRITT 147\nstatic const short filter[F_PHASEN][8] = {\n')
        for z in Q: f.write('{' + ','.join(map(str, z)) + '},\n')
        f.write('};\n')
