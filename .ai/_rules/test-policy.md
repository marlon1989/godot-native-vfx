---
type: Rule
title: Política de Testes e Portão de Saída
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["tests/**/*"]
enforced_by: test-gate
abstract: "TDD Red-Green-Refactor, testes determinísticos sem falso positivo e portão verde (exit 0) antes de qualquer entrega."
summary: "Portão fixado na Fase 0: workflows CMake desktop (build + ctest) e web (build wasm). Testes saltam com código 77 sem contexto OpenGL; nunca return silencioso."
evidence_count: 1
generated:
  by: human:architect
  at: 2026-11-02T00:00:00Z
valid_from: 2026-11-02T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - _rules/coding-standards.md
cited_by: []
---

# Política de Testes e Portão de Saída

<verification_gate>
Comando oficial de saída verde (`exit 0`), na raiz do repositório:
`cmake --workflow --preset desktop && cmake --workflow --preset web`
O preset `desktop` compila com o GCC do w64devkit e roda o ctest; o `web` compila com o emsdk de `C:/raylib/emsdk` (WebGL2). A validação no navegador (sprite visível, contexto WebGL 2.0) fica fora do ctest e é feita pelo preview `vfx-web`.
</verification_gate>

<anti_false_positive_rules>
1. **Red-Green-Refactor:** o teste com a falha esperada existe antes do código de produção.
2. **Sem early-return silencioso:** ausência de recurso (GPU, janela) exige skip explícito (código 77, `SKIP_RETURN_CODE` no ctest), nunca retorno que faz o teste passar.
3. **Sem oráculo circular:** o esperado nunca é calculado pela função sob teste.
4. **Sem afrouxar tolerância:** corrija a causa raiz; não aumente margens para forçar o verde.
5. **Determinismo:** a mesma seed deve gerar bytes idênticos na tira de PNG.
</anti_false_positive_rules>
