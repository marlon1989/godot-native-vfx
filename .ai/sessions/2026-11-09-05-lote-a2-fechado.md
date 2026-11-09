---
type: Session
title: "2026-11-09 — Lote A2 fechado: baseline regravada, testes de cobertura, checker APPROVE"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "A2 fechado em 8bd9dae: baseline regravada com aprovação; checker APPROVE rodada 2; q37 0,40 dispensado pelo usuário; portão 78/78 e 1/1."
summary: "Sucede 2026-11-09-04. Commit 2adbbb5 arquivou a sessão do A2. Com aprovação do usuário, baseline_srgb regravada (7 de 13 linhas: 6 prefabs e import_Scenes_VFX_Sparks, todas com particles3d). Checker-critical rodada 1: BLOCK por lacunas de teste (rampa G/B/A, scale_y/z, meio texel só em t = 0,5). Corrigido com tests/test_curvas3d_idade.c. Rodada 2: APPROVE, só LOWs. Usuário dispensou o critério q37 (0,40) no chat, registrado em task.md. Commit 8bd9dae. Portão desktop 78/78 e web 1/1 com exit 0; check_rules 0."
keep_tokens: "8bd9dae, 2adbbb5, 4fee098, A2, look(), curve_lerp, meio texel, baseline_srgb, test_curvas3d_idade, q37 0,40, dispensa do usuário, step_one, 78/78, 1/1, check_rules 0 violações"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-04-lote-a2-curvas-interpoladas.md, .ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote A2 fechado

## Estado final (`8bd9dae`)
- [measured] Portão desktop exit 0, 78/78; web exit 0, 1/1; `python tools/check_rules.py` 0 violações, 0 exceções usadas.
- [measured] Mutantes contra `test_curvas3d_idade` rodando sozinho: rampa G, B e A sem interpolação morrem; `scale_y` e `scale_z` lendo a curva errada morrem; sem o meio texel morre.
- Baseline `tests/fixtures/6h/baseline_srgb.txt`: 7 linhas mudaram (6 prefabs e `import_Scenes_VFX_Sparks`). Demais linhas idênticas. Regravação com aprovação do usuário.
- Checker-critical: rodada 1 BLOCK (lacunas de teste); rodada 2 APPROVE, só LOWs.
- Dispensa do critério MAD ≤ 0,3 para o q37 (medido 0,40) dada pelo usuário no chat. O checker não a concedeu.

## Pendências (LOW, sem correção)
- `step_one` (`src/vfx_particles3d.c:236`) segue a amostra mais próxima para forças, sem teste. Decidir se é intencional.
- Caso `x` ≥ 63 sem teste (`src/vfx_particles3d.c:116,128`).
- [not verified] divisor 255 e atraso de 0,5 texel contra o Godot 4.7.2 (só consistência interna).
