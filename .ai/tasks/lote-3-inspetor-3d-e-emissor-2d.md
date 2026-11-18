# Lote 3: Paridade do Inspetor Web com Recursos 3D (`particles3d`/`trail3d`) e Posição 2D

## 1. Contexto e Evidência (Teste Criando `fogos_artificio` do Zero pela UI)
- **Workstream:** `qa-edge-ui-e-paridade-editor-v020`
- **Rota:** `critico` + `js` — Contrato em `GPT-6.2 Astra (xhigh)`; Maker C99 (`src/vfx.h`, `src/vfx_params.c`, `src/vfx_json.c`/`src/vfx_json_layer.c`, `src/vfx_trail.c`, `src/vfx.c`) em `GPT-6.2 Astra (xhigh)` via `tools/dispatch.ps1`; Maker UI (`web/painel.js`, novo `web/painel3d.js`, `web/gradiente.js`, `web/shell.html`, `web/efeito.js`, `web/app.js`) em `GPT-6.2 Sol (high)`; Checker `GPT-6.2 Astra (xhigh/max)` (`gate_judge_auditor`, `-s read-only`, `-MakerEng 65`).
- **Limitações Observadas ao Criar `fogos_artificio.json` Exclusivamente pela UI:**
  1. **`particles3d` subexposto na UI:** O inspetor atual exibe apenas **11 grupos numéricos correspondentes a 16 slots** de `src/vfx_params.c:27` (além de `end` e `follow`), ocultando `one_shot`, `direction`, `gravity`, `color`, `color_ramp`, `alpha_curve`, `emission` (`shape`, `radius`, `extents`) e `material` (`texture`, `blend`, `billboard`, `cull`, `priority`), já suportados por `src/vfx_json3d.c`.
  2. **`trail3d` subexposto na UI:** Embora `src/vfx_json3d.c:429-446` suporte `texture`, `scroll`, `color_ramp`, `curve` (largura), `use_red_as_alpha`, `billboard` e `priority`, a UI só mostra `end`, `follow`, `life` e `length`.
  3. **Falta de posição `(x, y)` e `blend` em 2D:** Camadas 2D (`flipbook`, `particles`, `trail`) não têm deslocamento `(x, y)` e `particles` 2D não tem `blend` (`alpha`/`add`), impedindo foguete subindo + detonação no ápice pela UI.

## 2. Requisitos Técnicos e Contrato
### Parte A — Exposição de Recursos 3D já Existentes no Runtime (`web/painel3d.js`, `web/gradiente.js`, `web/app.js`, `web/shell.html`)
1. **Descoberta de texturas 3D relativas a `/sprites` (`web/app.js`, `web/painel3d.js`):**
   - Percorrer recursivamente `/sprites` em `Module.FS`, removendo o prefixo `"/sprites/"` para gerar caminhos relativos aceitos por `caminho_ok(..., ".png")` (`src/vfx_json_mat.c:12`, ex.: `"demo/Textures/Circle02.png"`).
   - Na opção visual `""` ("sem textura"), **remover a chave** (`delete obj.texture`) — nunca gravar `""` no JSON (`src/vfx_json3d.c:150,366` recusam string vazia).
2. **Controles de `particles3d` (`web/painel3d.js` registrado em `web/shell.html`):**
   - Emissão e movimento: checkbox `one_shot`, `direction` (`vec3` não-nulo, `src/vfx_json3d.c:272`), `gravity` (`vec3`, padrão Godot `[0, -9.8, 0]`), `emission.shape` (`point`, `sphere`, `sphere_surface`, `box`) com `radius` / `extents` (`>= 0`).
   - Material: `material.texture`, `material.blend` (`alpha` | `add`), `material.billboard` (`none` | `enabled` | `fixed_y` | `particles`), `material.cull` (`back` | `front` | `disabled`), `material.priority` (`-128..127`).
   - Aparência: `color_ramp`, `alpha_curve` (via `montarCurva`, `src/vfx_json3d.c:300`) e `color` (`[r, g, b, a]` com multiplicador HDR `>= 1` para glow).
3. **Controles de `trail3d` (`web/painel3d.js`):**
   - Expor `texture`, `scroll` (`vec2`, `src/vfx_json3d.c:444`), `color_ramp`, `curve` (largura via `montarCurva`), checkbox `use_red_as_alpha`, checkbox `billboard` (booleano em `trail3d`, `src/vfx_json3d.c:435`), e `priority` (`-128..127`).
4. **Suporte completo a rampas HDR em `web/gradiente.js` e preservação de `ORDEM_DAS_CHAVES` (`web/efeito.js`):**
   - **Manter `ORDEM_DAS_CHAVES` (`web/efeito.js:3-12`) inalterado** para chaves 3D já existentes (ordem alfabética atual preservada em `tests/fixtures/6g` e `6h`, validada por `tests/test_godot_linear.js:117`).
   - **Formato uniforme de rampa HDR em `web/gradiente.js` (`src/vfx_json3d.c:418,423`):** O parser C decide o formato da **rampa inteira** pela primeira parada (`"#hex"` vs `[r,g,b,a]` float com alfa em `[0, 1]`). Portanto, `montarGradiente`, `gradienteEm` e `adicionar`/`editar` em `web/gradiente.js` devem detectar se a rampa é HDR (`Array.isArray(paradas[0][1])`) e **preservar o formato vetorial `[t, [r, g, b, a]]` em todas as operações** (interpolar, inserir nova parada, editar alfa `[0..1]`, editar cor mantendo fator HDR `> 1`), nunca misturando strings hex com arrays na mesma rampa.

### Parte B — Extensão 2D: Posição `(x, y)` e `blend` em `particles`
5. **Layout de memória seguro e parser (`src/vfx.h`, `src/vfx_params.c`, `src/vfx_json.c` / `src/vfx_json_layer.c`, `web/painel.js`):**
   - **Teto `sizeof(VfxEffect) <= 217100` (`tests/test_linear_parse.c:203`):** Colocar `float x, y;` dentro dos membros da `union` (`VfxFlipbook`, `VfxParticles`, `VfxTrail`) — **nunca** em `VfxLayer` — e `VfxBlend blend;` em `VfxParticles`.
   - Em `src/vfx_params.c`, registrar slots relativos a cada membro (`x`, `y` em `flipbook_slots`, `particle_slots` e `trail_slots`), adicioná-los em `SCHEMA` e declarar `x` e `y` em `var DICAS = {...};` de `web/painel.js` (`tests/test_exports.py:66-74`).
   - Em `src/vfx_json.c` / `src/vfx_json_layer.c` (mantendo todos os `strcmp(type, ...)` em `src/vfx_json.c` por `tests/test_exports.py:45` e `src/vfx_json.c <= 500L`): ler `"x"` e `"y"` opcionais (`|v| <= VFX_LIMIT`, padrão `0`) em `flipbook`, `particles` e `trail`, e `"blend"` opcional (`"alpha"` | `"add"`, padrão `"alpha"`) em `particles`.
6. **Aplicação única no desenho (`src/vfx_trail.c`, `src/vfx.c`, `web/painel.js`):**
   - Em `draw_particles()` (`src/vfx.c:291`) e `draw_flipbook()` (`src/vfx.c`) e `vfx_trail_draw()` (`src/vfx_trail.c`), somar `(x, y)` **em um único ponto** ao centro de desenho (mantendo partículas simuladas em `vfx_sim_step` de `src/vfx_particles.c` em coordenadas locais para não dobrar para `(2x, 2y)`).
   - Em `draw_particles()` (`src/vfx.c:291`), envolver o desenho em `BeginBlendMode(BLEND_ADDITIVE)` / `EndBlendMode()` quando `p->blend == VFX_BLEND_ADD` (garantindo restauração antes da camada seguinte).
   - Expor `blend` (`alpha` | `add`) em `camposEstruturais` de `particles` (`web/painel.js`).

## 3. Testes e Prova de Mutante (TDD Red-Green-Revert)
- **`tests/test_exports.py`:** Verde com `<script src="painel3d.js">` em `web/shell.html`, `DICAS` em `web/painel.js` cobrindo `x`/`y`, e `strcmp(type, ...)` preservados em `src/vfx_json.c`.
- **`tests/test_linear_parse.c` & `tests/test_godot_linear.js`:** `sizeof(VfxEffect) <= 217100` e zero diff textual em `tests/fixtures/6g` (e `6h/srgb` carregado/validado em `test_linear_parse.c`, adicionando checagem textual de `6h/srgb` se necessário).
- **`tests/test_vfx_json.c`, `tests/test_particles.c`, `tests/test_trail.c`, `tests/test_sprite.c`, `tests/test_set_param.c`, `tests/test_reload.c`:**
  - Parsing de `x`, `y` (válidos e fora de faixa) nos 3 tipos 2D e `blend` em `particles`; comparação `vfx_set_param(i, "x"/"y", v)` vs recarga JSON para `flipbook`, `particles` e `trail`;
  - Render offscreen medindo deslocamento exato `(7, -3)` por eixo nos 3 tipos 2D comparando campo omitido vs `0`/`alpha` na mesma seed e frame;
  - Render de `particles` `"blend": "add"` seguido por uma segunda camada `particles` ou `trail` (dependente do blend alfa herdado, **não** `flipbook`) verificando soma aditiva na 1ª camada e ausência de vazamento aditivo nos pixels da 2ª camada;
  - `test_reload.c`: zero estado residual após carregar efeito sem `x`/`y`/`blend`.
- **Novo `tests/test_ui_3d.js` (Node `vm` + executável CTest `process.env.VFX_PARSE_CHECK`):**
  - Acionar todos os novos controles de `particles3d` (incluindo `alpha_curve`, `emission`, `color` HDR, `material.texture` relativo `"demo/Textures/Circle02.png"`, remoção para `""`, `material.billboard` enum) e `trail3d` (`texture`, remoção, `scroll`, `color_ramp`, `curve`, `use_red_as_alpha`, `billboard` booleano, `priority`) com valores distintos dos defaults;
  - Conferir caminhos/tipos/valores no JSON serializado e validar pelo `VFX_PARSE_CHECK` real;
  - Abrir `trail3d` com `color_ramp` HDR (`[t, [2.5, 1.2, 0.5, 1]]`), **inserir uma nova parada entre duas paradas HDR**, editar alfa e validar rampa homogênea `[t, [r, g, b, a]]` preservando `RGB > 1` no JSON e no `VFX_PARSE_CHECK`;
  - Exercitar seletor `blend` de `particles` 2D na UI.
- **Mutantes obrigatórios (mortos pelos testes novos sozinhos):**
  - Mutar `draw_particles()` em `src/vfx.c` removendo `BeginBlendMode(BLEND_ADDITIVE)` e mutante separado removendo apenas `EndBlendMode()` (morto pela camada seguinte herdando alfa);
  - Mutar remoção do offset `x`/`y` em cada um dos 3 tipos (`draw_flipbook` em `src/vfx.c`, `draw_particles` em `src/vfx.c`, `vfx_trail_draw` em `src/vfx_trail.c`);
  - Mutar `web/painel3d.js` omitindo gravação de um campo 3D (`material.billboard` ou `trail3d.billboard`) — morto por `test_ui_3d.js`.

## 4. Limites e Portão Verde
- `tools/check_rules.py`: funções `<= 30L`, arquivos `<= 500L` (`src/vfx_json.c` `492L` → helper de `x`/`y` em `src/vfx_json_layer.c` `57L`; `src/vfx_json3d.c` `498L` intocado; `web/painel.js` `415L` → módulo `web/painel3d.js`), `<= 4` parâmetros.
- Portão Verde obrigatório (`exit 0`):
  - `cmake --workflow --preset desktop && cmake --workflow --preset web`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
  - Revisão estática 1 turno (`-s read-only`) pelo `@checker` `GPT-6.2 Astra (xhigh)`.
