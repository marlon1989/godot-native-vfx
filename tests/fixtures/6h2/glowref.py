"""Modelo de referencia INDEPENDENTE do glow do Godot 4.7.2 (Forward+, caminho compute) -- so numpy.
Fontes (godotengine/godot @ 4.7.2-stable): copy.glsl MODE_GAUSSIAN_BLUR+MODE_GLOW, renderer_scene_render_rd.cpp L580-620,
tonemap.glsl gather_glow/texture2D_bicubic/main L872-890. Coordenadas de imagem: linha 0 = topo."""
import numpy as np, sys
KERNEL = [0.2024, 0.1790, 0.1240, 0.0672, 0.0285]
LUMA = np.array([0.299, 0.587, 0.114])
DEF = dict(threshold=0.5, scale=1.5, intensity=0.1, levels=[0, 0.8, 0.4, 0.1, 0, 0.13, 0.25],
           strength=1.0, bloom=0.0, cap=12.0, exposure=1.0)
# --- chaves de mutante (so para provar que os fixtures discriminam) ---
MUT = dict(pairclamp=True, compress=True, softthr=True, usecap=True, kernel=KERNEL, sizefn=lambda n, i: max(1, n >> (i + 1)),
           bicubic=True, flipparity=False)

def bilinear(src, u, v):
    h, w, _ = src.shape
    x = u * w - 0.5; y = v * h - 0.5
    x0 = np.floor(x).astype(int); y0 = np.floor(y).astype(int)
    fx = (x - x0)[..., None]; fy = (y - y0)[..., None]
    def g(yy, xx): return src[np.clip(yy, 0, h - 1), np.clip(xx, 0, w - 1)]
    return (g(y0, x0) * (1 - fx) + g(y0, x0 + 1) * fx) * (1 - fy) + (g(y0 + 1, x0) * (1 - fx) + g(y0 + 1, x0 + 1) * fx) * fy

def idxp(q, n, pair=True):
    if not pair: return min(max(q, 0), n - 1)
    e = min(max(q & -2, 0), max(n - 2, 0))
    return e + (q & 1)

def smooth(e0, e1, x, soft=True):
    if not soft: return (x > e0).astype(float)
    t = np.clip((x - e0) / max(e1 - e0, 1e-6), 0, 1)
    return t * t * (3 - 2 * t)

def level_pass(src, wd, hd, first, p, m):
    ix = np.array([idxp(q, wd, m['pairclamp']) for q in range(-4, wd + 4)])
    iy = np.array([idxp(q, hd, m['pairclamp']) for q in range(-4, hd + 4)])
    if m['flipparity']:  # paridade em coordenadas GL (linha 0 = base): o erro que o mutante simula
        iy = np.array([hd - 1 - idxp(hd - 1 - q, hd, True) for q in range(-4, hd + 4)])
    U, V = np.meshgrid((ix + 0.5) / wd, (iy + 0.5) / hd)
    S = bilinear(src, U, V)
    wl = LUMA / max(p['cap'], 6.0)
    if first and m['compress']: S = S / (1 + (S @ wl))[..., None]
    k = m['kernel']; kk = [k[abs(i)] for i in range(-4, 5)]
    Hh = sum(kk[i] * S[:, i:i + wd] for i in range(9))
    C = sum(kk[j] * Hh[j:j + hd, :] for j in range(9))
    if first and m['compress']: C = C / (1 - (C @ wl))[..., None]
    C = C * p['strength']
    if first:
        C = C * p['exposure']
        lum = C.max(axis=2)
        fb = np.maximum(smooth(p['threshold'], p['threshold'] + p['scale'], lum, m['softthr']), p['bloom'])
        C = C * fb[..., None]
        if m['usecap']: C = np.minimum(C, p['cap'])
    return C

def build_levels(scene, p, m=MUT):
    h, w, _ = scene.shape
    lv = p['levels']
    mx = max([i for i, a in enumerate(lv) if a > 0.01], default=-1)
    out = []; src = scene
    for i in range(mx + 1):
        wd, hd = m['sizefn'](w, i), m['sizefn'](h, i)
        src = level_pass(src, wd, hd, i == 0, p, m)
        out.append(src)
    return out

def w0(a): return (1/6) * (a * (a * (-a + 3) - 3) + 1)
def w1(a): return (1/6) * (a * a * (3 * a - 6) + 4)
def w2(a): return (1/6) * (a * (a * (-3 * a + 3) + 3) + 1)
def w3(a): return (1/6) * (a * a * a)
def g0(a): return w0(a) + w1(a)
def g1(a): return w2(a) + w3(a)
def h0(a): return -1 + w1(a) / (w0(a) + w1(a))
def h1(a): return 1 + w3(a) / (w2(a) + w3(a))

def up(level, u, v, bicubic=True):
    hl, wl_, _ = level.shape
    if not bicubic: return bilinear(level, u, v)
    x = u * wl_ + 0.5; y = v * hl + 0.5
    ix = np.floor(x); iy = np.floor(y); fx = x - ix; fy = y - iy
    def tap(hx, hy): return bilinear(level, (ix + hx - 0.5) / wl_, (iy + hy - 0.5) / hl)
    gx0, gx1, hx0, hx1 = g0(fx), g1(fx), h0(fx), h1(fx)
    gy0, gy1, hy0, hy1 = g0(fy), g1(fy), h0(fy), h1(fy)
    return (gy0[..., None] * (gx0[..., None] * tap(hx0, hy0) + gx1[..., None] * tap(hx1, hy0)) +
            gy1[..., None] * (gx0[..., None] * tap(hx0, hy1) + gx1[..., None] * tap(hx1, hy1)))

def glow(scene, params=None, m=MUT):
    p = dict(DEF); p.update(params or {})
    h, w, _ = scene.shape
    lv = build_levels(scene, p, m)
    X, Y = np.meshgrid((np.arange(w) + 0.5) / w, (np.arange(h) + 0.5) / h)
    g = np.zeros((h, w, 3))
    for i, L in enumerate(lv):
        if p['levels'][i] > 0.0001: g += up(L, X, Y, m['bicubic']) * p['levels'][i]
    return g * p['intensity']

def out_srgb(scene, params=None, m=MUT):  # modo srgb: soma e clamp
    return np.clip(scene + glow(scene, params, m), 0, 1)
