---
workstream_id: costuras-maquinas-estado
terminal_state: completed
from_agent: claude-fable-5-2
consolidated_by: agent (poda Anti-Burn v3.4 após 83b75ca/b4014b9, 2026-11-10)
updated_at: 2026-11-10
claim_policy: offer_not_claim
last_commit: fc21443
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): bastão da workstream `costuras-maquinas-estado`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal (Lotes Fechados Colapsados — L2 em `.ai/concepts/historico-e-decisoes.md`)
- [x] **Lotes B–K, G0–G5, F1–F4, S1, E1, M1, C2, N1, I1, 3a, 3b, AoE-F1, rev5, A1, A2 (`8bd9dae`), MF1 (`4fe5a3e`):** todos fechados; histórico e resíduos literais em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.
- [x] **Lote TX1 (`6356686`):** textura 3D em modo linear filtrada em linear com mipmaps em gama; ImpactParticles q40 0,825 → 1,001; ImpactFlare q40 0,834 → 0,865; portão 80/80, 1/1, check_rules 0 — `.ai/sessions/2026-11-10-02-lote-tx1-textura-linear.md`.
- [x] **Lote BB1 (`dc2c6d2`, descartado):** achatamento vertical de `ImpactFlare` (`draw_facing` com up do mundo) altera Projectile01/02 sem referência Godot; código revertido — `.ai/sessions/2026-11-10-03-descarte-bb1-compact.md`.
- [x] **Lote 1.d (`83b75ca`):** subitem d do AoE pela média de 24 seeds (`100000k+7`), diferença `(2,94, 2,92, 2,25) <= 6`, aprovado; portão 80/80, 1/1, check_rules 0 — `.ai/sessions/2026-11-10-04-lote-1d-media-24-seeds.md`.
- [x] **Lote S3 (`b4014b9`):** rastros de Sparks com teste estrutural (`test_sparks_streaks.c`), oráculo estatístico Godot falhou SE — `.ai/sessions/2026-11-10-05-lote-s3-rastros-sparks.md`.
- [x] **Lote S4 (medição Projectile):** referência dos quatro prefabs em 96 seeds (`projectile.json`, SE <= 5%), comparador e teste no CTest; portão 82/82, 1/1, check_rules 0 — `.ai/sessions/2026-11-10-06-lote-s4-medicao-projectile.md`.
- [x] **Fidelidade AoE × Godot (item 1):** subitens **a** (`2ede389`/`8bd9dae`), **b** (`4fe5a3e`), **c** (`6356686`) e **d** (`83b75ca`) fechados.

## 2. Próximos Passos e Pendências Abertas (decisão do usuário)
1. **Candidatos a lote:** `N2` (histórico × abertura), `P1` (painel defasado em edição estrutural em voo), `K2` (LOWs do Lote K em `tests/test_linear_hdr.c` e `PLANO_VFX.md:179`), `R1` (helper de harness em `test_fila_correcoes.js` / `test_fila_painel.js`).
2. **Pendências fora da spec (sem lote obrigatório):**
   - `strip` instável: 0 falhas em ~410 rodadas; S2 aguarda evidência (`.ai/sessions/2026-11-08-03-lote-s1-strip.md`).
   - `web/abertura.js:26` sobrevive ao mutante `if (minha === geracao) limparHistorico(); emAbertura = null;`; `M1-c` não isola refazer; `abrir()` superada chama `vfx_load_json` com `efeito` mais novo sem guarda de geração; `limparHistorico` zera globais de `edicao_viva.js`; `web/gradiente.js:84` decrementar `sel`.
   - `step_one` (`src/vfx_particles3d.c:236`) usa amostra mais próxima para `accelerate`/`damp`; `src/vfx_3d.c` com 470L (extração em 450L).
   - Backlog herdado: rastros das faíscas 3D sem teste; `trail3d` sem linearização; barra da timeline cortada em `end`; `graphify-out` desatualizado.

## 3. Regras e Verificação Rápida
- **Portão:** `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` + `python tools/check_rules.py`.
- **Roteamento Anti-Burn (`.ai/_rules/model-routing.md`):** `Inline-First` ($\le 2$ arq com spec fechada sem spawnar `@maker`), `@checker` estático em 1 turno Read-Only (sem rebuilds), teto de 1 reauditoria.
- **Nota JS:** `node --test tests/test_low_c.js` exige `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim Residue (2 lotes mais recentes)
<verbatim_residue>
- TX1 (commit `6356686`, Sonnet 5.5 high maker, Sonnet 5.5 xhigh checker-critical, 3 rodadas): [measured] `python tools/godot_ref/comparar_aoe.py <scratch>/m/godot <scratch>/tx1/nossa`: `c ImpactParticles q40: média nossa 7315.04 | média Godot 7310.83 (SE 3.42%) | razão 1.001 (aceita 1 ± 0.15) -> aprovado`; `c ImpactFlare q40: média nossa 1559.79 | média Godot 1804.21 (SE 2.58%) | razão 0.865 (aceita 1 ± 0.15) -> aprovado`. [reported] portão final: `100% tests passed out of 80` exit 0 (desktop), `100% tests passed out of 1` exit 0 (web), `check_rules` 0 violações. Hashes: `src/vfx_3d.c` 70929499b9b63f38c41b9bfb5887d565271861cef0d39d619457f63a5f658f79; `src/vfx_material3d.c` 1c341e0239f8943f1197cacb096a423632cc16beb780c22a10887a9e0eb6425d.
- Lote 1.d (commit `83b75ca`, Fable 5.2): [measured] 24 seeds (`100000k+7`, k=1..24): nossa `(84,15, 119,58, 156,23)`, Godot `(81,22, 116,66, 153,98)`, diferença `(2,94, 2,92, 2,25) <= 6`: aprovado. [measured] desktop exit 0 (80/80), web exit 0 (1/1), `check_rules` 0 violações, `python tests/test_comparar_aoe.py` OK (28 testes). Commit `b4014b9`: `test(sparks): guard imported streak geometry`.
</verbatim_residue>
