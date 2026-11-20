---
name: delete-comment
description: Remove comentários legados em lotes seguros seguindo a catraca no-comments de tools/check_rules.py, promovendo decisões para .ai/decisions/ e registrando desculpas em .ai/tasks/issues-desculpas.md.
---

# `/delete-comment` — Saneamento Gradual de Comentários

Use esta skill para limpar comentários de um lote de arquivos pendentes em `.vfx-comment-baseline.json` (ou de caminhos indicados pelo usuário) sem quebrar sintaxe, diretivas de runtime nem perder contexto arquitetural.

## Fluxo Obrigatório

### 1. Selecionar o Lote
- Se o usuário informou caminhos, pasta ou glob, trabalhe exclusivamente sobre esses arquivos.
- Caso contrário, leia `.vfx-comment-baseline.json` na raiz do repositório e escolha um lote coeso por subsistema (ex.: um grupo de arquivos em `src/`, `web/`, `server/`, `shaders/` ou `tests/`), priorizando arquivos com menor saldo ou agrupados por responsabilidade.

### 2. Ler e Classificar Cada Comentário
- Inspecione **todos** os comentários fora de literais de string (C `"..."`/`'...'`, Python `STRING`/docstrings, JS `"..."`/`'...'`/`` `...` `` e regex `/.../`).
- **Nunca** altere conteúdo dentro de strings literais (atenção redobrada em `src/vfx_glow_src.c`, `src/vfx_material3d.c` e `src/vfx_shader.c`, que contêm GLSL dentro de strings C) nem dentro de regexes JS (`/.../`).
- Classifique cada comentário em exatamente uma categoria:
  1. **Tautologia:** repete o que o código já diz diretamente.
  2. **Desatualizado:** cita fase, implementação antiga ou símbolo inexistente.
  3. **Desculpa:** justifica gambiarra, contorno temporário, limitação improvisada ou débito técnico.
  4. **Registro de Decisão:** registra invariante, contrato entre módulos ou decisão arquitetural não óbvia.

### 3. Preservar Conhecimento Antes de Apagar
- **Desculpas:** registre cada item em `.ai/tasks/issues-desculpas.md` (crie o arquivo se não existir) contendo `arquivo`, `linha_original`, `comentario_original`, `improviso` e `correcao_sugerida`.
- **Registros de Decisão:** promova para ADRs numerados em `.ai/decisions/NNNN-<slug>.md` (seguindo o formato de `.ai/decisions/0001-stack-architecture.md`) ou consolide em ADR existente do mesmo subsistema, e atualize o ponteiro L0 em `.ai/index.md` sob `## Decisões`.

### 4. Deletar Comentários Preservando a Allowlist
- Apague comentários (`// ...`, `/* ... */`, `# ...`), preservando **apenas** o que é permitido por `tools/check_rules.py`:
  - **`.fs` e `.vs`:** `// @range <min> <max>` e `// @color` **somente** quando a parte anterior da mesma linha começa com `uniform `.
  - **`.py`:** docstrings (`STRING`), shebang `#!` apenas na linha 1 coluna 0 (`(1, 0)`) e `# noqa` (`^#\s*noqa\b`).
  - **`.c`, `.h`, `.js`:** nenhuma diretiva permitida.
- Ao remover comentários inline (`x = 1; // obs` → `x = 1;`), elimine espaços/tabs no fim da linha (trailing whitespace), evite linhas em branco consecutivas duplicadas, preserve o padrão de fim de linha (CRLF/LF) e respeite `.ai/_rules/coding-standards.md` (funções `<= 30` linhas, `<= 4` parâmetros, arquivos `<= 500` linhas).
- Em arquivos `.js`, valide sintaxe com `node --check <arquivo>`.

### 5. Quitação 1-para-1 de `issues-desculpas.md`
- Em cada lote `/delete-comment`, selecione e corrija via TDD (Red → Green → mutante morto isolado) pelo menos **1** item aberto em `.ai/tasks/issues-desculpas.md` seguindo a prioridade **`alta` → `média` → `baixa`** (salvo quando não restar nenhum item aberto ou o usuário restringir explicitamente o lote apenas à remoção de comentários).
- Marque o item como `resolvida` em `.ai/tasks/issues-desculpas.md` (com data, arquivos alterados e teste cobrindo) e atualize a contagem L0 em `.ai/index.md`.

### 6. Atualizar Catraca e Rodar o Portão
Execute na raiz do repositório, em ordem:
1. `python tools/check_rules.py --update-comment-baseline` (falha se qualquer arquivo aumentou; reduz tetos e remove entradas zeradas).
2. `python tools/check_rules.py` (confirma `0 violações, 0 exceções usadas` e nenhum teto folgado).
3. `python tests/test_git_check.py` (confirma zero trailing whitespace e árvore limpa).
4. `cmake --workflow --preset desktop && cmake --workflow --preset web` (portão completo desktop + web sem skips).

### 7. Relatório Final
Informe ao usuário:
- Arquivos editados e contagem por categoria (`Tautologia`, `Desatualizado`, `Desculpa`, `Registro de Decisão`).
- Total de linhas removidas.
- Entradas adicionadas em `.ai/tasks/issues-desculpas.md`, item quitado na regra 1-para-1 (com evidência Red → Green → mutante) e ADRs criados/atualizados em `.ai/decisions/` + `.ai/index.md`.
- Saldo restante em `.vfx-comment-baseline.json` (quantidade de arquivos e soma de comentários pendentes) e saldo aberto em `.ai/tasks/issues-desculpas.md`.
