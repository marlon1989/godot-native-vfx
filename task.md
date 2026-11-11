---
workstream_id: costuras-maquinas-estado
active_lote: K2
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: claude-sonnet-5.5-medium (Antigravity)
updated_at: 2026-11-10
claim_policy: claim_acknowledged
last_commit: e174ff8
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" active_lote="K2" terminal_state="completed" target_agent="antigravity:claude-sonnet-5.5-medium">
Lote K2 concluído inline (Sonnet 5.5 Medium). Evidências na sessão do lote.
</handoff_baton>

## 1. Lotes Fechados (L2 em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`)
- [x] **Lote K2** (`rota: c`): LOWs do Lote K; R/G e `[16]=[8]` removidos de `test_linear_hdr.c` (4 mutantes mortos pela suíte linear), nota de Inf no `PLANO_VFX.md` — `.ai/sessions/2026-11-10-10-lote-k2-lows-linear-hdr.md`.
- [x] **Lote R1** (`rota: js`): harness e helpers extraídos para `tests/harness_fila.js`; `test_fila_painel.js` 493→446L, `test_fila_correcoes.js` 384→333L — `.ai/sessions/2026-11-10-09-lote-r1-harness-fila.md`.
- [x] **Lote P1** (`267842c`, `rota: js`): sliders e uniforms validam índice e camada, e uniforms validam o shader capturado — `.ai/sessions/2026-11-10-08-lote-p1-painel-defasado.md`.
- [x] **Lote N2** (`rota: js`, `bf957f1`, ajuste `ac2b090`): fechamento enfileirado descarta viva de outro documento; geração superada preserva `emAbertura`; desfazer explícito passa documento anterior — `.ai/sessions/2026-11-10-07-lote-n2-historico-abertura.md`.
- [x] **Lotes B–K, G0–G5, F1–F4, S1, E1, M1, C2, N1, I1, 3a, 3b, AoE-F1, rev5, A1, A2 (`8bd9dae`), MF1 (`4fe5a3e`):** todos fechados; histórico e resíduos literais em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.
- [x] **Lote TX1 (`6356686`):** textura 3D em modo linear filtrada em linear com mipmaps em gama; ImpactParticles q40 0,825 → 1,001; ImpactFlare q40 0,834 → 0,865; portão 80/80, 1/1, check_rules 0 — `.ai/sessions/2026-11-10-02-lote-tx1-textura-linear.md`.
- [x] **Lote BB1 (`dc2c6d2`, descartado):** achatamento vertical de `ImpactFlare` (`draw_facing` com up do mundo) altera Projectile01/02 sem referência Godot; código revertido — `.ai/sessions/2026-11-10-03-descarte-bb1-compact.md`.
- [x] **Lote 1.d (`83b75ca`):** subitem d do AoE pela média de 24 seeds (`100000k+7`), diferença `(2,94, 2,92, 2,25) <= 6`, aprovado; portão 80/80, 1/1, check_rules 0 — `.ai/sessions/2026-11-10-04-lote-1d-media-24-seeds.md`.
- [x] **Lote S3 (`b4014b9`):** rastros de Sparks com teste estrutural (`test_sparks_streaks.c`), oráculo estatístico Godot falhou SE — `.ai/sessions/2026-11-10-05-lote-s3-rastros-sparks.md`.
- [x] **Lote S4 (`fc21443`, ajuste `8b90f77`):** referência Projectile em 96 seeds; limite inclusivo de SE corrigido; [measured] portão 82/82, 1/1, check_rules 0 — `.ai/sessions/2026-11-10-06-lote-s4-medicao-projectile.md`.
- [x] **Fidelidade AoE × Godot (item 1):** subitens **a** (`2ede389`/`8bd9dae`), **b** (`4fe5a3e`), **c** (`6356686`) e **d** (`83b75ca`) fechados.

## 2. Próximos Passos e Pendências Abertas (decisão do usuário)
1. **Candidatos a lote pós-K2:** nenhum aberto na workstream `costuras-maquinas-estado`; próximo alvo é a paridade do Projectile (8/12 medidas).
2. **Pendências fora da spec (sem lote obrigatório):**
   - `strip` instável: 0 falhas em ~410 rodadas; S2 aguarda evidência (`.ai/sessions/2026-11-08-03-lote-s1-strip.md`).
   - `M1-c` não isola refazer; `abrir()` superada chama `vfx_load_json` com `efeito` mais novo sem guarda de geração; `limparHistorico` zera globais de `edicao_viva.js`; `web/gradiente.js:84` decrementar `sel`.
   - `step_one` (`src/vfx_particles3d.c:236`) usa amostra mais próxima para `accelerate`/`damp`; `src/vfx_3d.c` com 470L (extração em 450L).
   - Projectile: paridade runtime × Godot pendente em 8/12 medidas; `trail3d` sem linearização; barra da timeline cortada em `end`; `graphify-out` desatualizado.

## 3. Regras e Verificação Rápida
- **Portão:** `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` + `python tools/check_rules.py`.
- **Roteamento Anti-Burn (`.ai/_rules/model-routing.md`):** `Inline-First` ($\le 2$ arq com spec fechada sem spawnar `@maker`), `@checker` estático em 1 turno Read-Only (sem rebuilds), teto de 1 reauditoria.
- **Nota JS:** `node --test tests/test_low_c.js` exige `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim Residue (2 lotes mais recentes)
<verbatim_residue>
- K2: [measured] mutantes M1-M4 de `vfx_material3d.c` mortos pela suíte linear (M1/M3 só por `linear_color`), CMake desktop 82/82, web 1/1, `python tools/check_rules.py` 0 violações. Todos exit 0.
- R1: [measured] `node --test` fila_painel + fila_correcoes 45/45, CMake desktop 82/82, web 1/1, `python tools/check_rules.py` 0 violações. Todos exit 0.
</verbatim_residue>
