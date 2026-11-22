---
type: Decision
title: "Editor Web, Importador Godot, Servidor local e Shaders .fs: invariantes de concorrência, importação e contratos"
tier: semantic
applies_to: ["web/**/*.js", "server/serve.py", "shaders/*.fs"]
paths: ["web/abertura.js", "web/app.js", "web/app_entrada.js", "web/carga_shaders.js", "web/edicao_viva.js", "web/efeito.js", "web/fila.js", "web/historico.js", "web/painel.js", "web/painel3d.js", "web/painel_uniforms.js", "web/timeline.js", "web/paradas.js", "web/curva.js", "web/gradiente.js", "web/faixa.js", "web/godot_tscn.js", "web/godot_shader.js", "web/godot_camera.js", "web/godot_glow.js", "web/godot_prefab.js", "web/godot_import.js", "server/serve.py", "shaders/*.fs"]
enforced_by: none
abstract: "Editor: geração/documento descartam respostas superadas, fila serializa edições, só Salvar grava; importador Godot falha alto; servidor valida SAVE_PATH sem URL-decode; .fs sem #version, runtime injeta u_time."
summary: "Consolida decisões extraídas de comentários de web/, server/serve.py e shaders/*.fs (auditoria 2026-11-20): máquina de geração, fila, histórico, painéis, editores de parada, importador .tscn, prefabs, servidor e contrato dos .fs. Débitos: DESC-010..016."
evidence_count: 6
supporting_sessions: [2026-11-21-02, 2026-11-21-03, 2026-11-21-04, 2026-11-22-01, 2026-11-22-02, 2026-11-22-03]
valid_from: 2026-11-20T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: [decisions/0002-rollback-de-abertura-encadeada.md]
cites: [decisions/0001-stack-architecture.md, decisions/0002-rollback-de-abertura-encadeada.md, gotchas/escrita-apos-await-sem-guarda-de-geracao.md, gotchas/emscripten-glfw-window-keydown-ui.md, tasks/issues-desculpas.md]
cited_by: []
---

# Editor Web, Importador Godot, Servidor local e Shaders `.fs`

## Status
Aceito. Registro retroativo das decisões que viviam em comentários de `web/`, `server/serve.py` e `shaders/*.fs` (removidos pela catraca `no-comments`). O rollback de `abrir(c)` sobre `abrir(b)` já está em `0002`; aqui entram os mecanismos que o sustentam. Os marcadores `#12`, `M2`, `M2b` e `N1` dos comentários originais vêm do contrato de concorrência do editor (última requisição vence; fila de edições; `trocasEmVoo`).

## Decisão

### 1. Estado, geração e abertura (`app.js`, `abertura.js`, `carga_shaders.js`)
- Scripts clássicos compartilham globais (`efeito`, `salvo`, `ARQUIVO`, `selecionada`) na ordem de `shell.html`; sem bundler nem ESM.
- Estado único em `efeito`. Edições vivas vão ao runtime e ao objeto; estruturais recarregam o JSON canônico (`vfx_load_json` preserva o frame); só Salvar faz `PUT`; o undo guarda textos JSON depois de uma pausa na edição viva. Resultado: paridade determinística com o C e diffs mínimos, sem salvar por acidente.
- `geracao` (efeito) e `geracaoShaders` (`carga_shaders.js`) são contadores separados: invalidar um não cancela o outro. Última requisição vence. `documento` é monotônico e descarta edições enfileiradas de documentos anteriores; `novo()` e `importarGodot()` o incrementam.
- JSON inválido ou recusado mantém o efeito anterior. Recarga superada não aplica, não exibe erro e não restaura.
- `emAbertura` guarda o snapshot anterior (`ARQUIVO`/`salvo`) depois que `abrir()` os sobrescreve, e é atribuído antes de `await aplicarTroca()`, a janela em que `ARQUIVO`/`salvo` já mudaram e o runtime ainda não validou. Quem termina, falha ou é superado por `novo()`/`irPara()` zera a posse. `restaurarAbertura(..., reaplicar)` reenvia o efeito anterior ao runtime, porque o `abrir` superado pode já ter chamado `vfx_load_json`; `ultimoErro` sobrevive ao restauro.
- `trocasEmVoo` (`N1`) conta `aplicarTroca` (`abrir` e `irPara`) e `salvar()` exige `trocasEmVoo === 0`; assim nunca se grava em disco um `efeito` que o runtime não aceitou. `salvo = texto` antes do `await fetch(PUT)`, para o eco SSE do próprio salvamento não causar recarga espúria.
- `efeitoDoPainel` (`null` antes do primeiro `aplicar(true)`) identifica o efeito que o DOM exibe; `mudar` e `enviarUniform` descartam edição se `efeitoDoPainel && efeito !== efeitoDoPainel`.
- `aplicar(completo, opcoes)` devolve `false` se superada ou recusada. `carregarShaders()` roda antes de `vfx_load_json`: falha de fetch preserva o efeito anterior no runtime.
- `irPara` captura `abrindo = emAbertura` antes de avançar `geracao`, sincroniza `#efeitos.value = ARQUIVO` antes (um `abrir` superado não chega ao seu bloco de ressincronização), devolve `false` sem reverter se foi superado e, ao concluir, restaura `ARQUIVO`/`salvo` de `abrindo`. `prepararImportacao` captura ou reaproveita `emAbertura` antes de importar.
- `novo()` cria o efeito só em memória, reverte estado/UI se `aplicar` recusar, captura `minha = ++geracao` antes de `await listarEfeitos()` e `antes = emAbertura || {...}` (rollback ao estado pré-`abrir`).
- `aoMudarEmDisco` captura o erro de `carregarShaders()` no hot-reload de `.fs` (404 mantém o shader anterior com erro na barra) e compara `canonico(disco) === salvo` para ignorar eco SSE e toque sem mudança. `buscarShaders` superada devolve `cargaDeShaders` sem chamar `vfx_load_shader`, propagando o erro da carga mais nova.
- `NOME_VALIDO` força minúsculas e bloqueia nomes de dispositivos Windows (`CON`, `NUL`...), espelhando o servidor (NTFS sem diferenciar caixa).
- `selecionar(i, rolar)` só rola com `rolar = true` (clique na timeline rola; `<summary>` no painel não desloca a rolagem do usuário). `deslocar` atualiza `selecionada` dentro de `editar(...)`; `adicionar` lê `efeito.layers.length - 1` depois do `push` dentro de `editar(...)`.
- `ACOES_DE_TECLA.salvar` faz `document.activeElement.blur()` antes de `salvar()` para confirmar valor pendente. `isolarTeclasDoCanvas` embrulha `window.addEventListener` e filtra captura de `keydown`/`keypress`/`keyup` fora dos painéis, para o GLFW/Emscripten não cancelar `Tab`/`Backspace` nem interceptar `t` (ver `gotchas/emscripten-glfw-window-keydown-ui.md`).

### 2. Fila, edição viva e histórico (`fila.js`, `edicao_viva.js`, `historico.js`)
- `filaDeEdicoes` serializa edições numa cadeia de promises (`M2`, `M2b`): a falha de uma não apaga uma anterior válida e o undo vê a entrada já empilhada. `editar` fecha a edição viva dentro da fila e `editarLeve` registra a viva dentro da fila, para o snapshot refletir edições em voo.
- `vivasEmVoo` acumula ajustes vivos durante uma edição assíncrona para reaplicá-los sobre o objeto restaurado se a estrutural falhar. `mudar` recebe `pilha` para separar entradas estruturais de vivas; `doc = documento` é capturado ao enfileirar (edição pendente fica obsoleta se o efeito trocar) e `empilharEstado` só roda com `doc === documento`.
- `base` é lida logo depois de `mudanca()`, que é síncrona (nenhuma viva começa no meio dela), para detectar viva iniciada durante `await aplicar`. No rollback, `pendente = antes` se `pendente !== base`.
- `fecharNaFila` encadeia `fecharEdicaoViva` na fila com `.catch` silencioso: espera a edição em voo e impede que uma rejeição trave as seguintes.
- Debounce `PAUSA_DA_EDICAO_VIVA` (400 ms): arrastos contínuos viram 1 entrada de undo, com snapshot pré-mudança na primeira alteração.
- `andarHistorico` só move estado entre pilhas depois de aplicar com sucesso, trava reentrância (`ocupadoHistorico`) e entra na fila (`M2b`). `andarAgora` roda na vez da fila (a estrutural anterior já gravou o snapshot), decide o avanço da pilha comparando o JSON final com o topo (não o retorno de `irPara`) e, durante `abrir` em voo, fecha a viva com `abrindo.documento`/`abrindo.efeito`.

### 3. Modelo e serialização (`efeito.js`)
- `ORDEM_DAS_CHAVES` fixa a ordem canônica (2 espaços; `type`/`start` antes de `duration`; `width` antes de `duration`); arrays sem objetos (curvas, gradientes, vec3) ficam em uma linha. `canonico()` reserializa texto externo antes de comparar (sem falso "não salvo" por indentação ou ordem).
- `camadaPadrao()` usa o primeiro `folha`/`shader` disponível para passar na validação do C; `screen` padrão omite `shader` (tremor puro).
- `fimDigitado` remove `end` se vazio e repassa o número sem validar faixa: a regra `(start, 1e6]` fica no parser C (fonte única).
- `temSeguir` restringe `follow` a `particles3d`/`trail3d` (o parser recusa em 2D; ausente = ligado). `definirSeguir` grava `follow: false` ao desmarcar e `delete camada.follow` ao remarcar (texto idêntico ao original quando ligado).
- O histórico guarda strings JSON imutáveis (máx. 100). `digitando(alvo)` preserva `Ctrl+Z`, espaço e setas em campos de texto/número; `controle(alvo)` impede espaço/setas globais em `INPUT`/`SELECT`/`TEXTAREA`/`BUTTON`.

### 4. Painéis e timeline (`painel*.js`, `timeline.js`)
- Sliders e uniforms são edições vivas (`vfx_set_*`); os demais controles passam por `editar`/`editarLeve` (sem recarga completa ao arrastar). `CURVAS_DE_PARTICULA` exclui `life` e `angle` (o parser recusa). `DICAS` guarda unidades no JS (`vfx_schema_json` não as traz).
- `montarPainel` preserva `scrollTop`, foco e seleção. `restaurarFoco` observa `blur` com `confirmarValorPendente` (definir `.value` por JS não dispara `change`). `secaoDaCamada.ontoggle` ignora a alternância quando `sec.open === (selecionada === i)` (evita laço com `abrirSecoes`).
- `ligarPar` relê `lerAtual()` depois de tentar alterar, mostrando o valor realmente aceito. `campoSeguir` marca o checkbox quando `camada.follow !== false`. `screen` inclui a opção `""` de shader; trocar de shader remove `camada.uniforms`. `corDoFlash` usa `<input type="color">` + slider de alfa `0..255` (o seletor nativo não tem alfa).
- `parametroPadrao` preenche `{min, max}` omitidos a partir do esquema antes de escrever uma subpropriedade. `definirCaminho` remove `length_seconds` ao editar `length` (o `vfx_load_json` dá precedência a `length_seconds`).
- `recusouRuntime()` detecta recusa pelo prefixo `/^set_(param|uniform)\(/` de `vfx_last_error()`, distinguindo recusa real (inclusive repetida) do aviso de degradação float.
- `painel3d.js`: campos 3D ficam fora do esquema escalar e passam pela fila. `vetor3d` valida `direction` com `Math.fround(Math.fround(x) ** 2) > 0` (mesmo teste de comprimento ao quadrado em 32 bits do parser). `particles3d` usa HDR em `color` e paradas `#hex` em `color_ramp` (`vec_in` HDR vs `gradient_from` hex em `vfx_json3d.c`).
- `painel_uniforms.js`: `@range` vira slider+número e `@color` vira seletor `vec3` `[0..1]`. `alvo = { camada, shader }` descarta envio se camada ou shader mudou. `@color` ausente = `[0, 0, 0]`, `@range` ausente = `0`, como a GPU antes da primeira edição. `enviarUniform` empacota `Float32Array` em `Uint8Array` para `ccall(..., "array")`.
- `timeline.js`: `inicioDaCamada` usa `0` sem `start`. `fimSemEnd` calcula a duração visual a 60 fps por tipo (`flipbook`, `flash`, `particles`, `particles3d` `one_shot` por `start + life*(2 - explosiveness)` vs contínua). `ligarArrasto` adia `acoes.mover` para `pointerup` (clique sem arrasto seleciona; `pointercancel` restaura).

### 5. Editores de parada, curva, gradiente e faixa
- `paradas.js`: 1..16 paradas com `t` estritamente crescente em `[0, 1]`, funções puras que devolvem novas listas, `t` arredondado a 3 casas (`Math.round(t * 1000) / 1000`). Espelha o parser C (`src/vfx_json_curve.c`), preserva snapshots para cancelar/desfazer e evita ruído de ponto flutuante nos diffs; custo: resolução `0.001`.
- `curva.js`/`gradiente.js`: apagar ponto/parada ou editar cor/alfa/intensidade durante um arrasto confirma o arrasto (`ed.i = -1`), e `aoMudar` só dispara no commit (soltar/apagar/trocar), sem mutar a lista recebida; `curva.js` expande dinamicamente o eixo vertical ao arrastar fora dos limites (até `±1e6`, restaurando `ed.fAntes` em `pointercancel`) e suporta zoom vertical em `onwheel` sem cortar pontos existentes. Evita `onpointerup` duplicado e `onpointercancel` revertendo edição já confirmada.
- `faixa.js`: ao cruzar os extremos, `cruzarFaixa` atualiza primeiro o extremo oposto e depois o arrastado, com rollback do primeiro se o segundo falhar: alarga antes de fechar, mantendo `min <= max` entre chamadas de `enviarParametro`.

### 6. Importador Godot (`godot_*.js`)
- Módulos puros, sem DOM nem `fs`, que recebem dependências (`ler`, `mundo`, `subDe`, `importarTscn`) por parâmetro: o mesmo código roda no navegador e em testes Node, sem bundler nem dependência circular com `godot_import.js`.
- `godot_tscn.js`: `saldo(s)` soma +1 por string aberta; continuações em `secoes()` concatenam `bruta` sem `trim()` (preserva a indentação do `code = "..."` multilinha); literais `&"..."` são `StringName`.
- `godot_shader.js`: `billboard: "particles"` exige `INV_VIEW_MATRIX` dentro de `void vertex`; VisualShader é classificado pelo conjunto exato de `uniform`s declarados e falha se desconhecido (sem mapear em silêncio para `godot_scroll`/`godot_dissolve`).
- `godot_camera.js`: escolhe a última `Camera3D` com `current = true` (ou a primeira); `target` a `DISTANCIA = 15` ao longo de `-coluna 2` da base row-major; `FOV_PADRAO = 75`; 12 dígitos sem `-0`; erro para projeção não perspectiva, `keep_aspect != 1` ou rolagem (`|b[3]| > 1e-4`). Nunca câmera torta em silêncio.
- `godot_glow.js`: defaults explícitos do Godot 4.7.2 (`environment.cpp/.h`, `glow_blend_mode` padrão `1`); só `glow_blend_mode == 0` (aditivo) é aceito e qualquer propriedade não portada fora do padrão (`glow_strength`, `glow_bloom`, `glow_normalized`, `glow_map`, soft light) lança erro, pois o Godot omite valores padrão no `.tscn`.
- `godot_import.js`: `COR_PADRAO` `[0,0,0,1, 1,1,1,1]`; `Curve._data` em stride 5; `scale_curve` por amostragem adaptativa que preserva os nós da Bézier e refina no maior erro até 16 paradas; `vertex_srgb = true` assume `color_space: "linear"`; `lifetime_randomness` vem do `ParticleProcessMaterial`, não do nó; `Transform3D` em 12 floats row-major, ignorando o transform da raiz do efeito principal e limpando com `toPrecision(12)`, enquanto `camadasDaInstancia` (`transformDaInstancia`) herda o `transform` da raiz do prefab instanciado (composto com o pai via `mundo`) quando a instância omite o seu e sobrescreve se defini-lo explicitamente; `indexarImports` + `ler.importados` resolvem `res://.godot/imported/*` para o `source_file` real em subpastas (falhando alto se ausente no mapa fornecido, mantendo `Textures/` apenas sem mapa); `turbulencia(pm)` falha alto em `turbulence_initial_displacement_min/max != 0` quando `turbulence_enabled === true`; `ProjectileMove.gd` move em `-Z` com `speed` padrão `10` e converte `delay_trails_start` (`speed_scale = 0 -> 1`) em deslocamento estático de `start`; só `GPUParticles3D`, `GPUTrail3D` e instâncias `.tscn` viram camadas, e shader externo sem `ler` lança erro.
- `godot_prefab.js`: `Muzzle/` segue o projétil (`follow: true`), o projétil encerra em `end = VOO` e `Impact/` nasce parado no ponto de contato, rotacionado por `RY180` exato (`[-1,0,0, 0,1,0, 0,0,-1]`, sem erro de `cos(Math.PI)`/`sin(Math.PI)`). `limpo()` rejeita `NaN`/`Infinity` (o `JSON.stringify` os mascararia como `null`). Prefab ausente/vazio e colisão de nomes depois do prefixo falham explicitamente, sem fallback nem renomeação silenciosa.

### 7. Servidor local (`server/serve.py`)
- `SAVE_PATH` exige minúsculas e não faz URL-decode (`%2e%2e` é rejeitado); `RESERVED` bloqueia dispositivos DOS (`con`, `nul`, `aux`, `prn`, `com1-9`, `lpt1-9`): protege contra colisão de caixa no NTFS e arquivos especiais do Windows.
- `translate_path` delega a limpeza de `../` a `super().translate_path()`. `_scan` ignora `FileNotFoundError` (corrida TOCTOU entre `glob` e `stat` derrubaria o watcher).
- O SSE envia `: ping\n\n` a cada 15 s, para detectar cliente desconectado por `OSError` sem vazar filas. `refuse_constant` rejeita `NaN`/`Infinity` no JSON (RFC 8259 estrito para o parser C).

### 8. Shaders `.fs`
- Nenhum `.fs` declara `#version`: `vfx_shader_build` injeta `#version 330` (desktop) ou `#version 300 es\nprecision mediump float;` (WebGL2).
- `u_time` é injetado pelo runtime (`elapsed / 60`, com `elapsed = frame - start` em 2D).
- `aberracao.fs` usa `max(c.a, max(r.a, b.a))` para a franja R/B sobre fundo transparente.
- `aura.fs` e `onda_choque.fs` escalam a UV por `vec2(16.0 / 9.0, 1.0)` (palco 16:9); `aura.fs` usa `sin(u_time * 6.2831853)`, período de 1 s compatível com o loop de 120 quadros.
- `godot_dissolve.fs` e `godot_scroll.fs` combinam `fragColor * colDiffuse` (quad usa `fragColor`; mesh usa `colDiffuse` com `fragColor` branco) e multiplicam por `u_hdr` (`8` em sRGB, `lin(cor)` em linear; `vfx_material3d.c`).
- Anotações `// @range` e `// @color` em `uniform` são o único comentário permitido e viram controles do painel.

### 9. Invariantes dos harnesses e oráculos de testes (`tests/*.js`, `tests/*.py`)
- Harnesses VM (`test_abertura.js`, `test_historico.js`, `test_maquina_shaders.js`, `harness_fila.js`) leem `shell.html` para carregar módulos `web/` na ordem da página sem lista paralela; `montarTimeline` é stubado após `timeline.js`, e `test_gestos.js` ajusta `x + 3` (`fillRect(x - 3, ...)`) e raio de `7 px` (`y < 16` na barra).
- Paridade WASM (`wasm_paridade.js`): executa `index.js` em escopo global (`var Module`) com `cwd` resolvendo `index.data`, compara com `parse_check` do build desktop (`0` aceita / `1` recusa com mensagem + `\n`) e valida que os JS entregues no build web correspondem a `web/` + `index.js`.
- Oráculos externos do importador Godot (`Projectile01` e curvas da demo, requerendo `sprites/demo`): caixa `Ground` (`origin.y = -1, scale.y = 0.1, size = 2`) resulta em topo `y = -0.9`; no `Projectile01`, `Impact/` fica em `Z = -21` (`ImpactParticlesBright` em `Z = -21,194093`), `BeamDark` termina no quadro `300` (`muzzle` em `48`, voo em `90`); `ParticleProcessMaterial` de faíscas mapeia `Curve_hxiss` (aceleração radial `4,501`) e `Curve_t2tgn` (amortecimento `15,95` em `8/15`); `delay` e `delay_trails_start` são arredondados por parcela para inteiros aceitos pelo parser C.
- Servidor, git e fixtures: SSE abre com `: ok`; gravação atômica usa temporário no mesmo diretório antes de `replace`; HTTP 413 mantém a conexão aberta até entregar a resposta e `Content-Length` aceita só dígitos ASCII (rejeitando `0xB2` Latin-1); `test_git_check.py` exclui `third_party/` e `sprites/demo/` validando `core.whitespace=cr-at-eol` sem `autocrlf`; `tools/regen_fixtures.js` opera somente-leitura sem `VFX_UPDATE_BASELINE=1`.

## Consequências aceitas
- Todos os débitos `DESC-010`..`DESC-016` e `DESC-026`..`DESC-027` foram quitados (`web/app.js` lê erro de shader sincronamente após `vfx_load_json`, `web/painel.js` expande faixa de slider, `web/painel_uniforms.js` + `vfx_shader_meta_for` omitem uniforms eliminados pelo driver quando `!cerr[0]`, `web/godot_prefab.js` calcula voo por interseção raio × OBB com fallback `90`, e testes JS usam `vm_harness.js` + `fetchControlado`).
