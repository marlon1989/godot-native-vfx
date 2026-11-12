---
abstract: "Auditoria E2E no navegador WebGL2, correção visual CSS para camadas 3D no editor web e blindagem de controles de palco e tira."
summary: "Auditoria E2E no Chromium (http://127.0.0.1:8765/) confirmou inicialização limpa do WASM/WebGL2 (0 erros) e captura de tira PNG real (5120x160 e 7111x160), mas detectou ausência de regras CSS de background para particles3d e trail3d em web/shell.html. Lote 2 despachado via tools/dispatch.ps1 (sol -> failover automático para fable): corrigiu web/shell.html, adicionou invariante sincronizado com src/vfx_json.c em tests/test_exports.py e criou tests/test_palco_tira.js (17 mutantes mortos). Revalidado visualmente no navegador com vfx_Projectile01.tscn. Desktop 88/88 PASS, Web 2/2 PASS, 0 violações."
keep_tokens: "test_palco_tira, web/shell.html, particles3d, trail3d, stage_set_background, stage_set_target, vfx_capture_strip, test_exports.py"
---

# Sessão 2026-11-12-07: Lote 2 Auditoria E2E WebGL2, Correção CSS 3D e Blindagem de Palco/Tira

## 1. Contexto e Roteamento
- **Workstream:** `blindagem-web-wasm`.
- **Rota:** Auditoria E2E via subagente `browser` + Despacho Headless via `tools/dispatch.ps1` (`sol` $\to$ failover automático para `fable`).
- **Juiz de Portão & Orquestrador:** Antigravity.

## 2. Descoberta na Auditoria E2E no Navegador Real (`http://127.0.0.1:8765/`)
1. **Saúde do Motor WebGL2 / WASM:**
   - Inicialização sem erros no console JS / WebGL2 (`#erro` oculto).
   - Importação de `vfx_Projectile01_Impact.tscn` (8 camadas `particles3d`, 210 quadros) e captura de tira PNG real (`5120x160` px).
2. **Defeito Visual Capturado em `web/shell.html`:**
   - `web/shell.html` definia `color: #111` em `#painel details > summary` e `color: #000` em `#timeline .barra`, mas aplicava `background` apenas para os 6 tipos 2D (`flipbook`, `particles`, `flash`, `shader`, `trail`, `screen`), omitindo `particles3d` e `trail3d`.
   - Todas as camadas 3D importadas ficavam com texto preto sobre fundo escuro (`#222` / `#2a2a2a`), quase ilegíveis.

## 3. Componentes Entregues no Lote 2
1. `web/shell.html`:
   - Adicionadas regras `#painel summary.particles3d` / `#timeline .particles3d` (`background: var(--particles)`) e `#painel summary.trail3d` / `#timeline .trail3d` (`background: var(--trail)`).
2. `tests/test_exports.py`:
   - Adicionado `test_toda_camada_tem_fundo_no_painel_e_timeline`, sincronizando dinamicamente os tipos de camada aceitos em `src/vfx_json.c` com `CAMADAS` e exigindo seletor explícito de `background` em `#painel` e `#timeline`.
3. `tests/test_palco_tira.js`:
   - 69 linhas ($\le 500$L), funções $\le 30$L, parâmetros $\le 4$.
   - Exercita `#fundo` (`stage_set_background`), `#alvo` (`stage_set_target`), `#capturar` com sucesso (`vfx_capture_strip`, `vfx_strip_png`, `URL.revokeObjectURL`, fatia exata `HEAPU8.slice(ptr, ptr + n)`) e `#capturar` com falha (`0` bytes $\to$ `"captura falhou"` em `#erro`).

## 4. Prova de Mutantes e Revalidação Visual E2E
- **17 Mutantes Cirúrgicos Mortos:** cobrindo troca `fundo` $\leftrightarrow$ `alvo`, índices fixos, argumentos de `vfx_capture_strip`, guarda de `n == 0`, ordem e chamada de `revokeObjectURL`, fatia `slice(ptr, ptr + n)`, MIME type e remoção individual das regras CSS 3D/2D.
- **Revalidação Visual no Navegador (`vfx_Projectile01.tscn`, quadro 8):**
   - `particles3d` computado com `rgb(255, 204, 102)` (`#ffcc66`) e `trail3d` com `rgb(127, 224, 176)` (`#7fe0b0`) tanto no `#painel` quanto na `#timeline`.
   - Captura de tira gerou PNG de `7111x160` px.

## 5. Portões Finais
- Desktop: **88/88 PASS (100%)**
- Web: **2/2 PASS (100%)**
- `python tools/check_rules.py`: **0 violações, 0 exceções**
- `python tests/test_git_check.py`: **OK**
