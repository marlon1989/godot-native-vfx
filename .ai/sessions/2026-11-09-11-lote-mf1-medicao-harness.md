---
type: Session
title: "2026-11-09 — Lote MF1: harness de medição AoE × Godot e primeira medição (commit 4fe5a3e)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote MF1 em 4fe5a3e: harness comparar_aoe.py e dump_aoe.c; b fechado (0,997/1,010/0,992); c e d abertos (ImpactFlare q40 0,834, ImpactParticles q40 0,825, AoE01 cor q45 FALHA)."
summary: "Harness de medição AoE × Godot 4.7.2 versionado, sem src/. Checker BLOCK em três rodadas (teto atingido); testes extras da rodada 3 aplicados sem reauditoria por decisão do usuário; commit com o aval do usuário. Medição de 97 capturas: b aprovado; c com dois quadros FALHA e um não mensurável; d FALHA com cor nossa azulada contra Godot cinza. Recorte de cor do lado Godot não investigado."
keep_tokens: "4fe5a3e, MF1, comparar_aoe.py, dump_aoe.c, 21 testes, checker BLOCK rodadas 1-3, b 0,997/1,010/0,992, c ImpactFlare q40 0,834, ImpactParticles q40 0,825, d cor (91,127,164) vs (77,77,77)"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-10-oraculo-faiscas-revisao-5.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote MF1 (commit `4fe5a3e`)

## Estado registrado
- Commit `4fe5a3e`: `tools/godot_ref/comparar_aoe.py`, `tools/godot_ref/dump_aoe.c`, `tests/test_comparar_aoe.py` (21 testes), linha no `CMakeLists.txt` e tabela no `tests/fixtures/godot_ref/LEIAME.txt`. `src/` não alterado.
- Harness: aritmética exata (luma em milésimos, `Fraction`); critérios e tolerâncias fixados antes da medição.
- Checker: BLOCK nas rodadas 1, 2 e 3. Rodada 3 apontou 7 mutantes sobreviventes em garantias da spec. Os testes extras que o checker validou foram aplicados sem reauditoria, por decisão do usuário ("Sim, aplicar"). O commit saiu por pedido do usuário ("Sim, commitar"), não por APPROVE.
- Captura: 97 combinações (24 seeds × Cylinder, ImpactFlare, ImpactParticles, ShockwaveGround nos quadros da spec, mais AoE01 seed 1 q45). Godot em `sprites/demo` com os três arquivos copiados e removidos depois; `git status sprites/demo` limpo.
- Medição [measured]: b Cylinder q27/q28/q29 0,997/1,010/0,992, aprovado. c ImpactFlare q35 0,870 aprovado, q40 0,834 FALHA, q45 não mensurável; ImpactParticles q35 0,937 e q45 0,956 aprovados, q40 0,825 FALHA; ShockwaveGround q35/q40/q45 0,879/0,979/0,988 aprovados. d AoE01 seed 1 q45 cor nossa (91,127,164) contra Godot (77,77,77), FALHA.
- Não investigado: se o recorte de cor do lado Godot em d mede o que deveria. Nossa área do Cylinder é constante entre as seeds, então o SE do nosso lado é zero.
- Portão final: desktop exit 0 (79/79), web exit 0 (1/1), check_rules 0 violações.
