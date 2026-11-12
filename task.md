---
workstream_id: schema-3d-painel
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-12
claim_policy: offer_not_claim
last_commit: 8836515
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="schema-3d-painel" active_lote="null" terminal_state="completed" target_agent="coordinator">
Exposição de parâmetros 3D (particles3d e trail3d) em vfx_schema_json e vfx_param_apply concluída, somada à Paridade 100% Godot 4.7.2 (8 prefabs + VFX_Sparks) e Blindagem WebAssembly / Editor WebGL2.
Portões: desktop 88/88 PASS, web 2/2 PASS, check_rules 0 violações, git_check OK.
</handoff_baton>

## 1. Estado Terminal Consolidado

- [x] [measured] **Exposição de Parâmetros 3D no Painel (`vfx_schema_json`)**: `particles3d_slots` (16 caminhos) e `trail3d_slots` (`life`, `length`) em `src/vfx_params.c`, `DICAS` e remoção de `length_seconds` em `web/painel.js`, testes em `tests/test_set_param.c` e `tests/test_palco_tira.js` (3 mutantes mortos); desktop 88/88, web 2/2. Detalhes: `.ai/sessions/2026-11-12-08-lote-schema-3d-painel.md`.
- [x] [measured] **Blindagem Palco/Tira e CSS 3D Web** (`22f6d17`): correção de `particles3d`/`trail3d` em `web/shell.html`, invariante sincronizado com `src/vfx_json.c` em `tests/test_exports.py`, `tests/test_palco_tira.js` (17 mutantes mortos); desktop 88/88, web 2/2. Detalhes: `.ai/sessions/2026-11-12-07-lote-blindagem-web-dom-css3d.md`.
- [x] [measured] **Suíte de Estresse e Memória WASM** (`8af9b0c`): `tests/test_wasm_estresse.js` (216L) cobrindo 9 fixtures 6g e 100 ciclos sem crescimento de heap (2 mutantes mortos); web 2/2. Detalhes: `.ai/sessions/2026-11-12-06-lote-blindagem-web-wasm.md`.
- [x] [measured] **Impactos 3D Tardios 6/6 (144 seeds)** (`6a0646f`, `e96962c`), **Paridade 6/6 VFX_Sparks (144 seeds)** (`f2ff3c1`) e **Projectile 12/12** (`2ab6621`).
- [x] [reported] Lotes anteriores consolidados em `PROJECT_MEMORY.md`, `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximos Candidatos (Opcional)

1. Todos os marcos e candidatos opcionais da `v0.1.0` estão concluídos.

## 3. Portão e Regras

- Portão: `ctest --test-dir build/desktop --output-on-failure`, `ctest --test-dir build/web --output-on-failure` e `python tools/check_rules.py`.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocações dinâmicas no frame loop.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1`.

## 4. Verbatim Residue

<verbatim_residue>
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `8af9b0c`
- `22f6d17`
- `e27eb04`
</verbatim_residue>
