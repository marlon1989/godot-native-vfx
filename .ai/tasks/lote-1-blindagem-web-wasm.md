# Lote 1: Blindagem e Estresse da API e Memória no WebAssembly (WASM)

## 1. Contexto e Objetivo
- **Workstream:** `blindagem-web-wasm`
- **Módulo Alvo:** `build/web/index.js` + `index.data` (runtime C99 compilado com Emscripten).
- **Problema:** O portão web atual executa apenas 1 teste (`tests/wasm_paridade.js`), que valida apenas a paridade estática do parser JSON. Funções essenciais exportadas (`vfx_play`, `vfx_pause`, `vfx_seek`, `vfx_frame`, `vfx_set_param`, `vfx_load_shader`, `vfx_shader_uniforms_json`) e a estabilidade da memória do Emscripten sob ciclos de carga repetidos nunca são testadas no WebAssembly.
- **Meta do Lote 1:**
  1. Criar `tests/test_wasm_estresse.js` exercitando a API de simulação, controle de tempo, mutações de parâmetros, reflexão de shaders e teste de resistência de memória (endurance) sem OOM ou memory leak.
  2. Integrar o teste ao `CMakeLists.txt` no bloco `if(EMSCRIPTEN)`, elevando o portão web para 2/2 testes automatizados.
  3. Comprovar a morte de mutantes intencionais e validar todos os portões.

## 2. Requisitos Técnicos
1. **Carregamento do Módulo (`tests/test_wasm_estresse.js`):**
   - Utilizar padrão robusto de caminho absoluto para `VFX_WASM_DIR` (evitando duplicar `build/web/build/web`).
   - Carregar com `noInitialRun: true` e aguardar `onRuntimeInitialized`.
2. **Carga e Validação dos Prefabs e Cenas 3D:**
   - Carregar e validar o retorno de `vfx_load_json` para todos os prefabs e cenas de `tests/fixtures/6g/`:
     `import_Prefabs_AoE01.json`, `import_Prefabs_AoE02.json`, `import_Prefabs_vfx_Projectile01_Impact.json`,
     `import_Prefabs_vfx_Projectile01_Muzzle.json`, `import_Prefabs_vfx_Projectile02_Impact.json`,
     `import_Prefabs_vfx_Projectile02_Muzzle.json`, `import_Scenes_VFX_AoE.json`,
     `import_Scenes_VFX_Projectile.json`, `import_Scenes_VFX_Sparks.json`.
3. **Controle de Tempo e Linha do Tempo:**
   - Testar `vfx_play()`, `vfx_pause()`, `vfx_seek(frame)`.
   - Garantir que `vfx_seek(f)` atualiza `vfx_frame() == f` com precisão.
4. **Mutação Dinâmica de Parâmetros:**
   - Exercitar `vfx_set_param()` para alterar semente, duração e parâmetros de camadas dinamicamente.
5. **Carga e Reflexão de Shaders:**
   - Carregar shaders de `shaders/*.fs` via `vfx_load_shader(nome, texto)`.
   - Inspecionar `vfx_shader_uniforms_json(nome)` e validar a estrutura do JSON de uniforms retornado.
6. **Teste de Resistência e Estabilidade de Memória (Endurance):**
   - Executar loop de 100 ciclos repetidos de carga, seek e troca de efeito.
   - Monitorar `Module.HEAPU8.buffer.byteLength` e certificar que não há vazamentos descontrolados nem corrupção de ponteiros.
7. **Integração CMake (`CMakeLists.txt`):**
   - Registrar no bloco `if(EMSCRIPTEN)` antes de `return()`:
     `add_test(NAME wasm_estresse COMMAND ${NODE_EXECUTABLE} --test tests/test_wasm_estresse.js WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})`
     `set_tests_properties(wasm_estresse PROPERTIES ENVIRONMENT "VFX_WASM_DIR=${CMAKE_BINARY_DIR};VFX_PARSE_CHECK=${CMAKE_SOURCE_DIR}/build/desktop/parse_check${CMAKE_HOST_EXECUTABLE_SUFFIX}")`

## 3. Padrões de Código e Portão
- **Limites:** Arquivos $\le 500$ linhas, funções $\le 30$ linhas, parâmetros $\le 4$.
- **Sem falsos positivos:** Comprovar a morte de mutantes intencionais no novo teste.
- **Portões:**
  - `ctest --test-dir build/desktop --output-on-failure`
  - `ctest --test-dir build/web --output-on-failure` (deve passar 2/2)
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
