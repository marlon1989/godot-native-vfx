#!/usr/bin/env python3
"""Oraculo independente da 6H-H3 (checker). Nao importa nada do repositorio: so as formulas do Godot.
Fonte (Godot 4.4-stable e 4.7.2-stable):
  particle_process_material.cpp  uniform vec4 color_value : source_color;  (conversao s2l na CPU, material_storage.cpp,
                                  Color::srgb_to_linear, SEM clamp: vale para x > 1)
  color_ramp / alpha_curve       sampler2D sem source_color: entram crus  (parameters.color *= texture(color_ramp, ...))
  material.cpp                   vertex_color_is_srgb: COLOR.rgb = s2l(COLOR.rgb) quando !OUTPUT_IS_SRGB (Forward+/Mobile)
  tonemap.glsl                   linear_to_srgb (modo Linear do Environment)
Uso: python gen_h3.py > h3_tabela.txt
"""
import sys

HDR_SCALE = 8.0       # teto da cor da camada (canal sRGB), VFX_HDR_SCALE
TINT_MAX = 65504.0    # teto do tint do shader padrao linear (apos a 2a conversao): maximo do half float

def s2l(x):
    x = max(x, 0.0)
    return x / 12.92 if x < 0.04045 else ((x + 0.055) / 1.055) ** 2.4

def l2s(x):
    if x != x:
        x = 0.0
    x = min(x, 1.0) if x > 0 else 0.0
    return 12.92 * x if x < 0.0031308 else 1.055 * x ** (1 / 2.4) - 0.055

def byte(v):
    return int(l2s(v) * 255.0 + 0.5)

def base(c):                      # cor da camada -> uniform u_hdr (float, sem teto alem do 8 do canal sRGB)
    return [s2l(min(max(x, 0.0), HDR_SCALE)) for x in c]

def pixel(c, ramp_b, a_b, vtx_srgb, shader, tex_b=255, mutant=None):
    """c: cor da camada; ramp_b: bytes da rampa; a_b: byte do alfa do vertice; tex: albedo ja em linear (quad branco = 1)."""
    tex = s2l(tex_b / 255.0)
    ramp = [b / 255.0 for b in ramp_b]
    a = a_b / 255.0
    u = base(c)
    if mutant == "sem_1a_conversao":      u = [min(max(x, 0.0), HDR_SCALE) for x in c]
    if mutant == "teto8_na_base_linear":  u = [min(s2l(x), HDR_SCALE) for x in c]
    if mutant == "conv_na_rampa":         ramp = [s2l(r) for r in ramp]
    if mutant == "conv_depois_da_rampa":  u = [s2l(min(x, 8) * r) / max(r, 1e-9) for x, r in zip(c, ramp)]
    tint = [x * r for x, r in zip(u, ramp)]
    seg = vtx_srgb and shader == "padrao"
    if mutant == "2a_conv_nos_portados" and shader == "portado": seg = vtx_srgb
    if mutant == "sem_2a_conv" and shader == "padrao": seg = False
    if seg:
        tint = [s2l(t) if mutant == "sem_teto_tint" else min(s2l(t), TINT_MAX) for t in tint]
    return tuple(byte(t * tex * a) for t in tint)

ROWS = [  # (nome, cor, rampa bytes, alfa byte)
    ("R1", (0.9, 0.7, 0.5), (204, 153, 102), 153),
    ("R2", (2.0, 1.5, 1.0), (64, 48, 32), 128),
    ("R3", (1.7, 2.3, 3.4), (64, 64, 64), 74),     # GroundMarkBright em q90 (rampa 0,249 -> byte 64; alfa 0,29 -> byte 74)
    ("R4", (1.7, 2.3, 3.4), (255, 255, 255), 255), # GroundMarkBright perto do pico da rampa: tudo satura
    ("R5", (8.0, 8.0, 8.0), (1, 1, 1), 255),       # teto 8 + rampa minima
    ("R6", (16.0, 16.0, 16.0), (1, 1, 1), 255),    # 16 == 8 (teto da cor da camada)
    ("R7", (8.0, 8.0, 8.0), (255, 255, 255), 3),   # textura cinza 2/255 (sprites/testes/hdr_quase_preto.png) e alfa 3: tint de
                                                    # s2l(131,4) = 107 061 > TINT_MAX, e 65504 x 2/255 lin x 3/255 < 1 (nao satura)
]
TEX_B = {"R7": 2}                                  # byte sRGB do albedo (quad branco = 255)
MODES = [("padrao_vtx_true", True, "padrao"), ("padrao_vtx_false", False, "padrao"),
         ("portado_vtx_true", True, "portado"), ("portado_vtx_false", False, "portado")]

if __name__ == "__main__":
    print("# H3: pixel (r g b) do centro de um quad branco, add sobre preto, linear. Gerado por gen_h3.py")
    for name, c, rb, ab in ROWS:
        for mname, vs, sh in MODES:
            if name == "R7" and sh == "portado": continue   # R7 so existe para o shader padrao (TINT_MAX)
            print(name, mname, *pixel(c, rb, ab, vs, sh, TEX_B.get(name, 255)))
    if len(sys.argv) > 1 and sys.argv[1] == "mutantes":
        for mut in ("sem_1a_conversao", "teto8_na_base_linear", "conv_na_rampa", "conv_depois_da_rampa", "2a_conv_nos_portados", "sem_2a_conv", "sem_teto_tint"):
            print("#MUT", mut)
            for name, c, rb, ab in ROWS:
                for mname, vs, sh in MODES:
                    print("#", name, mname, *pixel(c, rb, ab, vs, sh, TEX_B.get(name, 255), mutant=mut))
