import numpy as np, copy
from cases import *
def run(m=None, pmod=None, blend=None):
    res = {}
    for k, (s, p, pts) in CASES.items():
        pp = dict(p)
        if pmod: pp = pmod(k, pp)
        mm = dict(MUT); mm.update(m or {})
        g = glow(s, pp, mm)
        o = np.clip(s + g - (s * g if blend == 'screen' else 0) if blend else s + g, 0, 1)
        res[k] = np.array([o[y, x] for x, y in pts]) * 255
    return res
base = run()
def swap(k, p): l = list(p.get('levels', DEF['levels'])); l[1], l[2] = l[2], l[1]; p['levels'] = l; return p
def shift(k, p):
    l = list(p.get('levels', DEF['levels'])); p['levels'] = [0] + l[:-1]; return p
MUTS = {
 'sem pair-clamp (clamp simples)': dict(m=dict(pairclamp=False)),
 'paridade em coord GL': dict(m=dict(flipparity=True)),
 'sem compressao de firefly': dict(m=dict(compress=False)),
 'limiar duro': dict(m=dict(softthr=False)),
 'sem teto (cap)': dict(m=dict(usecap=False)),
 'kernel 5 taps': dict(m=dict(kernel=[0.2024/0.9, 0.1790/0.9, 0.1240/0.9, 0, 0])),
 'nivel n com res n>>i (1 nivel acima)': dict(m=dict(sizefn=lambda n, i: max(1, n >> i))),
 'nivel n com ceil': dict(m=dict(sizefn=lambda n, i: max(1, -(-n // (2 ** (i + 1)))))),
 'upsample bilinear (sem bicubico)': dict(m=dict(bicubic=False)),
 'pesos 2 e 3 trocados': dict(pmod=swap),
 'niveis deslocados 1 (indice errado)': dict(pmod=shift),
 'mistura screen': dict(blend='screen'),
}
if __name__ == '__main__':
    for name, kw in MUTS.items():
        r = run(**kw)
        worst = {k: float(np.abs(r[k] - base[k]).max()) for k in base}
        top = sorted(worst.items(), key=lambda t: -t[1])[:4]
        print('%-40s' % name, ' '.join('%s=%.1f' % t for t in top))
