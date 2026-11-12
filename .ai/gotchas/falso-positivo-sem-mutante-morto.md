---
type: Gotcha
title: "Falso positivo em testes que passam de primeira sem mutante morto isolado"
tier: semantic
applies_to: ["tests/**/*.js", "tests/**/*.c", "tests/**/*.py"]
paths: ["tests/test_abertura.js", "tests/test_gestos.js", "tests/test_particles3d.c"]
enforced_by: none
abstract: "Teste de regressão que passa de primeira sem comprovar a morte de um mutante cirúrgico pode conter asserção tautológica ou caso não exercitado."
summary: "Modelos de raciocínio profundo geram testes elegantes que passam com a produção quebrada. O teste só vale quando reverter 1 a 3 linhas de produção quebra o teste rodando sozinho."
evidence_count: 9
supporting_sessions: [2026-11-11-05, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08]
valid_from: 2026-11-11T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: [_rules/test-policy.md]
cited_by: [decisions/0003-triunvirato-automacao-headless-e-failover.md, gotchas/sincronia-multi-camada-listas-manuais.md]
---

# Falso positivo em testes que passam de primeira sem mutante morto isolado

## A forma
Quando um agente implementa um teste e ele passa na primeira tentativa junto com o código de produção, existe um risco substancial de falso positivo:
1. O teste testa apenas o caminho feliz com uma única entidade (ex: 1 parada de gradiente, 1 chamada em voo), onde o valor anterior e o novo coincidem por acaso.
2. A asserção é tautológica ou o mock retorna o valor esperado sem invocar a lógica sob teste.

## Evidência Empírica
- Em `web/gradiente.js`, o teste de exclusão de parada anterior só falha legitimamente quando o gradiente possui 4 paradas e a parada removida antecede a selecionada (`ed.sel`). Com 2 paradas, o decremento e o clamp colapsam no mesmo valor.
- Em `web/app.js`, a guarda de geração em `aplicar` só se prova quando o mutante de remoção da guarda faz os testes `e3` e `P-a` quebrarem.
- Em `tests/test_comparar_sparks.py` (2026-11-11-08), um único teste cobria seed ausente e seed duplicada e passava pela causa errada; o checker bloqueou e a guarda `key in data` só ficou provada com `test_missing_seed_fails` e `test_duplicate_seed_fails` separados.
- Nos seis lotes de 2026-11-11-08 a 2026-11-12-08, todo teste novo fechou com mutante morto rodando sozinho (5, 2, 2, 2, 17 e 3 mutantes). A sessão 2026-11-12-01 não registra mutante e não conta como evidência.

## Como verificar
1. **Regra do Mutante Obrigatório:** Reverter ou desativar cirurgicamente a correção (1 a 3 linhas em `src/` ou `web/`).
2. Executar o teste novo **sozinho** no terminal.
3. Se o teste continuar verde com o código defeituoso, ele é **falso positivo** e deve ser rejeitado imediatamente.
