# Lote 2 — Auditoria `vacuously true` em `tests/` e Exposição de `graceful degradation` na UI

*   **Author:** Marlon Gabriel / Coordinator
*   **Status:** Reviewed (EGM Consolidated Report — Blockers & Majors Resolved)
*   **Date:** 2026-12-03

--------------------------------------------------------------------------------

## Overview

Este documento especifica o Lote 2 das pendências técnicas do `godot-vfx`:

1. **Expor `graceful degradation` na UI pós-renderização (`web/abertura.js`, `web/app.js`, `web/painel.js`, `web/app_entrada.js`):** o runtime C (`src/vfx.c`, `src/vfx_screen.c`, `src/vfx_glow.c`) já propaga `vfx_screen_warning()` e `vfx_glow_warning()` via `vfx_last_error()`, mas a UI web só lê `erroDoRuntime()` em `aplicar(true)` / `recusouRuntime()` / `aoMudarEmDisco()` — antes de `vfx_post_draw()` rodar na GPU e detectar que o FBO half-float `R16G16B16A16` é incompleto. O Lote 2 unifica a exibição de avisos do runtime em `exibirErroRuntime(msg)` (em `web/abertura.js`) e sincroniza no laço de quadros (`acompanharQuadro()`), preservando erros HTTP/JS ativos e respeitando o fechamento pelo usuário (`#fecharErro`).
2. **Auditoria e endurecimento contra asserções `vacuously true` em `tests/`:** varredura focada em `tests/` para eliminar `.every()`/`all()` sem verificação de tamanho, laços `forEach`/`for` sobre coleções dinâmicas sem assert de cardinalidade mínima e retornos precoces silenciosos antes de asserções.

## Contexto de Arquitetura e Símbolos

- **Ordem global de scripts (`web/shell.html`):** `abertura.js` → `app.js` → `app_entrada.js` → `painel.js` compartilham o escopo global. Por isso `web/abertura.js` (~120 linhas) é o ponto natural para helpers compartilhados de estado sem inflar `web/app.js` (já com 461/500 linhas).
- **Precedência de `vfx_last_error()` (`src/vfx.c:156-162`):** `last_error` (parse/`set_param`/`set_uniform`) > `vfx_shader_error` (compilação/uniform de shader) > `vfx_screen_warning` (`pp_degraded`) > `vfx_glow_warning` (`glow_degraded`). Quando há erro de parâmetro/shader, ele mascara temporariamente o aviso de degradação até ser corrigido; e `pp_degraded` mascara `glow_degraded`.
- **`documento`, `ultimoErro` e `mostrar(msg)` (`web/abertura.js`, `web/app.js`):** `documento` é um contador inteiro incrementado a cada `abrir()`, `novo()` ou `importarGodot()` (não muda em edições ou undo/redo). `mostrar(msg)` grava `ultimoErro = msg || ""`, atualiza `#erroTexto` e alterna visibilidade de `#erro`.

## The Problem

1. **Degradação silenciosa e dessincronizada na UI web:** `ensure_pingpong()` (`src/vfx_screen.c`) e `vfx_glow_apply()` (`src/vfx_glow.c`) só rodam dentro de `vfx_post_draw()` no laço `frame()` (`src/main.c`). No momento em que `aplicar(true)` chama `vfx_load_json`, `pp_degraded` ainda não refletiu o novo efeito: um efeito novo degradado não exibe o aviso pós-render, e trocar de um efeito degradado para um efeito 2D/sRGB pode ler `pp_degraded` obsoleto antes do próximo `vfx_post_draw()`. Além disso, `aplicar(false)` (`editarSemRemontar`/`editarLeve`) chama `mostrar("")`, apagando avisos ativos do runtime ou erros HTTP.
2. **Asserções `vacuously true` e retornos silenciosos em `tests/`:**
   - `tests/test_godot_prefab.js:168-169`: `real.motion.velocity.every(Number.isFinite)` e `c.transform.every(Number.isFinite)` passariam em arrays vazios (`c` é cada camada de `real.layers`, cujo `transform` tem 12 números).
   - `tests/test_intercalacao_liveness.js`: embora `esperarPorta(h, nome)` seja intencionalmente opcional para requisições sem pausa, testes que armam uma porta não têm helper explícito que garanta que a porta realmente pausou (`typeof h[nome + "Res"] === "function"`).
   - Outros arquivos em `tests/` precisam ser checados quanto a `.every()`/`all()`, laços `for`/`forEach` sobre listas dinâmicas e `return` precoce sem falha propagada (em C, `tests/harness.h` apenas retorna `0` em `load_2d()` sem contador global `failures`, dependendo da propagação até `main()`).

## Goals

*   Centralizar estado e exibição de avisos do runtime em `web/abertura.js` (`erroAtualEhRuntime`, `avisoDispensado`, `exibirErroRuntime(msg)`, `dispensarAvisoRuntime()`, `sincronizarAvisoRuntime()`).
*   Garantir que avisos de degradação de `vfx_post_draw()` apareçam na UI via `acompanharQuadro()` sem jamais sobrescrever erros HTTP/JS ativos (`salvar()`, `abrir()`, `exportarGodot()`, `aoMudarEmDisco()`).
*   Garantir que, quando `erroDoRuntime()` voltar para `""` (ex.: troca para efeito não degradado ou `glow.intensity = 0`), avisos antigos do runtime sejam limpos (`erroAtualEhRuntime === true`) e `avisoDispensado` seja resetado, sem apagar erros HTTP/JS (`erroAtualEhRuntime === false`).
*   Garantir que dispensar um aviso do runtime via `#fecharErro` mantenha `#erro` fechado durante `acompanharQuadro()`, `aplicar()`, `recusouRuntime()` e `aoMudarEmDisco()` enquanto o mesmo aviso persistir no mesmo `documento`, voltando a abrir se o aviso limpar e retornar, mudar de texto ou mudar `documento`.
*   Corrigir os achados reais de `vacuously true` em `tests/` (sem inventar churn em código já protegido) e adicionar `tests/test_degradacao_ui.js` cobrindo todo o ciclo de vida no portão completo.

## Non-Goals

*   Alterar código C/WASM (`src/`), shaders (`shaders/`), `server/serve.py`, `web/shell.html`, `task.md` ou `PROJECT_MEMORY.md`.
*   Alterar a amostragem de `impact frame` em `web/marco_comparacao.js` (Lote 3).
*   Refatorar loops em `tests/` que já verificam tamanho esperado antes de iterar ou iteram sobre literais não vazios.

## Technical Architecture

```mermaid
sequenceDiagram
    participant R as Runtime C (vfx_post_draw)
    participant A as web/app_entrada.js (acompanharQuadro)
    participant P as web/abertura.js (exibirErroRuntime)
    participant U as web/app.js (mostrar / #erro)

    A->>P: sincronizarAvisoRuntime() -> msg = erroDoRuntime()
    alt msg == ""
        P->>P: avisoDispensado = null
        opt erroAtualEhRuntime == true
            P->>U: mostrar("")
        end
    else ultimoErro != "" e !erroAtualEhRuntime
        Note over P: Preserva erro HTTP/JS ativo na tela
    else avisoDispensado == (documento, msg)
        Note over P: Mantem banner dispensado fechado
    else ultimoErro != msg
        P->>U: mostrar(msg); erroAtualEhRuntime = true
    end
```

### Regras de Estado de `erroAtualEhRuntime` e `avisoDispensado`

1. **`mostrar(msg)` (`web/app.js`):** sempre define `erroAtualEhRuntime = false;` ao atualizar `#erroTexto` e `#erro`. Apenas `exibirErroRuntime(msg)` marca `erroAtualEhRuntime = true` logo após chamar `mostrar(msg)`. Assim, qualquer chamada direta de `mostrar(...)` por `salvar()`, `abrir()`, `novo()`, `exportarGodot()` ou `#fecharErro` marca automaticamente o banner atual como erro de UI/HTTP (não sobrescrito pelo loop de quadros).
2. **`exibirErroRuntime(msg)` (`web/abertura.js`):**
   - Se `!msg`: zera `avisoDispensado = null;`; se `erroAtualEhRuntime`, chama `mostrar("")` (limpa aviso antigo do runtime; mantém erro HTTP se `!erroAtualEhRuntime`).
   - Se `ultimoErro && !erroAtualEhRuntime`: retorna sem sobrescrever o erro HTTP/JS ativo.
   - Se `avisoDispensado && avisoDispensado.doc === documento && avisoDispensado.msg === msg`: retorna sem reabrir.
   - Se `ultimoErro !== msg`: chama `mostrar(msg); erroAtualEhRuntime = true;`.
3. **`dispensarAvisoRuntime()` (`web/abertura.js`):** chamada apenas pelo clique em `#fecharErro`; se `erroAtualEhRuntime && ultimoErro`, grava `avisoDispensado = { doc: documento, msg: ultimoErro }`. Fechar um erro HTTP não sobrescreve `avisoDispensado`.
4. **Pontos de chamada unificados:** `aplicar()` (`web/app.js:129`), `aoMudarEmDisco()` (`web/app.js:363`), `recusouRuntime()` (`web/painel.js:291`) e `sincronizarAvisoRuntime()` (`web/app_entrada.js` via `acompanharQuadro()`) passam a chamar `exibirErroRuntime(erroDoRuntime())`.

## Alternatives Considered

### Alternative A: Nova função exportada `vfx_screen_warning()` em `CMakeLists.txt`
*   **Pros:** Separa avisos de degradação de erros de shader/JSON na ABI C.
*   **Cons:** Exige alterar `src/vfx.h`, `src/vfx.c` e `EXPORTED_FUNCTIONS` em `CMakeLists.txt` e recompilar WASM, quando `vfx_last_error()` já retorna `vfx_screen_warning()` e `vfx_glow_warning()`.
*   **Reason for Rejection:** Reutilizar `erroDoRuntime()` mantém `src/` intacto e zero mudança de ABI.

### Alternative B: Chamar `mostrar(erroDoRuntime())` em `aplicar()` e `acompanharQuadro()` sem `erroAtualEhRuntime`
*   **Pros:** Menos estado.
*   **Cons:** Sobrescreve erros de `salvar()`/`abrir()` a cada 16 ms quando `pp_degraded === 1`, reabre avisos dispensados em qualquer slider (`recusouRuntime` / `aplicar(false)`) e deixa aviso antigo travado ao trocar para efeito sem degradação.
*   **Reason for Rejection:** Quebra fluxos reais de erro HTTP e fechamento manual de banner.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

Todas as alterações — incluindo `tests/` — devem respeitar `tools/check_rules.py` ($\le 30$ linhas por função/callback, $\le 500$ linhas por arquivo, $\le 4$ parâmetros por função e zero comentários em `.c`/`.h`/`.js`/`.py`, exceto docstrings Python e `# noqa`).

### Target Files to Modify / Create

#### 1. `web/abertura.js` (Modify — atualmente ~120 linhas)
*   Declarar `var avisoDispensado = null, erroAtualEhRuntime = false;`.
*   Adicionar helpers curtos ($\le 12$ linhas cada):
    *   `exibirErroRuntime(msg)`: implementa exatamente as 4 regras da seção Architecture (`!msg` limpa `avisoDispensado` e limpa `#erro` só se `erroAtualEhRuntime`; preserva erro HTTP/JS ativo; respeita `avisoDispensado` para `(documento, msg)`; chama `mostrar(msg); erroAtualEhRuntime = true;`).
    *   `dispensarAvisoRuntime()`: se `erroAtualEhRuntime && ultimoErro`, grava `avisoDispensado = { doc: documento, msg: ultimoErro }`.
    *   `sincronizarAvisoRuntime()`: se `typeof Module !== "undefined" && Module && typeof Module.ccall === "function"`, chama `exibirErroRuntime(erroDoRuntime())`.

#### 2. `web/app.js`, `web/painel.js` e `web/app_entrada.js` (Modify)
*   `web/app.js`:
    *   Em `mostrar(msg)` (linha 11): adicionar `erroAtualEhRuntime = false;` (com guarda `typeof erroAtualEhRuntime !== "undefined"` se necessário, ou já garantido por `abertura.js`).
    *   Em `aplicar()` (linha 129) e `aoMudarEmDisco()` (linha 363): usar `exibirErroRuntime(erroDoRuntime())` em vez de `mostrar(completo ? erroDoRuntime() : "")` / `mostrar(erroDoRuntime())`.
*   `web/painel.js`:
    *   Em `recusouRuntime()` (linha 291): se `msg` vier de `erroDoRuntime()`, usar `exibirErroRuntime(msg)` (ou chamar `exibirErroRuntime(msg)` quando `typeof exibirErroRuntime === "function"`, preservando recusa explícita de `set_param`/`set_uniform` sem quebrar harnesses sem `abertura.js`).
*   `web/app_entrada.js` (`ligarControles()` está em 29/30 linhas!):
    *   Extrair helper `fecharErro()` (`if (typeof dispensarAvisoRuntime === "function") dispensarAvisoRuntime(); mostrar("");`) e ligar `document.getElementById("fecharErro").onclick = fecharErro;` para manter `ligarControles()` em 29 linhas.
    *   Em `acompanharQuadro()`: chamar `sincronizarAvisoRuntime();` após `atualizarCabeca(...)`.

#### 3. Correções de `vacuously true` em `tests/` (Audit + Modify)
*   `tests/test_godot_prefab.js` (linhas 167–170): antes de `real.motion.velocity.every(Number.isFinite)` e `real.layers.forEach(...)`, asserir `assert.equal(real.motion.velocity.length, 3)`, `assert.ok(real.layers.length > 0)` e `assert.equal(c.transform.length, 12)` para cada camada.
*   `tests/test_intercalacao_liveness.js`: manter `esperarPorta(h, nome)` opcional para mocks sem pausa, limpar `h[nome + "Res"] = null` ao resolver, e extrair `soltarPorta(h, nome)` que asserta `assert.equal(typeof h[nome + "Res"], "function")` antes de resolver.
*   Auditar os demais `tests/test_*.js`, `tests/test_*.py` e `tests/test_*.c` estritamente atrás de: (a) `.every()`/`all()` sem checar tamanho, (b) `for`/`forEach` com `assert` sobre coleção dinâmica sem `length > 0`, e (c) `return` silencioso em C/JS/Python sem propagação de falha; corrigir apenas achados reais e documentar a lista exata no resumo.

#### 4. `tests/test_degradacao_ui.js` (Create — descoberto por `CMakeLists.txt` como `js_test_degradacao_ui`)
*   Harness `vm` carregando scripts de `web/shell.html`, com fila `rafQueue` (avançando 1 batch por vez para não causar recursão infinita em `acompanharQuadro()`), elementos mockados com `dataset: {}` (para `atualizarCabeca()` em `web/timeline.js`), `EventSource` mockado, `#comparacao0..2` com `querySelectorAll: () => [{}, {}]` (para `ligarMarcoImpacto()`), e `Module.ccall` controlado. Todas as funções e callbacks $\le 30$ linhas, $\le 4$ parâmetros e zero comentários.
*   Casos obrigatórios (verificando estado antes, durante e depois):
    1. **Aviso tardio pós-renderização:** `aplicar(true)` termina com `#erro` oculto; `vfx_last_error` passa a retornar aviso de degradação e um tick de `acompanharQuadro()` exibe o aviso em `#erroTexto` com `style.display === "block"`.
    2. **Edição leve/sem remontar (`aplicar(false)`) e `recusouRuntime()`:** preservam aviso ativo sem apagar e respeitam `avisoDispensado`.
    3. **Dispensa por `#fecharErro`, limpar-e-retornar e troca de documento:** clicar `#fecharErro` oculta `#erro`; próximo tick com mesmo `(documento, msg)` mantém oculto; transição `msg -> "" -> msg` no mesmo `documento` (ou `++documento`) volta a exibir; aviso que some (`msg -> ""`) limpa `#erro` quando `erroAtualEhRuntime === true`.
    4. **Preservação de erro HTTP/JS:** com `"salvar vfx/a.json: HTTP 500"` exibido, `acompanharQuadro()` não sobrescreve o erro nem quando `erroDoRuntime()` retorna `""`, nem quando `erroDoRuntime()` retorna aviso de degradação ativo.

### Verification Gate

1.  `cmake --workflow --preset desktop && cmake --workflow --preset web`
2.  `python tools/check_rules.py`
3.  `python tests/test_git_check.py` (valida arquivos rastreados/limpeza do repo) e `git diff --check`
4.  Execução isolada de `node --test tests/test_degradacao_ui.js`, `node --test tests/test_godot_prefab.js`, `node --test tests/test_intercalacao_liveness.js` e verificação de saída vermelha (Red-Green-Revert: mutar `acompanharQuadro()` omitindo `sincronizarAvisoRuntime()` e confirmar falha isolada de `tests/test_degradacao_ui.js`).
