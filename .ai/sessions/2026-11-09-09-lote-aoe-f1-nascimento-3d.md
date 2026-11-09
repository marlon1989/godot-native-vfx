---
type: Session
title: "2026-11-09 — Lote AoE-F1: nascimento das particles3d como no Godot 4.7.2 (arquivada do commit)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote AoE-F1 em 1e4603b: nascimento das particles3d com fractional_delta e regra F1b do one_shot; faíscas q4-q18 -> 1,00-1,05."
summary: "Arquivada a partir da mensagem do commit, sem sessão própria na época. F1a: partícula i aparece no quadro ceil(t_i) com idade ceil(t_i) - t_i (fractional_delta do Godot). F1b: one_shot não emite as de 0 < t_i >= life - 1, regra inferida de medição (mecanismo do Godot não lido no fonte). Faíscas: crescimento q4-q18 0,92-0,98 -> 1,00-1,05; cauda q38-q44 1,4-2,4 -> 0,97-1,05. baseline_srgb regravado em 3 linhas, aprovado pelo usuário. checker-critical APPROVE rodada 2 (BLOCK na 1)."
keep_tokens: "1e4603b, AoE-F1, F1a, F1b, fractional_delta, one_shot, faíscas, q38-q44, baseline_srgb 3 linhas, checker-critical APPROVE rodada 2"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md, .ai/sessions/2026-11-09-10-oraculo-faiscas-revisao-5.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote AoE-F1 (arquivada do commit `1e4603b`)

## Estado registrado
- Commit `1e4603b` (runtime): nascimento das particles3d como no Godot 4.7.2.
- F1a: partícula `i` (`t_i = i/amount * life * (1 - explosiveness)`) aparece no quadro `ceil(t_i)` com idade `ceil(t_i) - t_i`; vida sorteada menor que essa idade não entra no pool.
- F1b: one_shot não emite as de `0 < t_i >= life - 1`. Regra inferida de medição; o mecanismo do Godot não foi lido no fonte.
- Harness de rascunho, 24 seeds contra o Godot 4.7.2: cauda e crescimento das faíscas dentro de 0,97-1,05. Cilindro já batia; sobrou o quadro 0 da captura (tratado na revisão 5).
- `test_godot_faiscas`: q25 0,935, q33 0,920 (era 1,100). Oráculo à mão em `test_nascimento3d` (7 casos).
- `baseline_srgb` regravado em 3 linhas (AoE01, AoE02, Sparks), aprovado pelo usuário.
- Checker-critical: BLOCK rodada 1 (mutantes vivos); APPROVE rodada 2.
- [not verified nesta arquivação] Números vêm da mensagem do commit; não re-medidos aqui.
