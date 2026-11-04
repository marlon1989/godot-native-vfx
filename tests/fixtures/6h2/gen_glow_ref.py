"""Gera glow_ref.txt: o valor LINEAR esperado (scene + glow, limitado a [0,4]) nos pixels amostrados de cada caso, pelo
modelo independente glowref.py (glow do Godot 4.7.2, Forward+). x,y com a linha 0 no topo. Uso: python gen_glow_ref.py > glow_ref.txt
Linhas: "caso x y R G B"; "SUM caso valor" = soma de (R+G+B)/255 de todos os pixels fora do bloco 8x8, depois de arredondar
cada canal a 8 bits (o que o teste mede na imagem de saida)."""
import numpy as np
from cases import *
def fmt(k, x, y, v): return "%s %d %d %s" % (k, x, y, ' '.join('%.6f' % t for t in v))
print("# caso x y R G B (linear, scene+glow, min 4); gerado por gen_glow_ref.py (modelo glowref.py, Godot 4.7.2)")
for k, (s, p, pts) in CASES.items():
    o = np.clip(s + glow(s, p), 0, 4)
    for x, y in pts: print(fmt(k, x, y, o[y, x]))
for c in (0.0625, 0.125, 0.25, 0.375, 0.5):   # T: campo uniforme, limiar suave thr 0.1 scale 0.3, intensity 0.5, nivel 2 (indice 1) peso 1
    s = np.full((H, W, 3), c)
    o = np.clip(s + glow(s, dict(threshold=0.1, scale=0.3, intensity=0.5, levels=onehot(1))), 0, 4)
    print(fmt("T%g" % c, 320, 180, o[180, 320]))
FORTE2 = dict(threshold=0.5, scale=0.5, intensity=1.0, levels=onehot(1))
for c in (1, 2, 4):                            # B8: bloco 8x8 em (316..323, 176..183) de cor c, parametros FORTE2
    s = blank(); s[176:184, 316:324] = c; o = np.clip(s + glow(s, FORTE2), 0, 4)
    for x, y in [(315, 180), (314, 180), (312, 180), (308, 180), (324, 180), (326, 180), (332, 180), (320, 175), (320, 170), (320, 184), (320, 190)]:
        print(fmt("B8c%d" % c, x, y, o[y, x]))
    q = np.round(np.clip(o, 0, 1) * 255) / 255
    m = np.ones((H, W), bool); m[176:184, 316:324] = False
    print("SUM B8c%d %.4f" % (c, q[m].sum()))
