# Lote 2: Blindagem de Palco/Tira e Correção Visual CSS de Camadas 3D no Editor Web

## 1. Contexto e Diagnóstico E2E
- **Workstream:** `blindagem-web-wasm`
- **Descoberta na Auditoria E2E (Chromium / WebGL2 em `http://127.0.0.1:8765/`):**
  1. O runtime WASM/WebGL2 inicializou com 0 erros de console, importou `vfx_Projectile01_Impact.tscn` (8 camadas `particles3d`, 210 frames) e capturou tira PNG real de `5120x160` px.
  2. **Defeito Visual Detectado em `web/shell.html`:**
     - `#painel details > summary` define `color: #111` e `#timeline .barra` define `color: #000`, assumindo que toda camada possui cor de fundo clara associada à sua classe `camada.type`.
     - Porém, `web/shell.html` estiliza apenas os 6 tipos 2D (`flipbook`, `particles`, `flash`, `shader`, `trail`, `screen`), omitindo `particles3d` e `trail3d`.
     - Resultado: ao importar qualquer prefab 3D do Godot, os cabeçalhos no `#painel` ficam com texto `#111` sobre `#222` (quase invisíveis) e as barras na `#timeline` ficam sem cor de fundo e com texto `#000` sobre `#2a2a2a`.
  3. **Lacuna de Cobertura em Palco e Captura de Tira:**
     - As costuras de UI para `#fundo` (`stage_set_background`), `#alvo` (`stage_set_target`) e `#capturar` (`vfx_capture_strip`, `vfx_strip_png`, `URL.revokeObjectURL` e tratamento de erro quando retorna `0`) não possuem teste automatizado dedicado.

## 2. Requisitos Técnicos
1. **Correção de Estilo 3D em `web/shell.html`:**
   - Adicionar `summary.particles3d` e `summary.trail3d` nas regras de `#painel` (`background: var(--particles)` para `particles3d` e `background: var(--trail)` para `trail3d`).
   - Adicionar `#timeline .particles3d` (`background: var(--particles)`) e `#timeline .trail3d` (`background: var(--trail)`).
2. **Blindagem de Invariante CSS em `tests/test_exports.py`:**
   - Adicionar teste em `ExportsTest` verificando que para todos os 8 tipos de camada (`flipbook`, `particles`, `particles3d`, `flash`, `shader`, `trail`, `trail3d`, `screen`), `web/shell.html` define o seletor de fundo correspondente tanto em `#painel summary.<tipo>` quanto em `#timeline .<tipo>`.
3. **Suíte de Palco e Tira (`tests/test_palco_tira.js`):**
   - Criar teste automatizado para Node (`node:test`) exercitando `web/app.js` e `web/painel.js` via `vm`:
     - Seleção de `#fundo` (`selectedIndex` 0, 1, 2) acionando `Module.ccall("stage_set_background", null, ["number"], [idx])`.
     - Seleção de `#alvo` (`selectedIndex` 0, 1, 2) acionando `Module.ccall("stage_set_target", null, ["number"], [idx])`.
     - Clique em `#capturar` em caso de sucesso (`vfx_capture_strip(12, 1)` retornando tamanho `n > 0` e `vfx_strip_png` retornando ponteiro `ptr`): verificar revogação da URL anterior via `URL.revokeObjectURL`, extração exata da fatia `Module.HEAPU8.slice(ptr, ptr + n)` no `Blob` (`image/png`) e atribuição do novo `img.src`.
     - Clique em `#capturar` em caso de falha (`vfx_capture_strip` retornando `0`): verificar exibição de `"captura falhou"` em `#erro` e que `vfx_strip_png` / `URL.createObjectURL` não são chamados.
4. **Build Web e Portões:**
   - Rodar `cmake --workflow --preset web` para atualizar `build/web/index.html` com o `web/shell.html` corrigido e validar os testes web.
   - Rodar `ctest --test-dir build/desktop --output-on-failure`, `python tools/check_rules.py` e `python tests/test_git_check.py`.

## 3. Padrões de Código e Limites
- Arquivos $\le 500$ linhas, funções $\le 30$ linhas, parâmetros $\le 4$.
- Zero falsos positivos: cada novo teste deve falhar diante de mutação cirúrgica.
