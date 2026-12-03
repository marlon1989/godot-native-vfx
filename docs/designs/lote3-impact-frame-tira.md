# Lote 3 — Captura de `impact frame` sem *Aliasing* na Tira de Comparação

*   **Author:** Marlon Gabriel / Coordinator
*   **Status:** Reviewed (EGM Blockers & Majors Resolved)
*   **Date:** 2026-12-03

--------------------------------------------------------------------------------

## Overview

Este documento especifica o Lote 3 das pendências técnicas do `godot-vfx`: eliminar o *aliasing* temporal na captura da tira de comparação ([web/marco_comparacao.js](file:///c:/Users/marli/OneDrive/Documentos/Code/godot-vfx/web/marco_comparacao.js)), onde passos fixos (`12` quadros em impacto, `8` quadros em projétil) podem pular inteiramente camadas curtas de 1–3 quadros (`flash`, `flipbook` rápido, `trail`/`trail3d` curto ou `particles`/`particles3d` `one_shot` curto) fora dos múltiplos da grade uniforme.

## The Problem

Hoje `capturarComparacaoImpacto(i)` em `web/marco_comparacao.js:111,126` sempre chama `vfx_capture_strip(passo, 0)` com `passo = 12` (duração 60 → quadros `0, 12, 24, 36, 48`) ou `passo = 8` (duração 96 → quadros `0, 8, 16, ..., 88`).

1. **Perda silenciosa de `impact frame`:** se um artista adicionar um `flash` de 2 quadros começando no quadro `15` (ou `49` num projétil), todos os quadros da tira caem fora do intervalo ativo `[15, 17)` ou `[49, 51)`. Duas variantes visualmente distintas produzem tiras idênticas.
2. **Limite de memória impede `passo = 1`:** `vfx_capture_strip_with` (`src/vfx.c:417`) limita a tira a `STRIP_MAX_BYTES = 64 MiB` (`72` quadros em `640x360`). Em projétil (`96` quadros), `passo = 1` é recusado (`96 > 72`), e `passo = 2` ainda pula qualquer `impact frame` de 1 quadro em índice ímpar.

## Goals

*   Garantir que toda camada cujo intervalo visível não contenha nenhum múltiplo da grade uniforme (`passo = 12` ou `8`) tenha seu quadro representativo incluído automaticamente na tira de comparação (inclusive `start + 1` para `trail`/`trail3d` e `particles` com `burst == 0 && rate < 60`).
*   Preservar 100% da compatibilidade com efeitos cujas camadas já são amostradas pela grade uniforme (mantendo a chamada direta a `vfx_capture_strip(passo, 0)` e os testes existentes de `tests/test_marco_projetil.js`).
*   Adicionar `vfx_capture_frames(const char *csv, int on_stage)` em `src/vfx.h` / `src/vfx.c` (exportada em `CMakeLists.txt`), compartilhando a mesma função interna de renderização de `vfx_capture_strip_with` sem duplicar código, usando `MemAlloc`/`MemFree` e respeitando `STRIP_MAX_BYTES` e o limite de `500` linhas em `src/vfx.c`.
*   Cobrir o parser/renderizador C (`tests/test_strip.c`) e a seleção de quadros + chamada `Module.ccall("vfx_capture_frames", ...)` em JS (`tests/test_marco_projetil.js`), passando o portão completo (`desktop` + `web`, `check_rules.py`, `test_exports.py`, `test_git_check.py`).

## Non-Goals

*   Alterar `web/painel_uniforms.js` (`Tira rápida` / captura de debug no palco) ou mudar `passo = 12` / `8` dos presets padrão.
*   Alterar `task.md`, `PROJECT_MEMORY.md` ou `web/shell.html`.
*   Implementar seleção manual de marcadores de `impact frame` na UI da timeline.

## Technical Architecture

```mermaid
flowchart LR
    A[capturarComparacaoImpacto] --> B[quadrosComparacao: grade uniforme + quadros descobertos]
    B --> C{Tem quadro extra fora da grade?}
    C -- Nao --> D["Module.ccall('vfx_capture_strip', ..., [passo, 0])"]
    C -- Sim --> E["Module.ccall('vfx_capture_frames', ..., [quadros.join(','), 0])"]
    D --> F[capture_frame_list em src/vfx.c]
    E --> F
```

### Regras de Seleção de Quadros (`quadrosComparacao`)

1. Guardas iniciais: se `duracao < 1 || passo < 1`, retorna `[]`. Base uniforme: `[0, passo, 2*passo, ...]` enquanto `< duracao`.
2. Para cada camada `c` em `(ef && ef.layers) || []`:
   - Se `c.start < 0`, normalizar `inicio = Math.max(0, Math.floor(c.start || 0))`.
   - Resolver `fimDaCamada`: usar `fimDaCamada` global ou `require("./timeline.js").fimDaCamada` em Node; se `c.end` for `0` ou `null` (não positivo), não truncar por `end` (compatível com `src/vfx_layer.h:8`). Para `particles3d` com `one_shot` e `amount === 1`, usar `inicio + (c.life || 0)` como limite superior efetivo quando menor que `fimDaCamada`.
   - **Clampar `fim = Math.min(duracao, fimBruto)` antes** de consultar a grade uniforme.
   - Se `inicio < duracao && fim > inicio` e **nenhum** quadro da base uniforme estiver em `[inicio, fim)`:
     - Para `trail` / `trail3d` ou `particles` com `(c.burst || 0) === 0 && (c.rate || 0) < 60`, usar `alvo = inicio + 1 < fim ? inicio + 1 : inicio` (pois no frame `start` ainda não há 2 pontos / partículas visíveis).
     - Para os demais tipos (`flash`, `flipbook`, `particles3d`, etc.), usar `alvo = Math.min(duracao - 1, inicio)`.
3. Ordena numericamente e deduplica. Se o tamanho final for igual à base uniforme, chama `Module.ccall("vfx_capture_strip", ...)`. Caso contrário, chama `Module.ccall("vfx_capture_frames", ...)` diretamente com literal de string (sem fallback silencioso, garantindo paridade 1:1 com `CMakeLists.txt` em `tests/test_exports.py`).

### Contrato C (`vfx_capture_frames` em `src/vfx.c`)

- Assinatura em `src/vfx.h`: `int vfx_capture_frames(const char *csv, int on_stage);`
- Verifica `!has_effect || last_w < 1 || last_h < 1 || !csv || !csv[0]` **antes** de dividir `max_frames = STRIP_MAX_BYTES / 4 / last_w / last_h`.
- Calcula `cap = min(max_frames, strlen(csv) / 2 + 1)` (sem usar VLA nem array fixo pequeno na stack) e aloca `int *frames = MemAlloc((size_t)cap * sizeof(int))`, sempre liberando com `MemFree(frames)`.
- `parse_frames_csv`: parsing estrito de dígitos ASCII `'0'..'9'` separados por vírgula única (rejeita espaços, `+`, `-`, vírgula inicial/dupla/final, overflow via `val > (limit - 1 - d) / 10`, valores `<= prev` ou `>= effect.duration`, e `count > cap`). Qualquer erro retorna `0` antes de mutar `frame`, `sims` ou `strip_png`.
- Compartilha `capture_frame_list(VfxTarget view, const int *frames, int count, int on_stage)` com `vfx_capture_strip_with` (alocando `frames` via `MemAlloc` quando `count <= max_frames`), garantindo paridade exata de renderização, reset de camadas e restauração de `frame` + `resim()`.

## Alternatives Considered

### Alternative A: Apenas diminuir `passo` fixo para `2` ou `1` em `web/marco_comparacao.js`
*   **Pros:** Sem alteração em C/WASM.
*   **Cons:** `passo = 1` em projétil (`96` frames) estoura `STRIP_MAX_BYTES` (`88 MB > 64 MB`); `passo = 2` ainda pula `impact frame` de 1 quadro em índice ímpar e quadruplica a tira sem necessidade.
*   **Reason for Rejection:** Lista explícita de quadros mantém 12–14 quadros leves e garante cobertura exata de qualquer `impact frame` fora da grade.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

Todas as alterações — incluindo `tests/` — devem respeitar `tools/check_rules.py` ($\le 30$ linhas por função, $\le 500$ linhas por arquivo, $\le 4$ parâmetros por função e zero comentários).

### Target Files to Modify

#### 1. `src/vfx.h` e `src/vfx.c` (atualmente 442/500 linhas — manter $\le 500$ linhas!)
*   `src/vfx.h`: declarar `int vfx_capture_frames(const char *csv, int on_stage);`.
*   `src/vfx.c`:
    *   Extrair `capture_frame_list(VfxTarget view, const int *frames, int count, int on_stage)` ($\le 28$ linhas) compartilhado entre `vfx_capture_strip_with` e `vfx_capture_frames`.
    *   Em `vfx_capture_strip_with`: checar `!has_effect || every_n_frames < 1 || view.width < 1 || view.height < 1`, checar `count > max_frames`, alocar `frames` com `MemAlloc`, preencher `i * every_n_frames`, chamar `capture_frame_list` e liberar com `MemFree`.
    *   Implementar `parse_frames_csv(const char *csv, int *out, int cap, int limit)` ($\le 25$ linhas, parsing estrito sem `strtol`) e `vfx_capture_frames(const char *csv, int on_stage)` ($\le 20$ linhas, guardando `!has_effect || last_w < 1 || last_h < 1 || !csv || !csv[0]`).

#### 2. `CMakeLists.txt`
*   Adicionar `_vfx_capture_frames` em `-sEXPORTED_FUNCTIONS=...` (`CMakeLists.txt:48`).

#### 3. `web/marco_comparacao.js` (manter `capturarComparacaoImpacto` $\le 30$ linhas)
*   Adicionar helpers puros ($\le 22$ linhas cada):
    *   `intervaloTemGrade(inicio, fim, passo)`: retorna `true` se existir `k * passo` com `inicio <= k * passo && k * passo < fim`.
    *   `quadroDescoberto(c, passo, duracao)`: calcula `inicio`, `fim` clampado a `duracao`, ajusta `inicio + 1` para `trail`/`trail3d` e `particles` (`burst === 0 && rate < 60`), e retorna o quadro a incluir ou `-1`.
    *   `quadrosComparacao(ef, passo, duracao)`: monta grade uniforme + quadros descobertos, ordena e deduplica.
*   Em `capturarComparacaoImpacto(i)`: chamar `quadrosComparacao(efeito, passo, duracao)` e despachar `Module.ccall("vfx_capture_frames", ...)` quando `quadros.length > Math.ceil(duracao / passo)`, senão `Module.ccall("vfx_capture_strip", ...)`.
*   Exportar `{ quadrosComparacao: quadrosComparacao }` se `typeof module !== "undefined"`.

#### 4. `tests/test_strip.c` e `tests/test_marco_projetil.js`
*   `tests/test_strip.c`: em teste dedicado, chamar `vfx_draw(sprite, WIDTH, HEIGHT)` com textura válida após carregar efeito com `flash` no frame `15`, executar `vfx_capture_frames("0,12,15,24", 0)` verificando PNG > 0 e largura/conteúdo, e testar CSVs inválidos (`NULL`, `""`, `"0,,12"`, `"0,12,"`, `"5,5"`, `"10,2"`, `"-1"`, `"a"`, `"999"`) retornando `0`.
*   `tests/test_marco_projetil.js`:
    *   Atualizar `comComparador` para interceptar `"vfx_capture_frames"` em `h.capturasFrames` (retornando `1`) mantendo `h.capturas` intacto para `"vfx_capture_strip"`.
    *   Manter o teste existente de `12` e `8` nos presets padrão.
    *   Adicionar caso com camada `flash` curta (`start: 49, frames: 2`) em projétil `96`q verificando `h.capturasFrames` recebendo `"0,8,16,24,32,40,48,49,56,64,72,80,88"`, além de teste unitário para `fim` além da duração (`start: 58, frames: 5` em `60`q) e `trail3d` curto (`start: 13, end: 16` → inclui `14`).

### Verification Gate

1.  `cmake --workflow --preset desktop && cmake --workflow --preset web`
2.  `python tools/check_rules.py`
3.  `python tests/test_exports.py`, `python tests/test_git_check.py` e `git diff --check`
