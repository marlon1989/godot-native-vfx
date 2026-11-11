---
workstream_id: fidelidade-godot
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-11
claim_policy: offer_not_claim
last_commit: 3825587
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fidelidade-godot" active_lote="projectile-10-12" terminal_state="completed" target_agent="coordinator">
Paridade do Projectile elevada para 10/12 medidas em [0,85, 1,15] (Projectile01 6/6 perfeito); ordem alfa Godot, seed fixa por camada e compactação de struct; portão 84/84 desktop, 1/1 web e check_rules 0. Detalhes na sessão do lote.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **Projectile Desempate & Seed Fixa** (`3825587`): 10/12 medidas em `[0,85, 1,15]`; Projectile01 6/6 perfeito; order_of alfa Godot, seed fixa por camada, sizeof empacotado 216.880B; desktop 84/84, web 1/1, check_rules 0. Evidência: `.ai/sessions/2026-11-11-03-lote-projectile-seed-desempate.md`.
- [x] [measured] **Projectile Parcial** (`2a01192`): 6/12 medidas em `[0,85, 1,15]`; cull back, turbulência Godot, esfera linear e billboard facing; desktop 83/83, web 1/1, check_rules 0. Evidência: `.ai/sessions/2026-11-11-02-lote-projectile-paridade-parcial.md`.
- [x] [measured] **N2** (`bf957f1`, ajuste `ac2b090`): fechamento enfileirado descarta edição viva de outro documento; geração superada preserva `emAbertura`; desfazer explícito recebe o documento anterior. Evidência: `.ai/sessions/2026-11-10-07-lote-n2-historico-abertura.md`.
- [x] [measured] **P1** (`267842c`): sliders e uniforms recusam eventos defasados por índice/camada; uniforms também conferem o shader capturado. Evidência: `.ai/sessions/2026-11-10-08-lote-p1-painel-defasado.md`.
- [x] [measured] **R1** (`d1fc964`): harness de fila extraído para `tests/harness_fila.js`; testes ficaram abaixo de 500 linhas. Evidência: `.ai/sessions/2026-11-10-09-lote-r1-harness-fila.md`.
- [x] [measured] **K2** (`e174ff8`, registro `89ec838`): LOWs redundantes removidos de `test_linear_hdr.c`; suíte linear mata os quatro mutantes; acumulação de Inf documentada. Evidência: `.ai/sessions/2026-11-10-10-lote-k2-lows-linear-hdr.md`.
- [x] [reported] Lotes anteriores, fidelidade AoE e S4 estão fechados; histórico completo em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximo alvo e pendências

1. Próximo candidato: fechar as 2 medidas restantes do Projectile02 (`Impact02` q3 [0,747] e `Muzzle02` q15 [0,787]).
2. Pendências sem lote obrigatório:
   - `strip`: 0 falhas em ~410 rodadas; S2 aguarda evidência.
   - `M1-c` não isola refazer; `abrir()` superada ainda chama `vfx_load_json` com efeito mais novo; `limparHistorico` zera globais de `edicao_viva.js`; `web/gradiente.js:84` decrementa `sel`.
   - `step_one` usa amostra mais próxima em `accelerate`/`damp`; `src/vfx_3d.c` tem 470 linhas.
   - `trail3d` sem linearização; barra da timeline cortada em `end`; `graphify-out` desatualizado.

## 3. Portão e regras

- Portão: `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` e `python tools/check_rules.py`.
- Anti-Burn: `Inline-First` para até 2 arquivos com spec fechada; checker estático em 1 turno; no máximo 1 reauditoria.
- `node --test tests/test_low_c.js` requer `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim residue

<verbatim_residue>
- Projectile 3825587: [measured] 10/12 em [0,85, 1,15], CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- Projectile parcial 2a01192: [measured] 6/12 em [0,85, 1,15], CMake desktop 83/83, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- K2: [measured] mutantes M1-M4 de `vfx_material3d.c` mortos pela suíte linear (M1/M3 só por `linear_color`), CMake desktop 82/82, web 1/1, `python tools/check_rules.py` 0 violações. Todos exit 0.
</verbatim_residue>
