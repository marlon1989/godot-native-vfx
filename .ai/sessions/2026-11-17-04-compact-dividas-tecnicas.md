---
date: 2026-11-17
route: memoria
role: memory_compactor
consolidated_by: agent
model: GPT-6 (Codex)
from_agent: compact (Codex)
workstream_id: dividas-tecnicas-v020
terminal_state: completed
last_commit: fd1c93a
abstract: "DT-1 a DT-4 fechados em fd1c93a com cobertura de trail3d linear, DICAS 3D, limpeza WebGL2 e atualização da documentação."
summary: "Evidências de RED, mutantes, checkers e sonda D3D11. O portão histórico de DT-2 + DT-3 passou com 94/94 no desktop e 2/2 na web."
keep_tokens: ["33bfaf0", "e73c44f", "236acc4", "fd1c93a", "VFX_INTERNAL_SLOTS", "__vfx_trail_lin", "DICAS_3D", "dicaDoCampo", "TIPOS_DE_CAMADA", "blendCleanup", "VFX_LIMIT"]
redaction_gate: clean [measured]
---

# Compact — Dívidas técnicas DT-1 a DT-4

## Proveniência

[measured] Checkout inicialmente limpo em `master`. `git log -4 --oneline` confirmou `fd1c93a`, `236acc4`, `e73c44f` e `33bfaf0`, nessa ordem. `git show --stat` confirmou os arquivos de cada commit. As medições de testes, checkers e sonda foram fornecidas pelo usuário.

## DT-1 — Cobertura dos sete shaders internos

[measured, git] `33bfaf0` alterou `tests/test_draw_trail3d.c`. `test_internal_slots` verifica `vfx_last_error()[0] == '\0'` após o glow, carrega `trail3d` linear, confere `__vfx_trail_lin` junto aos outros seis shaders e verifica o erro novamente. O teste roda primeiro em `test_all()` e pode ser chamado com `--internal-slots` em `main()`.

[measured, fornecido] O mutante em `src/vfx_shader.c` que baixou `VFX_INTERNAL_SLOTS` de 7 para 6 deu `FAIL sete shaders internos carregados` (`exit 1`). Após a reversão, `test_draw_trail3d --internal-slots` e `test_draw_trail3d` passaram. `check_rules` registrou 0 violações.

[measured, fornecido] Checker GPT-6.2 Astra (high) retornou BLOCK com achado Medium em `test_draw_trail3d.c:292`. Correção inline seguida de APPROVE na reauditoria (3.629 tokens). O portão final registrou desktop `94/94 PASS` (320.68s), web `2/2 PASS` (2.50s) e `test_git_check` com 2 testes OK (0.833s).

## DT-2 — Unidades 3D e contratos do painel e da timeline

[measured, git] `e73c44f` adicionou `DICAS_3D` em `web/painel.js` com `speed` como “velocidade em m/s” e `radial_accel` como “aceleração radial em m/s² (afasta/atrai)”. `parametro()` e `faixa()` usam `dicaDoCampo(tipo, base)`.

[measured, fornecido] Em `tests/test_exports.py`, `test_schema_tem_dica_no_painel` compara caminhos de `SCHEMA` de `src/vfx_params.c` com `DICAS` de `web/painel.js`. `test_timeline_cobre_tipos_do_parser` compara tipos de `src/vfx_json.c` com `TIPOS_DE_CAMADA` de `web/timeline.js`. O teste de `dicaDoCampo()` em `tests/test_palco_tira.js` cobre `particles`, `particles3d` (`speed` e `radial_accel`) e `trail3d`.

[measured, fornecido] `node --test tests/test_palco_tira.js` antes da implementação deu `TypeError: h.ctx.dicaDoCampo is not a function`. Nos mutantes isolados de `test_exports.py`, retirar `length:` de `DICAS` deu `FAIL ['length'] != []` e retirar `"trail3d"` de `TIPOS_DE_CAMADA` deu `FAIL ['trail3d'] != []`, ambos com `exit 1`.

[measured, fornecido] Checker GPT-6.2 Astra (high) retornou APPROVE (8.560 tokens). O achado Low levou à asserção de `radial_accel` em `DICAS_3D` no teste JS.

## DT-3 — Liberação de recursos da sonda WebGL2

[measured, git] Em `tools/probe_linear_blend.js`, `236acc4` adicionou `deleteShader` após o link em `blendProgram` e passou a liberar programas, FBOs e texturas com `blendCleanup(ctx)` no `finally` de `probeLinearBlend`. O lote foi executado inline.

[measured, fornecido] A sonda real com `python tools/probe_linear_blend.py --use-angle=d3d11 --ignore-gpu-blocklist` retornou `exit 0` e valores de encode `[89,124,170,255]`, `[123,255,160,191]` e `[149,255,149,255]`.

[measured, fornecido] O portão final de DT-2 + DT-3 registrou desktop `94/94 PASS` (296.40s) e web `2/2 PASS` (2.48s). `node --test tests/test_palco_tira.js` passou 5/5 e `python tests/test_exports.py` passou 8/8. `check_rules` registrou 0 violações e `test_git_check` deu 2 OK (0.780s).

## DT-4 — Atualização de pendências documentadas

[measured, fornecido] `fd1c93a` marcou quatro itens históricos da Fase 0 em `PLANO_VFX.md`, registrou o fechamento das lacunas com referências em `.ai/gotchas/sincronia-multi-camada-listas-manuais.md` e atualizou `.ai/concepts/historico-e-decisoes.md` com a validação de `start + life > VFX_LIMIT` em `src/vfx_json_layer.c`.

[measured, fornecido] `check_rules` registrou 0 violações e `test_git_check` 2 OK (0.674s).

## Handoff

Workstream `dividas-tecnicas-v020` encerrado com `active_lote: null`, `terminal_state: completed` e `last_commit: fd1c93a`. DT-1 e DT-2 resolvem as duas ofertas do compact anterior.

<verbatim_residue>
- `236acc4`
- `fd1c93a`
- `python tools/probe_linear_blend.py --use-angle=d3d11 --ignore-gpu-blocklist`
- `cmake --workflow --preset desktop && cmake --workflow --preset web` (portão histórico DT-2 + DT-3)
- `python tools/check_rules.py` e `python tests/test_git_check.py` (DT-4)
</verbatim_residue>
