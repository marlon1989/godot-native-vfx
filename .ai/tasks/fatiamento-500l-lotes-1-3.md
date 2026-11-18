# Spec: Fatiamento dos 6 Arquivos no Limite de 500 Linhas (Lotes 1–3)

## 1. Contexto e Diagnóstico Medido
- **Workstream proposto:** `fatiamento-500l-v020`
- **Gatilho (`.ai/_rules/coding-standards.md`):** Regra de extrair módulo ao atingir `450L` e teto rígido `<= 500L` em `tools/check_rules.py`.
- **Contagem atual (`HEAD 4aff9b6`, `[measured]`):**
  1. `tests/test_vfx_json3d.c`: **500L** (teto exato)
  2. `src/vfx_json3d.c`: **498L**
  3. `web/godot_import.js`: **494L**
  4. `web/painel.js`: **491L**
  5. `src/vfx_json.c`: **488L**
  6. `web/app.js`: **479L**
- **Objetivo:** Reduzir os 6 arquivos para `<= 420L` (abaixo do gatilho de `450L`) via extração puramente estrutural por responsabilidade, **zero mudança de comportamento** e **zero duplicação de helpers**.

## 2. Invariantes Obrigatórias (Não Quebrar Contratos Existentes)
1. **`tests/test_exports.py` e `tests/test_web.js:168-172`:**
   - Todos os 8 `strcmp(type, "...") == 0` de `parse_by_type` **permanecem em `src/vfx_json.c`**.
   - `var DICAS = { ... };` **permanece em `web/painel.js`**.
   - Todo novo `.js` em `web/` entra com `<script src="...">` em `web/shell.html` antes do arquivo chamador (`test_shell_carrega_todo_js`).
2. **CMake (`CMakeLists.txt`):**
   - Novos `.c` do parser entram explicitamente na biblioteca `vfxcore` (`CMakeLists.txt:26`).
   - Novos `tests/test_*.c` são descobertos por `file(GLOB VFX_C_TESTS ...)` (`CMakeLists.txt:102`) e precisam de `main()` próprio.
3. **Node / `vm` harnesses (`tests/`):**
   - `web/godot_import.js` continua exportando `{ importarTscn, classificarShader }` (`tests/test_godot_shaders.js:7`).
   - Harnesses com lista explícita de scripts (`tests/harness_fila.js`, `tests/test_edicao_viva.js`, `tests/test_low_c.js`, `tests/test_novo_restaura.js`, `tests/test_palco_tira.js`, `tests/test_ui_3d.js`, `tests/test_ui_navegacao.js`) carregam os novos módulos extraídos de `app.js`/`painel.js` na ordem de `web/shell.html`.

---

## 3. Lotes de Execução (Um Lote por Vez)

### Lote 1 — Extrair `trail3d` de `src/vfx_json3d.c` e `tests/test_vfx_json3d.c`
- **Rota:** `critico` — Maker `GPT-6.2 Astra (xhigh)` (via `tools/dispatch.ps1`) + Checker `GPT-6.2 Astra (xhigh/max)` (1 turno `-s read-only`).
- **Escopo de arquivos:**
  - `src/vfx_json_int.h` (promover `Faixa`, `Campo`, `erro_campo`, `num_in`, `int_in`, `vec_in`, `bool_in`, `parse_transform`, `parse_life` e declarar `parse_trail3d` — zero duplicação de leitura entre `.c`; `enum_in` e `obj_in` ficam `static` em `vfx_json3d.c`).
  - `src/vfx_json3d.c` (`498L` → `~395L`): mantém `particles3d`, `parse_motion_root`, `parse_3d_layer`, `parse_camera`, `parse_floor` e expõe os helpers compartilhados.
  - **Novo** `src/vfx_json_trail.c` (`~115L`): move `SEGUNDOS`, `parse_trail_length`, `parse_trail_texture`, `hdr_stop`, `sample_hdr`, `trail_ramp`, `parse_trail_look` e `parse_trail3d`.
  - `CMakeLists.txt:26`: adiciona `src/vfx_json_trail.c` em `vfxcore`.
  - `tests/test_vfx_json3d.c` (`500L` → `~415L`): remove os 5 blocos de `trail3d` mantendo todos os testes de `particles3d` e `motion`.
  - **Novo** `tests/test_vfx_json_trail.c` (`~105L`): move `test_trail_campos`, `test_trail_padroes`, `check_trail`, `test_trail_erros`, `test_trail_hdr` com `main()` e helpers locais `check_ok`/`check_err`.
- **Prova de mutante:** Mutante cirúrgico em `src/vfx_json_trail.c` (ex.: quebrar validação de `SEGUNDOS` ou `trail_ramp` HDR) morto por `test_vfx_json_trail` sozinho (`exit != 0`).

### Lote 2 — Extrair Curvas/Gradientes (`src/vfx_json.c`) e Shaders/Recursos (`web/godot_import.js`)
- **Rota:** `critico` + `refator` — Maker C99 `GPT-6.2 Astra (xhigh)` + Maker JS `GPT-6.2 Sol (high)` + Checker `GPT-6.2 Astra (xhigh/max)` (1 turno `-s read-only`).
- **Escopo de arquivos:**
  - `src/vfx_json_int.h`: declarar `parse_gradient(const Where *w, VfxGradient *g)` ao lado de `parse_param`, `parse_curve` e `gradient_from`.
  - `src/vfx_json.c` (`488L` → `~385L`): mantém `parse_by_type` (todos os 8 `strcmp(type, ...)`), `parse_layer`, `parse_root`, `vfx_parse` e parsers de camada 2D.
  - **Novo** `src/vfx_json_curve.c` (`~110L`): move `Stop`, `parse_stop`, `parse_stops`, `stops_at`, `parse_curve`, `parse_param`, `gradient_from` e `parse_gradient`.
  - `CMakeLists.txt:26`: adiciona `src/vfx_json_curve.c` em `vfxcore`.
  - **Novo** `web/godot_shader.js` (`~91L`, padrão IIFE `GodotShader` com `module.exports` condicional): move `PORTADOS`, `uniformes`, `nomeDoShader`, `codigoDoShader`, `valorGlsl`, `uniformesDoCodigo`, `modoDoRender`, `billboardDoCodigo`, `classificarShader` e `materialDeShader` (recebendo `valorDe` e `priority` do importador; `recurso`/`valorDe` permanecem em `godot_import.js` por atenderem também materiais padrão e `trail3d`).
  - `web/godot_import.js` (`494L` → `~375L`): importa `GodotShader` (Node `require("./godot_shader.js")` / browser `GodotShader`) e mantém `classificarShader: shaderMod.classificarShader` no retorno público.
  - `web/shell.html`: inclui `<script src="godot_shader.js"></script>` antes de `godot_import.js`.
- **Prova de mutante:**
  - Mutante em `src/vfx_json_curve.c` (ex.: omitir verificação de ordenação `t <= prev_t` ou `stops_at`) morto por `test_curve` / `test_vfx_json`.
  - Mutante em `web/godot_shader.js` (ex.: quebrar `modoDoRender` `blend_add` ou `classificarShader`) morto por `js_test_godot_shaders` / `js_test_godot_import`.

### Lote 3 — Extrair Submódulos da UI (`web/painel.js` e `web/app.js`)
- **Rota:** `refator` / `js` — Maker `GPT-6.2 Sol (high)` (ou `Hydrogen (high)`) + Checker `GPT-6.2 Astra (high)` (1 turno `-s read-only`).
- **Escopo de arquivos:**
  - **Novo** `web/painel_uniforms.js` (`~110L`): move de `web/painel.js` o bloco coeso de uniforms/erro/tira (`controlesShader`, `controleUniform`, `paraHex`, `deHex`, `enviarUniform`, `definirUniform`, `marcarCampo`, `camadaDe`, `limparTira` e bindings `#fecharTira` / `#capturar`).
  - `web/painel.js` (`491L` → `~385L`): mantém `DICAS`, `montarPainel`, foco, parâmetros do esquema, curva/gradiente e chamadas para `controlesShader`/`marcarCampo`.
  - **Novo** `web/app_entrada.js` (`~120L`): move de `web/app.js` a camada de controle de entrada/teclado/foco e ciclo de boot (`ACOES_DE_TECLA`, `teclaEmPainel`, `isolarTeclasDoCanvas`, `aoTeclar`, `aoPressionarTab`, `monitorarCliques`, `despacharRemontagem`, `aoSoltarMouse`, `ligarMonitorCliques`, `ligarControles`, `acompanharQuadro`, `descobrirTexturas3d`, `iniciar`).
  - `web/app.js` (`479L` → `~360L`): mantém estado global (`efeito`, `salvo`, `ARQUIVO`, `selecionada`, `trocasEmVoo`, `efeitoDoPainel`, `cliqueAtivo`, `tabAtivo`, `remontagemPendente`), `aplicar`, `irPara`, `novo`, `salvar`, `importarGodot`, `aoMudarEmDisco`, `acoesDaTimeline` e `selecionar`.
  - `web/shell.html`: adiciona `<script src="app_entrada.js"></script>` após `app.js` (antes do script inline que chama `isolarTeclasDoCanvas(window)`) e `<script src="painel_uniforms.js"></script>` após `painel.js` (ou antes, garantindo `limparTira`/`marcarCampo` definidos antes de qualquer disparo).
  - Atualizar listas explícitas nos harnesses `vm`:
    - Carregam `app.js` sem `painel.js`: `tests/test_low_c.js`, `tests/test_novo_restaura.js` → incluir `app_entrada.js` após `app.js`.
    - Carregam `app.js` e `painel.js`: `tests/harness_fila.js`, `tests/test_edicao_viva.js`, `tests/test_palco_tira.js`, `tests/test_ui_3d.js`, `tests/test_ui_navegacao.js` → incluir `app_entrada.js` após `app.js` e `painel_uniforms.js` após `painel.js`. (`tests/test_ux_lote2.js` lê `web/shell.html` dinamicamente.)
- **Prova de mutante:**
  - Mutante em `web/painel_uniforms.js` (ex.: omitir `limparTira()` antes de trocar `img.src` ou quebrar `marcarCampo`) morto por `js_test_palco_tira` / `js_test_ui_navegacao`.
  - Mutante em `web/app_entrada.js` (ex.: remover filtro `!teclaEmPainel` em `isolarTeclasDoCanvas` ou `tabAtivo` em `aoPressionarTab`) morto por `js_test_ui_navegacao` / `js_test_ux_lote2`.

---

## 4. Critérios de Aceite e Portão Verde (por Lote)
1. Todos os 6 arquivos-alvo e os 6 módulos extraídos com `<= 420L` (nenhum remanescente >= 450L; harnesses `vm` apenas vinculados permanecem `<= 500L`), funções `<= 30L`, `<= 4` parâmetros.
2. Comandos com `exit 0` na árvore final de cada lote:
   - `cmake --workflow --preset desktop && cmake --workflow --preset web`
   - `python tools/check_rules.py` (`0 violações, 0 exceções usadas`)
   - `python tests/test_git_check.py`
3. Revisão estática Read-Only de 1 turno pelo `@checker` após o portão verde de cada lote antes do commit.
