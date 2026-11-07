---
type: Rule
title: "Regra #1 — Texto no git e runtime único e determinístico"
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["**/*"]
enforced_by: none
abstract: "Tudo que a ferramenta grava é texto no git (vfx/*.json, shaders/*.fs); o mesmo vfx.c roda na web e no desktop; a mesma seed gera a mesma saída."
summary: "Fonte da verdade são arquivos de texto versionados. O runtime em C é um só para web (wasm) e jogo nativo, sem conversão. Todo efeito tem seed e a pré-visualização roda a 60 frames fixos, para a tira de PNG ser comparável entre versões."
evidence_count: 4
supporting_sessions: [2026-11-02-01, 2026-11-04-01, 2026-11-04-04, 2026-11-07-01]
generated:
  by: human:architect
  at: 2026-11-02T00:00:00Z
valid_from: 2026-11-02T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: []
cited_by:
  - decisions/0001-stack-architecture.md
---

# Regra #1 — Texto no git e runtime único e determinístico

<domain_invariant>
Tudo o que a ferramenta grava são arquivos de texto no git (`vfx/*.json`, `shaders/*.fs`, `sprites/`). O runtime `vfx.c` é um só, compilado para wasm e para desktop, sem fork de lógica por plataforma (só o cabeçalho GLSL muda). Todo efeito tem `seed` e a simulação roda a fps fixo: a mesma seed deve gerar a mesma tira de PNG.
</domain_invariant>

## Critério de Bloqueio para o `@checker` (Claude Sonnet 5.5)
Qualquer diff que grave estado fora de arquivos de texto, bifurque a lógica do runtime por plataforma ou use aleatoriedade sem seed deve ser rejeitado com `BLOCK (HIGH)`, mesmo que os testes passem.
