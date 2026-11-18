---
date: 2026-11-18
route: memoria
role: memory_compactor
consolidated_by: agent
model: gpt-6.2-sol (high)
from_agent: compact (Codex)
workstream_id: paridade-trail3d-hdr-v020
terminal_state: completed
last_commit: 68d6cfe
abstract: "Lote 3 fechado em 68d6cfe com color_ramp linear HDR em trail3d e paridade aferida contra Godot 4.7.2-stable."
summary: "Rampas use_hdr de trail3d chegam ao shader como cor linear com escala por canal. O mutante falhou com exit 1 e a restauração recuperou a cor e o halo. flux_b de TrailBright ficou em 0.857..1.094 (p1) e 0.897..1.110 (p2). Portões desktop 94/94 e web 2/2, checker APPROVE."
keep_tokens: ["bd4c446", "68d6cfe", "trail3d", "TrailBright", "use_hdr", "color_ramp", "FORMAT_RGBAF", "TRAIL_LIN_SRC", "hdr_scale", "u_hdr_ramp", "ProbeHDRQuad.gd", "RunProjFly.gd", "--hdr-ramp"]
redaction_gate: clean [measured]
---

# Compact — Lote 3 de paridade HDR em trail3d

## Proveniência

[measured, git] Checkout inicialmente limpo em `master`, com HEAD `68d6cfe` sobre `bd4c446` (`fix(trail3d): suportar color_ramp linear HDR use_hdr (Lote 3)`). `git show` registrou `9 files changed, 220 insertions(+), 13 deletions(-)`.

| Arquivo | Inserções | Exclusões |
| --- | ---: | ---: |
| `.ai/tasks/lote-3-trail3d-hdr-color-ramp.md` | 39 | 0 |
| `src/vfx.h` | 2 | 0 |
| `src/vfx_json3d.c` | 55 | 1 |
| `src/vfx_trail3d.c` | 23 | 6 |
| `tests/test_draw_trail3d.c` | 40 | 0 |
| `tests/test_godot_arquivos.js` | 6 | 0 |
| `tests/test_godot_import.js` | 18 | 0 |
| `tests/test_vfx_json3d.c` | 31 | 1 |
| `web/godot_import.js` | 6 | 5 |

## Aferição do Godot e correção

[measured, fornecido] Em Godot `4.7.2-stable`, `ProbeHDRQuad.gd` mediu `GradientTexture1D` com `use_hdr = false` (`FORMAT_RGBA8`), que aplica `s2l` via `source_color` e produz `[64, 128, 64]` no framebuffer sRGB. Com `use_hdr = true` (`FORMAT_RGBAF`), o shader recebe floats lineares diretos, sem `s2l`, e produz `[137, 188, 137]`.

[measured, fornecido] `web/godot_import.js` emite `[t, [r, g, b, a]]` somente em `trail3d` com `use_hdr === true`. `VfxTrail3d` ganhou `is_hdr` e `hdr_scale[3]` (`sizeof(VfxEffect) = 216880 <= 217100`). `src/vfx_json3d.c` valida e amostra a `color_ramp` float com escala por canal `max > 0 ? max : 1.0f`. Em `src/vfx_trail3d.c`, `TRAIL_LIN_SRC` aplica `u_hdr_ramp > 0.5 ? fragColor.rgb * u_hdr : s2l(fragColor.rgb)`. [Especificação do Lote 3](../tasks/lote-3-trail3d-hdr-color-ramp.md)

## Prova de mutante

[measured, fornecido] Com `hdr_ramp = 0.0f` em `src/vfx_trail3d.c`, `test_draw_trail3d.exe --hdr-ramp` falhou com `exit 1` (`HDR sRGB=(64,128,64), halo=(0,0,0)`). Após restaurar o arquivo e aplicar `touch`, o teste passou (`HDR sRGB=(137,188,137), halo=(135,0,0)`).

## Aferição visual após a correção

[measured, fornecido] Comparação com Godot `4.7.2-stable` via `RunProjFly.gd`, com seed `100007` nos efeitos isolados e três seeds no composto.

| Recorte | Resultado |
| --- | --- |
| `p1_TrailBright` (`(6,3,1)`) | `b15 0.874..0.952`, `flux_b 0.857..1.094` (antes `0.490..0.626`), `q25 rgb20 [189.7, 157.2, 106.0]` vs Godot `[191.1, 157.6, 105.5]` |
| `p2_TrailBright` (`(7,7,7)->(0.8,3.4,7)`) | `b15 0.955..1.051` (antes `0.561..0.724`), `flux_b 0.897..1.110` (antes `0.431..0.592`), `q45 fb 0.995` |
| `vfx_Projectile02` composto | `q35 b15 1.015`, `flux_b 1.032`, `rgb20 d=(0.47, 1.85, 1.71)`, `q45 flux_b 0.851` (antes `0.701`) |

## Portões finais

[measured, fornecido] Resultados sobre o diff final.

| Comando ou revisão | Resultado |
| --- | --- |
| `cmake --workflow --preset desktop` | `100% tests passed out of 94` (`159.68s`) |
| `cmake --workflow --preset web` | `100% tests passed out of 2` (`1.30s`) |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas` |
| `python tests/test_git_check.py` | `Ran 2 tests in 0.336s`, `OK` |
| `@checker` GPT-6.2 Astra (`xhigh`, `-s read-only`) | `APPROVE` |

## Handoff

Workstream `paridade-trail3d-hdr-v020` encerrado em 2026-11-18 com `active_lote: null`, `terminal_state: completed` e `last_commit: 68d6cfe`.

<verbatim_residue>
- `bd4c446`
- `68d6cfe`
- `test_draw_trail3d.exe --hdr-ramp`
- `cmake --workflow --preset desktop && cmake --workflow --preset web`
- `python tools/check_rules.py` e `python tests/test_git_check.py`
</verbatim_residue>
