---
type: Session
consolidated_by: agent
model: claude-haiku-5-5
date: 2026-11-07
workstream: costuras-maquinas-estado
abstract: "Lote G0 em f461840: máquina geracaoShaders extraída de app.js para web/carga_shaders.js; C1 com 5 testes de caracterização; checker APPROVE rodada 1; portão 69/69 e 1/1."
summary: "Inventário de 7 máquinas de app.js feito lendo o arquivo (graphify só achou funções). G0 = MS: C1 tests/test_maquina_shaders.js (MS T1-T5, harness carrega web/*.js na ordem do shell.html), RED por mutante em cada T; C2 extração idêntica; harnesses de test_low_c e test_fila_painel só ganharam o arquivo na lista (opção a do usuário). Checker Sonnet high APPROVE na rodada 1."
keep_tokens: 900
---

# Sessão 2026-11-07-10 — Lote G0 (máquina de shaders)

## Ocorrido
- Pergunta pendente respondida: G0 vira o próximo lote, uma máquina por lote (usuário).
- graphify `explain`/`query`/`--dfs` só devolveu funções e ruído de outros arquivos; o inventário (7 máquinas: MS, MA, MV, MF, MH, MP, MT) foi feito lendo `web/app.js` inteiro e está no `task.md`.
- Spec do G0 aprovada com a opção (a): em C2 a única mudança de teste permitida é acrescentar `"carga_shaders.js"` às listas de `tests/test_low_c.js:119` e `tests/test_fila_painel.js:30`.

## Execução
- C1 — rota `oraculo`, maker Opus high: `tests/test_maquina_shaders.js` (130 L), MS T1–T5. [reported] RED por mutante em cada T (ex.: T1 sem dedup `vistos`; T2 sem a guarda pós-fetch; T5 throw antes da guarda), revertidos com `git diff --quiet -- web/app.js` exit 0. Travou também que a superada e a resposta não-ok não leem o corpo.
- C2 — rota `refator`, maker Haiku high: `shaderDaCamada`, `carregarShaders` e `var geracaoShaders` → `web/carga_shaders.js`; `<script src="carga_shaders.js">` antes de `app.js` no `shell.html`. Cópia de web/ e registro de testes no CMake são por glob: nada a mudar.
- Checker Sonnet high, rodada 1: APPROVE. [reported] diff vazio entre `HEAD:web/app.js` :39-61 e `carga_shaders.js` :6-28; 12 mutantes próprios, 10 vermelhos e 2 equivalentes (`screen`/`particles3d` sem exigir shader: `!nome` filtra). LOW: `carga_shaders.js` :1-4 com CRLF no working copy (índice normaliza para LF); comentário de `app.js:7`.
- Roteamento: C1 Opus high, C2 Haiku high, checker Sonnet high; 1 rodada até APPROVE.

## Evidência
- [measured] orquestrador após a extração: desktop "100% tests passed out of 69" exit 0; web "100% tests passed out of 1" exit 0; check_rules "0 violações, 0 exceções usadas"; sha256 do C1 `300430cc6ec7e6db271fc4a96bbd347533742a5d2e6d0bdd825dd2e160cf82f0` igual ao registrado antes do C2.
- Commit `f461840`.

## Próximo
- G0b = MV (edição viva) no mesmo molde; reconferir as linhas do inventário (as ≥ 39 caíram 24).
