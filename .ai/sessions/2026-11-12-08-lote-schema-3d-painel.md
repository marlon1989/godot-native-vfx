---
abstract: "Exposição de parâmetros 3D (particles3d e trail3d) em vfx_schema_json e vfx_param_apply com edição viva no painel web."
summary: "Lote despachado via tools/dispatch.ps1 (auto -> sonnet medium): adicionados particles3d_slots (16 caminhos) e trail3d_slots (life, length) em src/vfx_params.c com validação min <= max para as 5 faixas VfxParam; sincronizadas DICAS e remoção de length_seconds ao editar length em web/painel.js; coberto em tests/test_set_param.c e tests/test_palco_tira.js com 3 mutantes mortos. Portões: desktop 88/88 PASS, web 2/2 PASS, check_rules 0 violações."
keep_tokens: "vfx_params.c, particles3d_slots, trail3d_slots, vfx_schema_json, length_seconds, test_set_param.c, test_palco_tira.js"
---

# Sessão 2026-11-12-08: Exposição de Parâmetros 3D (`particles3d` e `trail3d`) em `vfx_schema_json` e Edição Viva no Painel

## 1. Contexto e Roteamento
- **Workstream:** `schema-3d-painel`.
- **Rota:** `gpu-cor` + `js` via `tools/dispatch.ps1` (`auto` $\to$ `sonnet medium`).
- **Juiz de Portão & Orquestrador:** Antigravity (`Gemini 4 Argon Medium`).

## 2. Componentes Entregues
1. [`src/vfx_params.c`](file:///c:/Users/marli/OneDrive/Documentos/Code/godot-vfx/src/vfx_params.c) (168L):
   - Adicionados `particles3d_slots` (`life`, `amount`, `explosiveness`, `randomness`, `life_random`, `spread`, `speed.min/max`, `radial_accel.min/max`, `damping.min/max`, `angle.min/max`, `scale.min/max`) e `trail3d_slots` (`life`, `length`).
   - Validação `min_le_max` estendida para os 5 `VfxParam` de `VfxParticles3d` via `ranges_ordered`.
   - `SCHEMA` (`vfx_schema_json`) expandido com os blocos `"particles3d"` e `"trail3d"`.
2. [`web/painel.js`](file:///c:/Users/marli/OneDrive/Documentos/Code/godot-vfx/web/painel.js) (410L):
   - `DICAS` atualizado com unidades e descrições para os parâmetros 3D.
   - `definirCaminho` remove `camada.length_seconds` ao editar `length`, evitando que `vfx_load_json` ignore o `length` editado em recargas estruturais.
3. [`tests/test_set_param.c`](file:///c:/Users/marli/OneDrive/Documentos/Code/godot-vfx/tests/test_set_param.c) (212L) e [`tests/test_palco_tira.js`](file:///c:/Users/marli/OneDrive/Documentos/Code/godot-vfx/tests/test_palco_tira.js) (80L):
   - `test_particles3d_params` e `test_trail3d_params` validam equivalência de simulação (`vfx_layer_sim3d` / `vfx_layer_trail3d`), recusa de `min > max` nas 5 faixas e limites fora de faixa.
   - `test_schema` valida todos os limites de `"particles3d"` e `"trail3d"` e asserta `sizeof TYPES == sizeof EFFECTS`.

## 3. Prova de Morte de Mutantes
- **Mutante 1 (`find_slot` sem `VFX_LAYER_PARTICLES3D`):** `test_set_param.exe` falha com `EXIT_C:1` (`FAIL amount vivo aceito`, `FAIL particles3d: set_param = carregar o JSON` e 32 falhas no schema).
- **Mutante 2 (`min_le_max` sem `VFX_LAYER_PARTICLES3D`):** `test_set_param.exe` falha com `EXIT_C_MIN_MAX:1` (`FAIL particles3d: speed.max < min recusado`, `radial_accel.min > max`, `damping.min`, `angle.min`, `scale.min`).
- **Mutante 3 (`definirCaminho` sem `delete camada.length_seconds`):** `node --test tests/test_palco_tira.js` falha com `EXIT_JS:1` (`Expected values to be strictly equal: true !== false`).

## 4. Portões Finais
- `cmake --workflow --preset desktop`: **88/88 PASS (100%)**
- `cmake --workflow --preset web`: **2/2 PASS (100%)**
- `python tools/check_rules.py`: **0 violações, 0 exceções usadas**
- `python tests/test_git_check.py`: **OK**
