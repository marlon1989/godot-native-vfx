# Lote 2: Ergonomia de Camadas, Gradiente, Cache de Shaders e Reimportação Godot

## 1. Contexto e Evidência (Auditoria QA Edge e Criação de `fogos_artificio.json`)
- **Workstream:** `qa-edge-ui-e-paridade-editor-v020`
- **Rota:** `js` (`standard_feature_coder`) — Maker `GPT-6.2 Sol (high)` via `tools/dispatch.ps1` (toca `> 2` arquivos: `web/painel.js`, `web/timeline.js`, `web/gradiente.js`, `web/carga_shaders.js`, `web/app.js`, `web/efeito.js`, `web/shell.html` + testes); Checker `GPT-6.2 Astra (high)` (`gate_judge_auditor`, `-s read-only`, `-MakerEng 59`).
- **Fricções Observadas na Criação de `vfx/fogos_artificio.json` e Navegação de `AoE01.tscn`:**
  1. **Camadas sem nome:** Em `AoE01.tscn` e `fogos_artificio.json`, camadas repetidas aparecem apenas como `0 · particles`, `1 · particles`...
  2. **Sem campo `start` no inspetor e `min > max` punitivo:** `start` só muda arrastando na timeline; em faixas `0..0` (como `gravity`), elevar `min` antes de `max` é recusado pelo runtime (`min maior que max`).
  3. **Gradiente sem leitura numérica de alfa e sem botão de apagar parada:** `web/gradiente.js:99-124` só tem `<input type="range">` e remoção só por clique direito.
  4. **Re-fetch de shaders em toda edição estrutural:** `web/carga_shaders.js:29` busca e recarrega todos os shaders da cena em cada edição estrutural.
  5. **Sem Duplicar camada, Desfazer/Refazer visível ou reimportação Godot sob outro nome:** `Ctrl+Z` não atua dentro de inputs e `importarGodot()` bloqueia se `vfx/<id>.json` já existe.

## 2. Requisitos Técnicos e Contrato
1. **Rótulo opcional `name` em camadas sem alterar `ORDEM_DAS_CHAVES` (`web/painel.js`, `web/timeline.js`):**
   - **Manter `ORDEM_DAS_CHAVES` (`web/efeito.js:3`) inalterado:** As fixtures `tests/fixtures/6g/import_Prefabs_AoE01.json:55` e `6h/srgb/import_Prefabs_AoE01.json:53` já contêm `"name"` na posição canônica alfabética atual; alterar `ORDEM_DAS_CHAVES` quebraria `tests/test_godot_linear.js:117,126`.
   - Expor campo de texto `name` opcional nos `camposEstruturais` (`painel.js`; string vazia após `.trim()` deleta a chave) e exibir `i + " · " + (camada.name || camada.type)` no `summary` do `#painel` e no rótulo/barra da `#timeline`. (`src/vfx_json.c` já ignora chaves extras.)
2. **Campo `start` no inspetor e edição coordenada de faixas `min/max` (`web/painel.js`):**
   - Adicionar campo numérico `start` (respeitando o domínio do parser `src/vfx_json.c:451` e `src/vfx_json_layer.c:19,45`: inteiro em `[0, 1e6]`, `start < end` quando `end` existir, e limites de `start + life` quando sem `end`) via `editar(...)`; se o runtime recusar, restaurar tanto o campo no painel quanto a barra na `#timeline`.
   - Em `faixa()` (extraindo helper para manter `<= 4` parâmetros e `<= 30L`), ao cruzar `min > max` ou `max < min`: enviar ao `vfx_set_param` primeiro o extremo que alarga a faixa (`max = v` antes de `min = v` se `min` subiu; `min = v` antes de `max = v` se `max` caiu), gravando ambos numa única edição viva/histórico, revertendo ambos no runtime e objeto se qualquer chamada falhar, e **relendo os 4 controles (`range`/`number` de `min` e `max`)** a partir do modelo após sucesso ou rollback. (Chamadas isoladas em `tests/test_set_param.c` seguem recusando `min > max`.)
   - Diferenciar a dica de `duration` dentro de `trail` (ex.: `duração da fita (frames)`).
3. **Alfa numérico e botão `"remover parada"` em `web/gradiente.js`:**
   - Adicionar `<input type="number" min="0" max="255" step="1">` sincronizado com `ed.alfa` e botão `"remover parada"` usando a **mesma regra do clique direito** (`web/paradas.js:23`: permite remover `2 → 1` e desabilita/impede apenas quando `ed.p.length <= 1`), atualizando seleção e alfa numérico após remover.
4. **Cache seletivo de shaders por nome com invalidação via SSE (`web/carga_shaders.js`, `web/app.js`):**
   - Cachear `shadersEmCache[nome] = fonte` somente após `Module.ccall("vfx_load_shader", "number", ["string", "string"], [nome, fonte])` retornar `0` **na geração vigente** (`minha === geracaoShaders`). Se `vfx_load_shader` retornar `!= 0`, não cachear para permitir nova tentativa.
   - Em cache hit, não chamar `fetch` nem `vfx_load_shader`; em SSE `"shaders/<arquivo>.fs"` (`web/app.js:217`), invalidar apenas o shader alterado (`invalidarShader(nome)`), preservando as regras de concorrência testadas em `tests/test_maquina_shaders.js`.
5. **Duplicar camada, Desfazer/Refazer reativos e Reimportar Godot (`web/timeline.js`, `web/app.js`, `web/fila.js`, `web/historico.js`, `web/shell.html`):**
   - Na `#timeline`, adicionar botão `⎘` por camada para duplicar (`JSON.parse(JSON.stringify(camada))`) logo após `i` (`editar`).
   - Adicionar botões `"Desfazer"` (`#desfazer`) e `"Refazer"` (`#refazer`), atualizados via `atualizarBotoesHistorico()` sempre que a pilha mudar (`empilharEstado`, `andarAgora`, `limparHistorico` — e não apenas em `montarTimeline`, evitando atraso de `disabled` durante `fila.js`/`irPara()`).
   - Em `importarGodot()` (`web/app.js:195-213`), se `id + ".json"` já existir em `nomes`, pedir `prompt(...)`, tratar `null` (preservando documento e tira atuais), validar com `NOME_VALIDO` e colisão em `nomes`, gravar o novo nome em `objeto.id` **antes de serializar**, e confirmar `ARQUIVO = novoNome + ".json"` **somente após `irPara()` retornar `true`** (evitando associar `ARQUIVO` ao nome novo se o runtime recusar ou `abrir()` em voo vencer).

## 3. Testes e Prova de Mutante (TDD Red-Green-Revert)
- **`tests/test_editor.js` & `tests/test_godot_linear.js`:** Edição/omissão de `name`, estabilidade byte a byte de `6g` (`import_Prefabs_AoE01.json` inalterado).
- **`tests/test_maquina_shaders.js`:**
  - Com dois shaders `A` e `B`: segunda carga faz `0` `fetch` e `0` `vfx_load_shader` para ambos;
  - SSE real de `shaders/A.fs`: `1` `fetch` e `1` `vfx_load_shader` para `A`, `0` para `B`;
  - Falha `vfx_load_shader != 0` para `A` não entra no cache e volta a carregar na tentativa seguinte; cargas concorrentes preservam regra vigente.
- **Novo `tests/test_ux_lote2.js` (Node `vm`):**
  - Faixa `min/max`: nos dois sentidos de cruzamento, testar os 4 controles, conferindo chamadas ao runtime em ordem válida, rollback na falha da segunda chamada, atualização dos 4 controles e 1 única entrada no histórico;
  - `start` válido e recusado (`start >= end` ou `> 1e6`) restaurando painel e barra da timeline;
  - `gradiente.js`: alfa numérico ↔ slider, remoção `2 → 1` pelo botão `"remover parada"`, bloqueio em `1`, atualização da seleção e alfa numérico;
  - Botões `#desfazer`/`#refazer` em `editar → desfazer → refazer` (inclusive após edição viva e troca de documento), verificando `disabled` a cada passo;
  - Duplicação de camada independente; `importarGodot()` com colisão gravando novo `objeto.id` e destino `ARQUIVO` no `Salvar` seguinte, além de recusa do runtime, cancelamento (`null`), nova colisão e abertura concorrente preservando estado.
- **Mutantes obrigatórios (mortos pelos testes novos sozinhos):**
  - Mutar `carga_shaders.js` cacheando mesmo com `vfx_load_shader != 0` ou invalidando `B` junto com `A`;
  - Mutar `faixa` omitindo reler os 4 controles ou enviando `min` antes de `max` ao subir `min`;
  - Mutar `importarGodot()` gravando `ARQUIVO` antes de `irPara()` ou deixando `objeto.id` antigo.

## 4. Limites e Portão Verde
- `tools/check_rules.py`: funções `<= 30L`, arquivos `<= 500L` (`web/painel.js` hoje em `415L` — extrair helpers se necessário), `<= 4` parâmetros (`faixa()` já tem 4 params!).
- `tests/test_exports.py`: todo `<script>` em `web/` carregado em `web/shell.html`.
- Portão: `cmake --workflow --preset desktop && cmake --workflow --preset web` + `python tools/check_rules.py` + `python tests/test_git_check.py` (`exit 0`).
