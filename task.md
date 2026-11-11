---
workstream_id: costuras-maquinas-estado
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-11
claim_policy: offer_not_claim
last_commit: 89ec838
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" active_lote="none" terminal_state="completed" target_agent="next-maker">
Workstream concluída até K2; nenhum lote novo foi iniciado por este `/compact`.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **N2** (`bf957f1`, ajuste `ac2b090`): fechamento enfileirado descarta edição viva de outro documento; geração superada preserva `emAbertura`; desfazer explícito recebe o documento anterior. Evidência: `.ai/sessions/2026-11-10-07-lote-n2-historico-abertura.md`.
- [x] [measured] **P1** (`267842c`): sliders e uniforms recusam eventos defasados por índice/camada; uniforms também conferem o shader capturado. Evidência: `.ai/sessions/2026-11-10-08-lote-p1-painel-defasado.md`.
- [x] [measured] **R1** (`d1fc964`): harness de fila extraído para `tests/harness_fila.js`; testes ficaram abaixo de 500 linhas. Evidência: `.ai/sessions/2026-11-10-09-lote-r1-harness-fila.md`.
- [x] [measured] **K2** (`e174ff8`, registro `89ec838`): LOWs redundantes removidos de `test_linear_hdr.c`; suíte linear mata os quatro mutantes; acumulação de Inf documentada. Evidência: `.ai/sessions/2026-11-10-10-lote-k2-lows-linear-hdr.md`.
- [x] [reported] Lotes anteriores, fidelidade AoE e S4 estão fechados; histórico completo em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximo alvo e pendências

1. Próximo candidato: corrigir a paridade runtime × Godot do Projectile, hoje fora da faixa em 8/12 medidas do S4.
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
- K2: [measured] mutantes M1-M4 de `vfx_material3d.c` mortos pela suíte linear (M1/M3 só por `linear_color`), CMake desktop 82/82, web 1/1, `python tools/check_rules.py` 0 violações. Todos exit 0.
- R1: [measured] `node --test` fila_painel + fila_correcoes 45/45, CMake desktop 82/82, web 1/1, `python tools/check_rules.py` 0 violações. Todos exit 0.
</verbatim_residue>
