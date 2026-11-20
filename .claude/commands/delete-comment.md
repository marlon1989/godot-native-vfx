---
description: Remove comentários legados de um lote de arquivos conforme a catraca no-comments, preservando diretivas permitidas e promovendo decisões/desculpas para .ai/.
argument-hint: "[caminho ou vazio para puxar lote de .vfx-comment-baseline.json]"
---

# `/delete-comment` — Remoção Gradual de Comentários

Execute o fluxo completo abaixo sobre `$ARGUMENTS` (ou, se vazio, selecione um lote de arquivos pendentes em `.vfx-comment-baseline.json`).

## Passo 1 — Selecionar Lote
- Se `$ARGUMENTS` especificar arquivo(s) ou pasta(s), use exatamente esse escopo.
- Caso contrário, leia `.vfx-comment-baseline.json` e escolha um lote coeso por subsistema (`src/`, `web/`, `server/`, `shaders/` ou `tests/`).

## Passo 2 — Categorizar Todos os Comentários
- Leia cada comentário fora de strings literais (C `"..."`/`'...'`, Python `STRING`/docstrings, JS `"..."`/`'...'`/`` `...` `` e regex `/.../`).
- **Crítico:** não edite conteúdo dentro de strings literais (ex.: shaders GLSL em `src/vfx_glow_src.c`, `src/vfx_material3d.c`, `src/vfx_shader.c`) nem literais regex em JS (`/.../`).
- Classifique todo comentário em:
  1. `Tautologia` — repete o código literalmente.
  2. `Desatualizado` — referencia fase, bug ou código antigo.
  3. `Desculpa` — racionaliza gambiarra, contorno ou débito técnico.
  4. `Registro de Decisão` — documenta invariante, contrato ou decisão arquitetural.

## Passo 3 — Registrar Desculpas e Promover Decisões
- **`Desculpa`:** adicione entrada em `.ai/tasks/issues-desculpas.md` (crie o arquivo se necessário) com `arquivo`, `linha_original`, `comentario_original`, `improviso` e `correcao_sugerida`.
- **`Registro de Decisão`:** crie/atualize ADR em `.ai/decisions/NNNN-<slug>.md` (seguindo `.ai/decisions/0001-stack-architecture.md`) e aponte em `.ai/index.md` na seção `## Decisões`.

## Passo 4 — Deletar Comentários e Preservar Allowlist
- Remova os comentários preservando **apenas** a allowlist de `tools/check_rules.py`:
  - `.fs` / `.vs`: `// @range <min> <max>` e `// @color` somente em linhas que começam com `uniform `.
  - `.py`: docstrings (`STRING`), shebang `#!` somente na linha 1 coluna 0 (`(1, 0)`) e `# noqa` (`^#\s*noqa\b`).
- Ao remover comentários inline, apague trailing whitespace antes do fim de linha, evite linhas em branco duplicadas, preserve CRLF/LF originais e mantenha funções `<= 30L`, `<= 4` parâmetros e arquivos `<= 500L`.
- Para arquivos `.js`, rode `node --check <arquivo>`.

## Passo 5 — Quitação 1-para-1 de `issues-desculpas.md`
- Em cada lote `/delete-comment`, selecione e corrija via TDD (Red → Green → mutante morto isolado) pelo menos **1** item aberto em `.ai/tasks/issues-desculpas.md` na ordem **`alta` → `média` → `baixa`** (exceto se todos os itens já estiverem resolvidos ou se `$ARGUMENTS`/o usuário restringir o lote exclusivamente à remoção de comentários).
- Atualize o status do item para `resolvida` em `.ai/tasks/issues-desculpas.md` (registrando data, arquivos e teste) e atualize o contador L0 em `.ai/index.md`.

## Passo 6 — Atualizar Catraca e Validar Portão
Execute na raiz do repositório:
```sh
python tools/check_rules.py --update-comment-baseline
python tools/check_rules.py
python tests/test_git_check.py
cmake --workflow --preset desktop && cmake --workflow --preset web
```

## Passo 7 — Reportar Resultado
Apresente:
- Contagem por categoria (`Tautologia`, `Desatualizado`, `Desculpa`, `Registro de Decisão`).
- Total de linhas removidas nos arquivos editados.
- Links para `.ai/tasks/issues-desculpas.md` (incluindo o item quitado na regra 1-para-1 e prova Red → Green → mutante), ADRs criados/atualizados e `.ai/index.md`.
- Saldo restante em `.vfx-comment-baseline.json` (arquivos e total de comentários restantes) e itens abertos em `.ai/tasks/issues-desculpas.md`.
