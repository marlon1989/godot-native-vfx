---
type: Session
session_id: 2026-11-22-01-compact-exportador-godot-v1-shaders-zip
date: 2026-11-22
route: memoria
role: memory_compactor
consolidated_by: agent
model: Gemini 4 Neon (Medium)
from_agent: compact (Gemini)
workstream_id: exportador-godot-v1-shaders-zip
terminal_state: completed
last_commit: 4291077
abstract: "Exportador Godot 4.7.2 3D linear 100% nativo (0906a1e..4291077): .tscn, GDScript delays, shaders godot_scroll/godot_dissolve, .zip com assets e paridade fogos_artificio_3d (24 seeds, ±2.7%) + round-trip AoE01/Sparks01/Projectile01_Impact."
summary: "Lotes E1-E5: web/godot_export_{tscn,shader,zip}.js + web/godot_export.js + botão Exportar Godot (.zip); vfx/fogos_artificio_3d.json + oráculo 24 seeds contra Godot 4.7.2 real (q12 1.0269, q28 0.9726, q42 0.9825, q58 0.9950); round-trip real Godot 4.7.2 em AoE01 (MAD<=0.11), VFX_Sparks01 (MAD<=0.076) e Projectile01_Impact (MAD<=0.002). Portão: 109/109 desktop (95.69s) + 2/2 web (2.75s) + check_rules 0 + git_check 2/2."
keep_tokens:
  - 0906a1e
  - 3ce6f8b
  - 9757433
  - a8a7af9
  - 4291077
  - web/godot_export_tscn.js
  - web/godot_export_shader.js
  - web/godot_export_zip.js
  - web/godot_export.js
  - vfx/fogos_artificio_3d.json
  - tools/godot_ref/medir_fogos_runtime.c
  - tools/godot_ref/comparar_fogos.py
  - tests/fixtures/godot_ref/fogos_artificio_3d.json
  - tests/test_godot_export.js
  - tests/test_comparar_fogos.py
cites:
  - _rules/coding-standards.md
  - _rules/test-policy.md
  - decisions/0005-pipeline-3d-e-parser-json.md
  - decisions/0006-editor-web-importador-godot-servidor-shaders.md
cited_by: []
redaction_gate: clean [measured]
---

# Sessão 2026-11-22: Exportador Godot 4.7.2 v1, Shaders `.gdshader` e Empacotamento `.zip` (`0906a1e`..`4291077`)

## 1. Resumo Executivo (Milestone Supersession Applied)

- **Escopo aprovado (v1):** Exportação 3D `color_space: "linear"` 100% nativa do Godot 4.7.2 (sem plugins externos), com validação *fail-loud* em camadas 2D, `srgb`, `end`, `motion` e shaders não portados.
- **Lote E1 (`0906a1e`):** `web/godot_export_tscn.js` + `web/godot_export.js` (`particles3d`, `camera`, `glow`, `floor`, curvas lineares por trechos em `Curve._data` com `T.flut()` garantindo `Variant::FLOAT`, `billboard_keep_scale = true`, `fixed_fps = 60`, `use_fixed_seed = true`) + `tests/test_godot_export.js`.
- **Lote E2 (`3ce6f8b`):** Suporte a `start > 0` via `GDScript` embutido (`SubResource` com `@export var delays` + `create_timer(delay)` + `emitting = false`, mantendo round-trip automático com `GodotImport`) + botão **Exportar Godot** em `web/shell.html` / `web/app.js` / `web/app_entrada.js`.
- **Lote E3 (`9757433`):** Criado `vfx/fogos_artificio_3d.json` (`Foguete`, `Clarao`, `BuqueOuro`, `EstalosNeon`) e oráculo de 24 seeds espaçadas (`100000*k + 7`) contra Godot 4.7.2 real (`tools/godot_ref/medir_fogos_runtime.c`, `tools/godot_ref/comparar_fogos.py`, `tests/fixtures/godot_ref/fogos_artificio_3d.json`, `tests/test_comparar_fogos.py`) `[measured]`:
  - `q12`: razão `1.0269`, `dC=0.74px`, `dRGB=(3.6,7.4,4.2)` (`SE_godot=1.14%`)
  - `q28`: razão `0.9726`, `dC=0.39px`, `dRGB=(3.8,8.0,2.7)` (`SE_godot=0.51%`)
  - `q42`: razão `0.9825`, `dC=0.46px`, `dRGB=(0.1,6.1,2.0)` (`SE_godot=0.85%`)
  - `q58`: razão `0.9950`, `dC=4.43px`, `dRGB=(0.8,6.4,4.2)` (`SE_godot=1.01%`)
- **Lote E4 (`a8a7af9`):** `web/godot_export_shader.js` exporta `godot_scroll` e `godot_dissolve` como `Shader` + `ShaderMaterial` embutidos (incluindo `GradientTexture2D` e `INV_VIEW_MATRIX` para `billboard: "particles"`), compilados e renderizados com `0` erros no Godot 4.7.2 Vulkan Forward+ `[measured]`.
- **Round-trips reais no Godot 4.7.2 (`seed = 100007`) `[measured]`:**
  - `AoE01` (11 camadas, `godot_scroll`, `Cylinder/HalfSphere/Ring.obj`, `delays`): `MAD(Orig, Reex) = 0.02..0.11 / 255` (`q25..q90`), razão de área `0.9861..1.0077`.
  - `VFX_Sparks01` (`turbulence` 4D + colisão chão): `MAD = 0.019..0.076 / 255`, razão `0.9592..1.0148`.
  - `Projectile01_Impact` (8 camadas + `godot_dissolve`): `MAD = 0.000..0.002 / 255`, razão `0.9905..1.0000`.
- **Lote E5 (`4291077`):** `web/godot_export_zip.js` (escritor ZIP STORE + CRC-32 determinístico sem dependências) + `GodotExport.exportarComAssets` + download `.zip` em `web/app.js` lendo assets de `Module.FS.readFile("/sprites/" + rel)`; validado com `zipfile.ZipFile.testzip()` (`None`) e `8/8` testes em `tests/test_godot_export.js` `[measured]`.

## 2. Verificação & Portão Verde (`4291077`)

- `cmake --workflow --preset desktop`: `109/109` passed (`95.69s`) `[measured]`
- `cmake --workflow --preset web`: `2/2` passed (`2.75s`) `[measured]`
- `python tools/check_rules.py --explain`: `0 violações, 0 exceções usadas` `[measured]`
- `python tests/test_git_check.py`: `Ran 2 tests in 0.409s OK` `[measured]`
