---
abstract: "Suíte de estresse de API pública, reflexão de shaders e estabilidade de memória no runtime WebAssembly real."
summary: "Implementada suíte tests/test_wasm_estresse.js cobrindo ciclo de vida, linha do tempo, mutação de parâmetros em voo, reflexão completa de shaders GLSL/WebGL2 e resistência a 100 ciclos de recarga contínua com verificação de heap estável. Teste registrado no CMake e validado no workflow web (2/2 PASS, 100%). Regras de código 0 violações."
keep_tokens: "test_wasm_estresse, HEAPU8 buffer byteLength, vfx_set_param, vfx_shader_uniforms_json, 100 ciclos, webgl2"
---

# Sessão 2026-11-12-06: Lote 1 Blindagem WebAssembly e Estabilidade de Memória

## 1. Contexto e Roteamento
- **Workstream:** `blindagem-web-wasm`.
- **Rota:** `maker-sol` (Triunvirato via `tools/dispatch.ps1`, `effort="high"`).
- **Juiz de Portão & Orquestrador:** Antigravity.

## 2. Componentes Entregues
1. `tests/test_wasm_estresse.js`:
   - 216 linhas (limite $\le 500$L), funções $\le 30$L, parâmetros $\le 4$.
   - Exercita o binário WASM real (`build/web/index.js` + `index.data`).
   - 5 subtestes isolados no `node:test`:
     - Carga de 9 prefabs/cenas 6g sem erro residual.
     - Controle fino da linha do tempo (`vfx_play`, `vfx_pause`, `vfx_seek`, `vfx_frame`).
     - Mutação viva de parâmetros (`vfx_set_param`), garantindo rejeição correta de parâmetros inválidos (`min > max`) sem corromper frame.
     - Reflexão JSON de uniformes de todos os 5 shaders (`aberracao`, `aura`, `godot_dissolve`, `godot_scroll`, `onda_choque`).
     - Teste de resistência com 100 ciclos de recarga: verificação de que `module.HEAPU8.buffer.byteLength` permanece inalterado após 2 passes de aquecimento (zero vazamentos).
2. `CMakeLists.txt`:
   - Adicionado teste `wasm_estresse` sob o bloco `if(EMSCRIPTEN)`.
   - Isolamento no desktop via `list(REMOVE_ITEM JS_TEST_FILES ...)`.
3. `.ai/tasks/lote-1-blindagem-web-wasm.md`:
   - Especificação e rastreamento do despacho.

## 3. Validação do Portão Web
Execução via `cmake --workflow --preset web`:
- `wasm_paridade`: **Passed (1.49s)**
- `wasm_estresse`: **Passed (0.58s)**
- **Total: 2/2 tests (100% PASS)**

## 4. Auditoria do Juiz e Prova de Mutantes
- **Mutante 1** (`max: 0.15 -> max: 0.16` em `aberracao`): falhou isoladamente em `carrega e reflete todos os shaders` com `ERR_ASSERTION: aberracao: metadados divergentes`. Morto e restaurado.
- **Mutante 2** (`after + 1, baseline` na checagem de heap): falhou isoladamente em `resiste a 100 trocas sem crescimento do heap` com `ERR_ASSERTION: heap cresceu de 22675456 para 22675456 após aquecimento; possível vazamento`. Morto e restaurado.

## 5. Portões Finais
- Desktop: **87/87 PASS (100%)** em 173.14s
- Web: **2/2 PASS (100%)**
- `python tools/check_rules.py`: **0 violações, 0 exceções**
- `python tests/test_git_check.py`: **OK**
