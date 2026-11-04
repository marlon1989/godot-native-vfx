import numpy as np
from glowref import *
W, H = 640, 360
def blank(): return np.zeros((H, W, 3))
def disc(R, c, cx=320, cy=180):
    s = blank(); yy, xx = np.mgrid[0:H, 0:W]
    s[((xx + 0.5 - cx) ** 2 + (yy + 0.5 - cy) ** 2) < R * R] = c
    return s
def onehot(i, a=1.0): l = [0] * 7; l[i] = a; return l
def row(xs, y=180): return [(x, y) for x in xs]
def col(ys, x=320): return [(x, y) for y in ys]
CASES = {}
CASES['U'] = (np.full((H, W, 3), 0.25), dict(threshold=0.1, scale=0.3, intensity=1.0), [(320, 180), (0, 0), (639, 359), (10, 300)])
CASES['D'] = (disc(40, (3, 1.5, 0.75)), dict(intensity=0.25), row([362, 366, 372, 384, 408, 456, 560]) + col([222, 228, 240, 264, 320]))
disc24 = disc(24, (4, 4, 4))
for i, xs, ys in ((0, [345, 347, 350, 354, 360, 368], [205, 208, 214]), (1, [346, 350, 356, 364, 376, 392], [206, 214, 226]), (2, [350, 360, 372, 388, 410, 440], [210, 226, 250])):
    CASES[f'L{i}'] = (disc24, dict(levels=onehot(i), intensity=1.0), row(xs) + col(ys))
imp = blank(); imp[180, 320] = 2000
for i, xs in ((0, [320, 321, 322, 324, 328, 332]), (1, [321, 324, 328, 332, 340, 352]), (2, [324, 332, 340, 352, 368, 384])):
    CASES[f'I{i}'] = (imp, dict(threshold=0.0, scale=0.001, levels=onehot(i), intensity=1.0), row(xs) + col([181, 184, 192, 200]))
half = blank(); half[:, :320] = 2.0
for i in (3, 4, 5, 6):
    CASES[f'H{i}'] = (half, dict(levels=onehot(i), intensity=0.5), [(x, y) for x in (150, 300, 330, 360, 420, 520, 630) for y in (180, 8, 352)])
CASES['CAP'] = (disc(30, (0, 0, 200)), dict(levels=onehot(0), intensity=0.01), row([351, 352, 354, 357, 362, 372]))
tl = blank(); tl[0:30, 0:60] = 4; bl = blank(); bl[330:360, 0:60] = 4
for i in (4, 5):
    CASES[f'E{i}T'] = (tl, dict(levels=onehot(i), intensity=0.5), [(x, y) for x in (0, 30, 80, 140) for y in (40, 100, 200, 359)])
    CASES[f'E{i}B'] = (bl, dict(levels=onehot(i), intensity=0.5), [(x, y) for x in (0, 30, 80, 140) for y in (319, 259, 160, 0)])
CASES['DEF7'] = (disc(40, (3, 1.5, 0.75)), dict(intensity=0.25, levels=[0, 0.8, 0.4, 0.1, 0, 0.13, 0.25]), row([362, 368, 380, 400, 440]))
