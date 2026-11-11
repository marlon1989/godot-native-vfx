---
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Projectile Godot 4.7.2 consolidado: 12/12 medidas PASS, portões desktop/web e regras verdes."
summary: "[measured] Projectile: 12/12 em 96 seeds; Impact02 q3=0,897, Muzzle02 q15=1,004; VfxEffect=216.880 B; desktop 84/84, web 1/1, regras 0."
keep_tokens: "2ab6621, c68a24e, Projectile, 12/12, 96 seeds, Flare02.png.mips, 216880"
redaction_gate: clean [measured]
---

# Compactação 2026-11-11 — Projectile 12/12

- [measured] 96-seed comparator: 12/12 métricas em [0,85, 1,15]. Projectile01 segue 6/6; Projectile02 Impact q3=0,897 e Muzzle q15=1,004.
- [measured] `sizeof(VfxEffect)` = 216.880 bytes; teto 217.100.
- [measured] `cmake --workflow --preset desktop`: 84/84; `cmake --workflow --preset web`: 1/1; `python tools/check_rules.py`: 0 violações.
- Causas finais: refinamento das amostras de curva Bézier em `web/godot_import.js`; mips canônicos de Godot para `Flare02.png` via `sprites/demo/Textures/Flare02.png.mips`; extração da rotina linear para `src/vfx_texture_linear.c`.
- Evidência detalhada e tabela das 12 medidas: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.

<verbatim_residue>
- `cmake --build build/desktop`
- `ctest --test-dir build/desktop -R "glow_levels|linear_parse|seed3d|draw3d" --output-on-failure`
- `build/desktop/medir_projectile_runtime.exe 1 96`
- `python tools/godot_ref/comparar_projectile.py tests/fixtures/godot_ref/projectile.json runtime96.csv`
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `git diff --check`
- Redaction scan: `Select-String -Path task.md,PROJECT_MEMORY.md,.ai/sessions/2026-11-11-02-compact-projectile-12-12.md -Pattern $pattern` — No matching patterns.
- `web/godot_import.js`
- `src/vfx_texture_linear.c`
- `src/vfx_3d.c`
- `src/vfx_3d.h`
- `sprites/demo/Textures/Flare02.png.mips`
- `tools/godot_ref/exportar_mips.gd`
- `tests/test_godot_arquivos.js`
- `tests/fixtures/6g`
- `2ab6621`
- `c68a24e`
</verbatim_residue>