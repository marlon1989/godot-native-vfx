---
type: Concept
title: Histórico e Decisões Técnicas
pinned: false
tier: semantic
abstract: "Commits por fase, portões medidos, marcos das Fases 0-6H e T1-T4, e as decisões técnicas consolidadas, movidos do PROJECT_MEMORY.md."
summary: "Tier L2 do PROJECT_MEMORY.md: lista de commits, resultados do portão por marco, histórico de marcos e decisões técnicas (parser, cor linear, glow, prefabs, testes e roteamento). Texto movido sem reescrita em 2026-11-04."
applies_to: [architecture, history]
paths: ["PROJECT_MEMORY.md"]
enforced_by: none
evidence_count: 1
valid_from: 2026-11-04T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - concepts/architecture-overview.md
cited_by: []
---

# Histórico e Decisões Técnicas

## Commits e Portões
- **Repositório:** branch `master`, sem remoto. Commits: `d707b4a` (Fase 0), `4880a32` (Fase 1), `220c9e4` (Fase 2), `6653fce` (ignora `graphify-out/`), `69ab1f9` (Fase 3), `e18d974` (Fase 4), `cc7fdbc`..`3f9fc45` (Fase 5), `71cadf2` (6A), `83d369e` (6B), `262fbb1` (6C), `b5d8ef0` (6D), `b8a7f5f` (6E), `70b42ef` (6F, correção do `9906e53`), `4dc6449` (6G), `ab662a8` (LOW A, testes), `86814ad` (LOW B, linha da raiz, flash ímpar, erro de shader interno), `77b30f9` (LOW C, painel `end`/`follow`, recargas concorrentes, `fimDaCamada`), `1b16858` (LOW D, `sprites/testes` fora do pacote web), `af8a461` (memória), `ee73e18` (6H-H1), `5009a31` (6H-H2), `d0a95f4` (política de testes do usuário), `360c7a9` (6H-H3), `2243fb5` (T1–T4: Node obrigatório, fixtures LF, check_rules, referência Godot), `81730d0` (13 violações do check_rules corrigidas), `39bcb42` (split de test_godot_import.js), `0164ac0` (regra de roteamento por rota).
- **Portão após 6H-H3:** desktop 55/55 (JS em `js_*` separados), web exit 0 [measured: `gate-6h-h3-final.log`].
- **Portão após 39bcb42:** desktop 60/60, web exit 0 [measured: `gate-split.log`].
- **Portão em 6G:** desktop 38/38, web exit 0 [reported: saída do maker e do checker sobre a árvore do commit `4dc6449`].
- **Portão após LOW D (`1b16858`):** desktop 40/40, web exit 0 [measured: `gate-low-d2.log`, rodado depois do ajuste de comentário no CMakeLists].

## Histórico de Marcos
- **[2026-11-02] Marco 0:** Memória ai-memory v3.2 inicializada a partir do `PLANO_VFX.md`.
- **[2026-11-02] Marco 1 — Fase 0:** sprite desenhado no desktop e na web (WebGL2); `vfx.h` com a API. Commit `d707b4a`. Registro em `.ai/sessions/2026-11-02-01-fase-0-base-web.md`.
- **[2026-11-02] Marco 2 — Fase 1:** flipbook e flash; JSON com erro por linha e campo; recarga ao vivo por SSE. Commit `4880a32`. Registro em `.ai/sessions/2026-11-02-02-fase-1-flipbook-flash.md`.
- **[2026-11-03] Marco 3 — Fase 2:** partículas com mínimo, máximo e curva; RNG xorshift32 com seed por camada; captura da tira de PNG; painel gerado pelo esquema. Commit `220c9e4`. Checker: BLOCK com 2 MEDIUM (curvas aceitas e ignoradas; OOM na captura web), APPROVE na rodada 2.
- **[2026-11-03] Marco 4 — Fase 3:** shaders com cabeçalho por plataforma, sliders das anotações e erro de compilação na tela. Commit `69ab1f9`. Checker: três rodadas até APPROVE.
- **[2026-11-03] Marco 5 — Fase 4:** timeline, editores de curva e gradiente, salvar pela página (botão "Salvar" apenas). Commit `e18d974`. Checker: BLOCK com 1 HIGH e 4 MEDIUM, APPROVE na rodada 2. Registro em `.ai/sessions/2026-11-03-01-fases-2-a-4.md`.
- **[2026-11-03] Marcos 6A–6F — Fase 6 (demo do Godot em 3D):** 6A importador `.tscn` → JSON (`71cadf2`); 6B palco 3D com câmera e billboards, importação na página (`83d369e`); 6C partículas 3D com simulação em CPU e colisão no chão (`262fbb1`; BLOCK → APPROVE em duas rodadas); 6D materiais Visual Shader portados e meshes `.obj` (`b5d8ef0`; BLOCK → APPROVE em três rodadas); 6E movimento e rastro GPUTrail (`b8a7f5f`; BLOCK → APPROVE em duas rodadas); 6F glow e cor HDR (`70b42ef`; REJECT → REJECT → REJECT → APPROVE em quatro rodadas sobre o `9906e53`, que foi corrigido em vez de revertido).
- **[2026-11-03] Marco 6G — prefabs compostos:** o projétil compõe muzzle (quadro 0, segue o projétil) e impacto (quadro 90, parado); camadas ganham `end` e `follow`; `VFX_MAX_LAYERS` 16→32. Commit `4dc6449`. Checker: APPROVE na rodada 1, com três ressalvas corrigidas (teto de tamanho do `VfxEffect`, `fimDaCamada` respeitando `end`, função de teste acima de 30 linhas). [measured] os 8 prefabs e o `VFX_Sparks` carregam na página sem erro (Projectile01 com 23 camadas, Projectile02 com 24, duração 300) e geram a tira; a barra da timeline não foi conferida visualmente. Registro em `.ai/sessions/2026-11-03-04-fase-6g-prefabs.md`.
- **[2026-11-03] Marco 6 — Fase 5:** editor amigável (A), rastro (B), camada screen com shake e pós (C), efeitos impacto, aura e projétil (D), cada etapa com checker em APPROVE; depois, correções da tira e da aberração. Efeitos aprovados pelo usuário em `3f9fc45`. Registro em `.ai/sessions/2026-11-03-02-fase-5-rastros-tela.md`.

- **[2026-11-03/04] Lotes LOW A–D (pós-6G):** A `ab662a8` só testes (fronteiras de `start`/`end`, `test_nan` na imagem inteira, `test_hdr_dissolve`); B `86814ad` erro da raiz com linha real (scanner de chave de nível 1), `draw_flash` centralizado, erro de slot interno `__` na barra; C `77b30f9` painel com `end` (vazio remove a chave) e `follow` (só 3D), contador de geração em `abrir`/`carregarShaders`, `fimDaCamada` com `!== undefined`; D `1b16858` `sprites/testes` fora do pacote web. Checker APPROVE em cada lote; mutantes reproduzidos. Roteiro manual M1–M5 do lote C feito no navegador.

- **[2026-11-04] Fase 6H — fidelidade de cor:** H1 `ee73e18` pipeline linear (`color_space`), H2 `5009a31` glow do Godot 4.7.2, H3 `360c7a9` dupla conversão da cor da partícula. Referência: render do Godot 4.7.2 em modo filme, sem cenário. [measured] AoE01 q70 e q90 iguais ao Godot (cor e centroide ±1 px); q25 falha pela forma das faíscas (fora da 6H).
- **[2026-11-04] Plano de testes T1–T4 e regras:** `2243fb5` (Node obrigatório no CMake; fixtures LF e `regen_fixtures.js`; `check_rules.py`; oráculo do Godot em `tests/fixtures/godot_ref/aoe.json`), `81730d0` (13 violações corrigidas, sem exceções), `39bcb42` (split de `test_godot_import.js`), `0164ac0` (`.ai/_rules/model-routing.md`). Registro em `.ai/sessions/2026-11-04-03-testes-e-roteamento.md`.

## Decisões Técnicas
- **cJSON vendorizado** em `third_party/` (MIT, um único `.c`), fora do limite de 500 linhas por arquivo.
- **Parser não tolera valores fora de faixa:** `fps` em (0, 1000], `scale` > 0, `intensity` em [0, 10], `start` em [0, 1e6]. Motivo: conversão float→int/uchar fora de faixa é comportamento indefinido em C.
- **Recarga ao vivo por polling de mtime** (250 ms) no servidor, com SSE; no desktop, `GetFileModTime` a cada frame.
- **Testes de estado usam o efeito real:** asserções de "efeito antigo mantido" precisam falhar contra um mutante que zera o efeito (provado nesta fase).
- **Simulação de partículas re-executada do frame 0** em play, seek, loop, load e set_param; isso mantém a tira determinística por seed.
- **Erro de shader por slot, não global:** cada shader guarda o próprio erro de anotação e de compilação; `last_error` fica só para erros de JSON e parâmetro.
- **Tempo do shader vem de `elapsed` da camada,** nunca do relógio, para a tira ser reproduzível.
- **Objeto do efeito vive no JS na Fase 4:** edições estruturais reconstroem o JSON e chamam `vfx_load_json`; o fetch de shaders acontece antes, para o runtime não divergir da página.
- **Roteamento de subagentes:** `@maker` em `claude-haiku-5-5` e `@checker` em `claude-sonnet-5-5`, ambos com `effort: high`. Os arquivos ficam em `~/.claude/agents/` (globais). O `/model` da conversa não muda subagentes.
- **Costuras são onde o checker mais bloqueia:** plataforma Windows (RST ao fechar socket com corpo não lido, NTFS sem diferenciar maiúsculas, `long` de 32 bits), estado global compartilhado e limite de memória do wasm.

- **Editor em HTML/JS, não raygui** (Fase 5): o usuário preferiu melhorar a página a reescrever o editor.
- **Cópias de render texture sem mistura:** `rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD)` + `BLEND_CUSTOM`; `BLEND_ALPHA` eleva o alfa ao quadrado.
- **Cor HDR das partículas 3D divide por 8 no vértice** (`VFX_HDR_SCALE`), e os shaders multiplicam por 8: decisão do usuário, para o glow ter energia acima de 1. Custo medido: cores sem HDR ficam com 33 níveis (erro de até 4/255). O alfa não se divide.
- **Glow desligado por padrão** (`enabled` precisa ser `true`), como o contrato C-02 exige; `levels` somados num passe só (P-3); sem controle em tempo real (D-3), ajuste só pelo JSON.
- **Shaders internos do runtime usam o prefixo `__`** e ocupam slots separados dos 16 de usuário; o prefixo é recusado para shaders de usuário.
- **Auditoria por contrato** (`contrato-6f.md`, C-01..C-38, T-01..T-11): o checker reprovou o commit `9906e53` com HIGH e MEDIUM reproduzidos na GPU; a correção foi um patch, não uma reversão.
- **Tira do editor sobre o palco** (`vfx_capture_strip(every, 1)`): pós-processamento precisa de fundo opaco; com `on_stage = 0` a tira continua transparente. `vfxcore` depende de `stage`.

- **`start` fracionário segue recusado no parser;** o importador arredonda com `Math.round` antes de emitir (`quadros()`). `start + life > VFX_LIMIT` (`1e6`) é validado em `src/vfx_json_layer.c` (`particles`, `particles3d`, `trail3d`).
- **`follow` só existe em `particles3d` e `trail3d`;** remarcar remove a chave (ausente = `true`), para o round-trip não ganhar chave redundante. `end` vazio remove a chave, nunca grava `0`.
- **Recargas concorrentes:** a última requisição vence, por contador de geração (`geracao`, `geracaoShaders`) com guarda depois de cada `await`. `novo()` e `importarGodot()` ainda não incrementam o contador (`shortcut:`).
- **Pacote web sem `sprites/testes`:** `--exclude-file` vai via `SHELL:` em `target_link_options`, porque o CMake deduplica tokens repetidos sem ele.
- **Referência de cor = Godot real, sem cenário:** Godot 4.7.2 (instalado em `C:\Users\marli\OneDrive\Documentos\Godot_v4.7.2-stable_win64`) em `--write-movie`, com `tools/godot_ref/Run.gd` disparando `play_particles`. Chão, névoa volumétrica e céu ficam fora (a névoa escurecia o efeito); fundo igual ao palco (24,24,32, energy 1).
- **Modo linear só por efeito** (`color_space: "linear"`, emitido pelo importador): efeitos 2D das Fases 0–5 seguem srgb, byte a byte iguais; camadas 2D são recusadas em linear.
- **Cor da partícula no Godot passa por duas conversões** (`color_value : source_color` + `vertex_color_is_srgb`); a nossa usa `u_hdr = s2l(clamp(cor,0,8))` por camada, vértice só com a rampa, teto 65504 (máximo do half float) no tint.
- **Glow segue o Godot 4.7.2** (não 4.4): soma em linear antes do tonemap; padrões de `glow_levels` [0,0.8,0.4,0.1,0,0,0], `intensity` 0.3; `threshold`/`scale` = smoothstep sobre o pixel borrado.
- **Composição de prefabs 6G** (`web/godot_prefab.js`): o projétil compõe muzzle e impacto; o tempo de voo de 90 quadros é fixo (`shortcut:`, sem colisão física). Camadas com `end` (ausente = nunca) e `follow` (padrão `true`; `false` ignora `motion.velocity`). Limite de camadas 32, com cerca de 2,4 MB a mais de `.bss` no wasm [reported]. A tira de baseline (T-07) foi gravada antes do código, em `tests/fixtures/6g/`.
- **Node obrigatório no CMake** (`FATAL_ERROR` sem Node); `VFX_ALLOW_SKIP` libera só o aviso. Sem skip silencioso.
- **Fixtures comparadas byte a byte em LF** (`.gitattributes`); `tools/regen_fixtures.js` só grava com `VFX_UPDATE_BASELINE=1`. Os oráculos independentes (6h2, 6h3) não se regeneram por ele.
- **`check_rules.py` sem exceções próprias:** `.vfx-check-waivers` é escrito só pelo usuário; a ferramenta nunca o cria.
- **Oráculo do Godot é medido, não copiado do código:** `tests/fixtures/godot_ref/aoe.json` (Godot 4.7.2, 640×360, quadros 70 e 90); tolerâncias ±6 por canal e ±2 px fixadas antes de medir. Ruído entre execuções: centroide até 1 px, cor até 2 níveis.
- **Roteamento por rota** (`.ai/_rules/model-routing.md`): o manager passa `model` e `effort` na chamada do subagente pela tabela; oráculo um nível acima do implementador. A tabela é recomendação, ainda não medida.

## Arquivo do Bastao (retirado do task.md em 2026-11-09)

Copia literal do task.md de e098926 (/reflect, Achado 0). Lotes fechados: ver tambem .ai/sessions/.

### Estado Terminal e lotes fechados (task.md secao 1)

- [x] Lote B/M1 — `andarHistorico` usa `emAbertura.efeito` — `c9516d1` — `.ai/sessions/2026-11-07-04-costuras-lote-b.md`
- [x] Lote C/M4 — `pointercancel` na curva e no gradiente — `5c735ce` — `.ai/sessions/2026-11-07-05-costuras-lote-c.md`
- [x] Lote D/M2 — fila em `mudar()` (`081015e`), LOWs (`a6d976a`), `adicionar` (`e7bd579`), viva em voo (`fde538d`) — `.ai/sessions/2026-11-07-09-reflect-e-teto.md`
- [x] Lote F/M9 — alvo float degradado em `vfx_last_error` — `0661834` — `.ai/sessions/2026-11-07-09-reflect-e-teto.md`
- [x] Lote G — `efeitoDoPainel`, painel defasado — `e466dda` — `.ai/sessions/2026-11-07-06-lote-g-painel-defasado.md`
- [x] Lote H — `remontarPainel` no restauro que falha — `3b3db03` — `.ai/sessions/2026-11-07-07-lote-h-restauro-painel.md`
- [x] Lote I (H-LOW) — C5/C6, uma remontagem no restauro que dá certo — `5f62f8c` — `.ai/sessions/2026-11-07-08-lote-i-hlow.md`
- [x] Lote G0 (MS) — `geracaoShaders` → `web/carga_shaders.js` — `f461840` — `.ai/sessions/2026-11-07-10-lote-g0-shaders.md`
- [x] Lote G0b (MV) — `pendente`, `fechamento`, `antesDaEdicaoViva`, `fecharEdicaoViva` → `web/edicao_viva.js` — `8120cb2` — `.ai/sessions/2026-11-07-11-lote-g0b-edicao-viva.md`
- [x] Lote G0c (MH) — `historico`, `ocupadoHistorico`, `limparHistorico`, `andarHistorico`, `andarAgora` → `web/historico.js` — `ef22da0` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-07-12-lotes-g0c-g0d-j.md`
- [x] Testes MH (lacunas do abrir em voo e do relógio falso) — `0236cda` — checker APPROVE rodada 1 — mesma sessão
- [x] Lote G0d (MF) — `filaDeEdicoes`, `vivasEmVoo`, `mudar`, `mudarAgora`, `guardarViva`, `fecharNaFila` → `web/fila.js` — `f07fbe4` — checker APPROVE rodada 1 — mesma sessão
- [x] Lote J (A1 `.catch` em `fecharNaFila`; A2 `mudanca()` dentro do `try` em `mudarAgora`) — `01b19c4` — checker BLOCK rodada 1 (guarda de `pendente` sem teste), APPROVE rodada 2 — `tests/test_fila_correcoes.js` — mesma sessão
- [x] Lote K (fidelidade de cor, não é costura) — `VFX_TINT_MAX` 1024 → 65504 no shader padrão linear (C-H3-07); T-K1 novo e R7 com alfa 3 — `db020f9` — checker-critical APPROVE rodada 1 — `.ai/sessions/2026-11-08-01-lote-k-teto-tint.md`
- [x] Lote G0e (MA abertura: `geracao`, `emAbertura`, `abrir` → `web/abertura.js`; só movimento) — `05799d2` — checker-critical APPROVE rodada 1 — C1 `tests/test_abertura.js` (8 casos) verde no HEAD antes da extração, hash inalterado depois — `.ai/sessions/2026-11-08-02-lote-g0e-abertura.md`
- [measured] portão após `05799d2` (orquestrador, exit do `rtk err` e do `check_rules`): desktop exit 0; web exit 0; `python tools/check_rules.py` "0 violações, 0 exceções usadas".
- [measured] portão após `db020f9`: `rtk err cmake --workflow --preset desktop` exit 0 e `--preset web` exit 0 (orquestrador); `python tools/check_rules.py` "0 violações, 0 exceções usadas". Aceite: AoE02 quadros 20 e 45 a ±5 do Godot na cor média das faíscas; AoE01 quadro 45 a 9-10.
- [reported] portão após `01b19c4`: desktop 72/72 exit 0; web 1/1 exit 0; check_rules 0 violações. Medido pelo maker e pelo checker; não rodado de novo no `/compact`.
- [reported] portão após `f07fbe4` (G0d): desktop 71/71 exit 0; web 1/1 exit 0; check_rules 0 violações.
- [measured] portão após `8120cb2`: desktop 70/70 exit 0; web 1/1 exit 0; check_rules 0 violações. Medido antes dos ajustes de comentário; MV 61/61 depois deles (com `VFX_PARSE_CHECK`).
- [x] Lote S1 (instrumentação de `tests/test_strip.c`: relatório com tamanhos, IHDR, pixels, count e hash de `sim(0)` e PNGs em `build/desktop`; asserção de bytes intacta) — `f13c66f` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-08-03-lote-s1-strip.md`
- [measured] portão após `f13c66f`: desktop exit 0 (ctest 73/73); web exit 0; check_rules "0 violações, 0 exceções usadas" (orquestrador).
- [x] Lote G1 (`novo()` volta ao estado de antes quando o runtime recusa; testes em `tests/test_novo_restaura.js`) — `84bf0d6` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-08-04-lote-g1-novo.md`
- [x] Lote G2 (SSE de shader com 404: `aoMudarEmDisco` remonta o painel e mostra o erro; teste `G2:` em `tests/test_low_c.js`) — `e88543d` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-08-05-lote-g2-sse-shader.md`
- [x] Lote G3 (`deslocar`/`remover` mudam `selecionada` junto com a edição; `mudarAgora` restaura a seleção de antes) — `6a7ca17` — checker-critical APPROVE rodada 1 (MEDIUM do C4 corrigido) — `.ai/sessions/2026-11-08-06-lote-g3-selecionada.md`
- [x] Lote G4+G5+D-item2 (G4: edição na fila descartada se um abrir trocou o efeito, `documento`; G5: abrir(c) sobre abrir(b) em voo volta ao a e reaplica) — `efac1e5` — checker-critical APPROVE rodada 1 — `.ai/sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md`
- [x] Lote F1+F3+F4 (itens fora da spec do G4+G5: abrir superado em cadeia, novo/importarGodot com edição enfileirada, mudarAgora com abrir em voo; F1b-F1d: irPara em voo, abrir que falha volta ao de antes do abrir) — `83ffe7a` e `7042396` — checker-critical APPROVE rodada 3 (BLOCK nas rodadas 1 e 2, corrigidas) — `.ai/sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md`
- [x] Lote M1 (só testes, rota oraculo: M1-b e M1-c de `importarGodot` e L3 com o `limparHistorico` real, em `tests/test_abertura.js`; o mutante (a) já morria) — NÃO commitado — maker Opus high, checker Sonnet high APPROVE rodada 1 — LOWs: sobrevive `if (minha === geracao) limparHistorico(); emAbertura = null;` (`web/abertura.js:26`, candidato N1) e `M1-c` não isola a asserção do refazer.
- [measured] portão após `6a7ca17` (orquestrador, árvore final): desktop 74/74 exit 0; web 1/1 exit 0; check_rules "0 violações, 0 exceções usadas".
- [reported] portão após `84bf0d6` (maker e checker; não rodado pelo orquestrador no `/compact`): desktop 74/74 exit 0; web exit 0; check_rules 0 violações.
- Lote E removido (nenhuma costura confirmada). M2b corrigida em `081015e`; M5 sem bug.
- Branch: `gemini` apagada (já mesclada); trabalho agora em `master` (fast-forward até `fc8940b`).
- Memória: `/reflect` em `c7663bb`; `/compact` anterior em `fc8940b`; este `/compact` (commit de memória a seguir, não commitado ainda).

### Inventario das maquinas, lotes de extracao e candidatas (task.md secao 2)

- Nenhum lote em voo. Lote F1+F3+F4 fechado em `7042396`. Próximo passo: decisão do usuário sobre as pendências abaixo (nenhuma é obrigatória).
- Extrações G0 (MS, MV, MH, MF, MA) fechadas; MP e MT ficam em `app.js`. Regra de checker: `checker` ou `checker-critical` conforme o risco. Molde: C1 caracterização antes (rota `oraculo`), C2 extração (rota `js`), harnesses só ganham o arquivo na lista.
- Linhas do inventário abaixo são do `app.js` de `5ed5b23`; depois de `f461840` e `8120cb2` o arquivo tem ~427 linhas. Reconferir antes de cada spec.
- Inventário pelo graphify só achou funções (gotcha confirmado); estado lido em `web/app.js` completo.

#### Inventário das máquinas de `app.js` (2026-11-07, só leitura)
| Máq. | Estado e valores | Transições (gatilho :linha) | Lê | Testes que cobrem |
|---|---|---|---|---|
| MS shaders | `geracaoShaders` contador (movido para `carga_shaders.js`) | ++ `carregarShaders`, de `aplicar(true)`, `aoMudarEmDisco` | `carregarShaders` | `test_maquina_shaders.js`, `test_low_c.js` |
| MA abertura | `geracao` (:7) contador; `emAbertura` (:8) null/{minha,efeito,salvo,arquivo,selecionada}; `ARQUIVO`/`salvo` (:5) | `geracao`++ `abrir`, `irPara`, `novo`; `emAbertura` null→anterior em `abrir`, →null em `abrir`/`irPara` | `abrir`, `irPara`, `andarAgora` | `test_low_c.js` (#12, D1, D2, Lote B) |
| MV edição viva | `pendente`, `fechamento` (movidos para `web/edicao_viva.js`) | null→texto `antesDaEdicaoViva` (`editarLeve`, `painel.js`); →null `fecharEdicaoViva` (`editar`, `fecharNaFila`, `andarAgora`), `limparHistorico`; →antes `mudarAgora` | `mudarAgora`, `fecharEdicaoViva`, `painel.js` | `test_edicao_viva.js` (C1), `test_fila_painel.js`, `test_low_c.js` |
| MF fila | `filaDeEdicoes` (:~66) promessa; `vivasEmVoo` (:~69) null/[] | fila += `mudar`, `fecharNaFila`, `andarHistorico`; vivas null→[] `mudarAgora`, push `guardarViva`, →null | `mudarAgora`, `guardarViva` | `test_low_c.js`; `test_fila_painel.js` |
| MH histórico | `historico` (:9) pilhas; `ocupadoHistorico` (:9) bool | empilha `fecharEdicaoViva`, `editar`; anda `andarAgora`; zera `limparHistorico`; ocupado false→true/→false em `andarHistorico` | `andarAgora` | `test_editor.js`; `test_low_c.js`; `test_fila_painel.js` |
| MP painel | `efeitoDoPainel` (:10) null/obj; `selecionada` (:6) -1/i | painel ← `remontarPainel`; seleção em várias funções | `mudar`, `fecharEdicaoViva`, `painel.js`, `timeline.js` | `test_fila_painel.js` C1-C9; `test_editor.js` |
| MT reprodução | `tocando` (:5) bool | false `pausar`; true `alternar` | `acoesDaTimeline.tocando`, `acompanharQuadro` | nenhum encontrado |

#### Lotes de extração (uma máquina por lote; ordem proposta)
- G0 = MS → `web/carga_shaders.js`: FECHADO em `f461840`.
- G0b = MV → `web/edicao_viva.js`: FECHADO em `8120cb2`.
- G0c = MH: FECHADO em `ef22da0` (testes em `0236cda`).
- G0d = MF: FECHADO em `f07fbe4`.
- G0e = MA (fluxo de arquivo: checker-critical): FECHADO em `05799d2` (C1 em `tests/test_abertura.js`). MP e MT ficam em `app.js` (pequenas, lidas por painel/timeline).
- Lote J (A1/A2 da fila, antes "D-item2" residual): FECHADO em `01b19c4`.
- Correções G1–G5 só depois da extração da máquina que tocam.

#### Candidatas de correção (2026-11-07, só leitura)
| Candidata | Máquinas | `touches` | Risco | Depende de | Checker |
|---|---|---|---|---|---|
| G1 (FEITO `84bf0d6`): `novo()` sem checar `aplicar` | `app.js` `novo` × guarda de `mudar` (`efeitoDoPainel` fica no anterior: edições somem) | 2 | UI | G0 | checker |
| G2: `aoMudarEmDisco` shaders sem `catch` | `app.js` `aoMudarEmDisco` (404 lança, `montarPainel` não roda) | 2 | UI + SSE | G0 | checker |
| G3: `deslocar`/`remover` mudam `selecionada` antes | `app.js` `acoesDaTimeline`; `painel.js` | 2 | UI | G0 | checker |
| G4: edição na fila muta o efeito de um `abrir` posterior | `mudar` checa a guarda ao enfileirar, `mudarAgora` roda depois sem `geracao` | 2-3 | concorrente | G0 | checker (high) |
| G5: `abrir(c)` sobre `abrir(b)` | `anterior.efeito = b` em `abrir`; `emAbertura` | 2-3 | concorrente + persistido (`salvo`/`ARQUIVO`) | G0, junto de G4 | checker (high) |
| D-item2 residual | `fecharNaFila` sem `.catch`; `deslocar`/`remover` = G3; `mudarAgora` sem `geracao` = G4 | 1-2 | concorrente | junto de G4 | checker |
- Ordem recomendada: (1) G0 e G0b feitos; (2) G0c, G0d, G0e; (3) G1 feito (`84bf0d6`) e G2 pendente; (4) G3; (5) G4+G5+D-item2, por último e com o checker em high.
- Nota (G0b, checker): `limparHistorico` muta `fechamento` e `pendente` por globais de outro arquivo; um reset exposto por `edicao_viva.js` seria mais limpo. Fora da spec "só mover"; candidato a correção junto de G4.

### Verbatim Residue anterior a M1 e C2 (task.md secao 5)

- COMMIT: 8120cb2 (Lote G0b, extração MV para web/edicao_viva.js); FILES: web/edicao_viva.js, web/app.js, web/shell.html, tests/test_edicao_viva.js, tests/test_fila_painel.js, tests/test_low_c.js
- RESULT (após 8120cb2, medido pelo orquestrador): "100% tests passed out of 70", "desktop exit=0", "100% tests passed out of 1", "web exit=0"; check_rules "0 violações, 0 exceções usadas"
- RESULT (MV após os ajustes de comentário): "ℹ tests 61", "ℹ pass 61", "ℹ fail 0" com VFX_PARSE_CHECK=build/desktop/parse_check.exe
- HASH C1: 979620d84bf96eb3af996ac87017c7109bd5ef70956241e857e14f8f3b865cb1 tests/test_edicao_viva.js (após a inclusão na lista do harness e o ajuste do comentário de cabeçalho)
- HASH C1 (anterior, pré-lista): 2cfb594e16db9ac976ac510e2dc3c201ea6a707627ee041177e0e71a8cbea376
- COMMIT: f461840 (Lote G0); HASH C1 de MS: 300430cc6ec7e6db271fc4a96bbd347533742a5d2e6d0bdd825dd2e160cf82f0 tests/test_maquina_shaders.js
- COMMIT: 3b3db03 (Lote H); RESULT: desktop 68/68, web 1/1, exit 0
- COMMIT: 5f62f8c (Lote I); RESULT: desktop 68/68, web 1/1, exit 0
- COMMIT: ef22da0 (Lote G0c, MH → web/historico.js); FILES: web/historico.js, web/app.js, web/shell.html, tests/test_historico.js, tests/test_low_c.js, tests/test_fila_painel.js, tests/test_edicao_viva.js; RESULT (reportado): "100% tests passed out of 71", "100% tests passed out of 1", check_rules "0 violações, 0 exceções usadas"
- COMMIT: 0236cda (testes MH: abrir em voo e relógio falso); HASH C1: 8a13547f07169257c9804169882d0872de54da1214112e7126f2feccc799c3dd tests/test_historico.js; HASH C1 anterior ao G0c: 34a86e1c388309b80701a52bf9de84f1574eca8e1750fdc5809646b96e6011f3
- COMMIT: f07fbe4 (Lote G0d, MF → web/fila.js); RESULT (reportado): "100% tests passed out of 71", "100% tests passed out of 1", check_rules "0 violações"
- COMMIT: 01b19c4 (Lote J, A1/A2 da fila); HASH: web/fila.js 41214144bbcf96eaf1f4b8de6eace8a0be06367b755ccad7ff2b6f0b79d45f19; tests/test_fila_correcoes.js b8c316c8a889b7d6ceb84fb4b8a1100fb041972f08ad9d8c7e1109d232270a72 (reportado; hash do teste final após a rodada 2); RESULT (reportado): "100% tests passed out of 72", "100% tests passed out of 1", check_rules "0 violações"
- COMMIT: db020f9 (Lote K, VFX_TINT_MAX 65504); FILES: src/vfx_material3d.c, PLANO_VFX.md, .ai/concepts/historico-e-decisoes.md, tests/test_linear_hdr.c, tests/test_linear_color.c, tests/fixtures/6h3/gen_h3.py, tests/fixtures/6h3/h3_tabela.txt; RESULT: "[ok] Command completed successfully (no errors)desktop exit=0", "web exit=0", check_rules "0 violações, 0 exceções usadas"
- RED (HEAD, teto 1024, relatado pelo oráculo): "obtido (117,75), oráculo (255.00,74.93)"; "S1 R7 padrao_vtx_true: obtido (21,21,21), esperado (182,182,182)"; sha256 (reportado): test_linear_hdr.c b64b196aaa6b0d72fe44b9c51669618c5abcfc18dba705f3980a6253310c81aa, test_linear_color.c d7f99ddcf650ed6c4b7c424269474b46c94b5bf069eb53fef6f961058ab5130d
- FAIL (intermitente, `strip`): "FAIL seed 1 de novo difere da primeira captura" (tests/test_strip.c:100)
- COMMIT: f13c66f (Lote S1, só tests/test_strip.c); RESULT (medido pelo orquestrador): desktop exit=0 (ctest 73/73), web exit=0, check_rules "0 violações, 0 exceções usadas"; RESULT (reportado, checker): APPROVE rodada 1
- RESULT (medido, investigação do strip): 0 FAIL em 40 execuções em série, 80 com 8 paralelas, 240 com 16 paralelas; ctest desktop `--repeat until-fail:6` 73/73
- HASH test_edicao_viva.js (após a lista de harness de G0c): 4e0717384c5464a6a8cce67d7571f3bf3b91d8bdc329d055aba3a071a9d043cc (o hash 979620d8… acima ficou desatualizado)
- COMMIT: 05799d2 (Lote G0e, MA → web/abertura.js); FILES: web/abertura.js, web/app.js, web/shell.html, tests/test_abertura.js, tests/test_edicao_viva.js, tests/test_fila_correcoes.js, tests/test_fila_painel.js, tests/test_low_c.js; HASH C1: e32f237d9d25c163ee22bdefb93275a39b7516e040df644e7be5208cb2022b79 tests/test_abertura.js (antes e depois)
- RESULT (medido pelo orquestrador): "[ok] Command completed successfully (no errors)" + "desktop exit=0"; web "exit=0" (aviso de GRAPHICS_API do raylib, não erro); check_rules "0 violações, 0 exceções usadas"
- RESULT (reportado, maker): "ℹ tests 8 / ℹ pass 8 / ℹ fail 0" no C1 antes e depois da extração; mutantes mortos: remover `emAbertura = anterior`; remover a guarda de restauração (caso e3)
- PRÉ-EXISTENTE (não regressão): `node --test tests/*.js` solto dá 12 falhas por `parse_check` ausente e `build/web` velho (test_godot_*, test_web.js, wasm_paridade, 2 casos de test_low_c.js); o mesmo 2 casos falham no HEAD antes do lote
- COMMIT: e88543d (Lote G2, SSE de shader com 404; FILES: web/app.js, tests/test_low_c.js); RESULT (reportado, checker): APPROVE rodada 1; RESULT (medido pelo orquestrador): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; JS 92/92 nos módulos afetados
- COMMIT: 84bf0d6 (Lote G1, `novo()` volta ao estado de antes quando o runtime recusa); FILES: web/app.js, tests/test_novo_restaura.js
- [measured pelo orquestrador] git status antes do commit: "M web/app.js", "?? tests/test_novo_restaura.js"; git log -1 --oneline: 84bf0d6
- RESULT (reportado, maker): RED no HEAD "pass 1 / fail 3" (shaders/onda.fs 404 no efeito de antes); GREEN test_novo_restaura "pass 4/4"; mutante sem restauração "pass 1 / fail 3"
- RESULT (reportado, maker): G0 afetados test_low_c 32/32, test_abertura 8/8, test_fila_painel 26/26, test_edicao_viva 3/3, test_historico 9/9, test_maquina_shaders 5/5
- RESULT (reportado, maker): desktop exit=0 "100% tests passed out of 74"; web exit=0; check_rules "0 violações, 0 exceções usadas"
- RESULT (reportado, checker aa2bb3ab897887d4c): APPROVE rodada 1; G0 83/83 com VFX_PARSE_CHECK; RED pass 1 / fail 3 e mutante pass 1 / fail 3 confirmados
- COMMIT: 6a7ca17 (Lote G3: deslocar/remover mudam selecionada dentro da edição; mudarAgora restaura selecionada de antes); FILES: web/app.js, web/fila.js, tests/test_fila_correcoes.js, tests/test_fila_painel.js
- RED (medido, antes da correção): "G3 deslocar com abrir em voo (a guarda ignora a edição): a selecionada não muda" falhou com "1 !== 0"; "G3 remover com o runtime recusando: a selecionada volta à camada de antes" falhou com "0 !== 1"
- RESULT (medido pelo orquestrador): "100% tests passed out of 74" e "desktop exit=0"; "100% tests passed out of 1" e "web exit=0"; check_rules "0 violações, 0 exceções usadas"
- RESULT (medido): mutante sem `selecaoValida` em `remontarPainel` (web/app.js) faz o C4 de tests/test_fila_painel.js falhar (fail 1); com a linha restaurada, 33/33 em test_fila_painel + test_fila_correcoes e 58/58 em fila, novo, abertura e editor
- RESULT (reportado, checker-critical a23ba3f563d47a975): APPROVE, sem HIGH; MEDIUM (C4 sem clamp, tests/test_fila_painel.js:423) corrigido com `selecionada = 5` antes da edição; LOW (`await pe` em teste de remover) corrigido para `await h.ctx.filaDeEdicoes`
- JS: `VFX_PARSE_CHECK=build/desktop/parse_check.exe node --test tests/test_low_c.js ...` precisa da variável; sem ela 2 casos de test_low_c.js falham (condição conhecida, não regressão)
- COMMIT: efac1e5 (Lote G4+G5+D-item2); FILES: web/abertura.js, web/fila.js, tests/test_abertura.js, tests/test_fila_correcoes.js; RESULT (medido pelo orquestrador, antes do ajuste de G5-b): desktop exit=0 (ctest 74/74), web exit=0 (wasm_paridade 1/1), check_rules "0 violações, 0 exceções usadas"; RESULT (medido, após o ajuste de G5-b em test_abertura.js): test_abertura + test_fila_correcoes + test_historico + test_fila_painel + test_low_c + test_novo_restaura = 92/92; RED (medido no HEAD): G4-a, G4-b, G5-a, G5-b falharam (pass 16 / fail 4); G4-c verde nos dois lados; RESULT (reportado, checker-critical APPROVE rodada 1): mutantes mortos (remover ++documento, remover o guard de doc, doc=geracao, remover reaplicar, abrindo=null); sobreviventes na rodada: remover remontarPainel e o guard de minha===geracao; o ajuste de G5-b fez o mutante sem mostrar(motivo) morrer (medido: G5-b falha)
- COMMIT: 83ffe7a (Lote F1+F3+F4); FILES: web/abertura.js, web/app.js, web/fila.js, tests/test_abertura.js, tests/test_fila_correcoes.js; RESULT (medido pelo orquestrador): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; RESULT (medido): 106/106 nos testes JS afetados; RED (medido): F1, F3, F4-a, F4-b falharam no HEAD efac1e5 (pass 21 / fail 3 antes de F4-b ser corrigido o teste); checker-critical APPROVE rodada 1 com lacuna de cobertura (F3b, F3c) coberta na mesma rodada, com mutantes mortos.
- COMMIT: 7042396 (Lote F1b-F1d, irPara em voo); FILES: web/abertura.js, web/app.js, tests/test_abertura.js; RESULT (medido): desktop exit=0, web exit=0, check_rules 0 violações (portão medido antes do ajuste de comentário de abertura.js:10); RESULT (medido depois do comentário): 109/109 nos testes JS afetados; RED (medido): F1b falhou sem a remoção da linha; F1c e F1d falharam sem a linha nova em irPara; checker-critical BLOCK rodadas 1 e 2 (emAbertura velho com irPara recusado e com dois irPara sobrepostos), APPROVE rodada 3 com sondas contra o HEAD.
- E1 (fim de linha, não commitado): HASHES novos em CRLF no working tree (os de antes ficam obsoletos): tests/test_abertura.js 4e5062e39a42f3289103e70b6e7258070284d724de38632b3d64bb625ffc8b63; tests/test_edicao_viva.js 6f51a35f31df32b212792bc662cca715568c94a7a49f3c2b50e33ec9ad0b3803; tests/test_historico.js cf2054101fb0af7ab3df5676eac49858e6ab3af9dd09686fbe30dcd611a84658; tests/test_maquina_shaders.js 3aac5c877b8e48199d2a8c36e1c3d95f526d398985fa19469a1fd1e1ac1a3879; tests/test_fila_correcoes.js 579d711eee7ea7e71eec1421ee1933035aaf749d5c932bd98e4d3b0d17b678c2; web/fila.js 960a47a4fcb72c55a507833d061d948870ffef7321c5e51a09cad617092a0188
- RESULT (medido pelo orquestrador, E1): "[ok] Command completed successfully (no errors)desktop exit=0", "web exit=0", check_rules "0 violações, 0 exceções usadas"; git diff mostra só .gitattributes e task.md

### Decisoes por lote e lista de commits (retirado do PROJECT_MEMORY.md em 2026-11-09)

- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; [measured] desktop 65/65 exit 0 e web 1/1 (`wasm_paridade`) exit 0 após `5c735ce` (rodado pelo orquestrador); [reported] o mesmo após `bafc0b2` e `c9516d1` (rodado pelo maker e pelo checker); [reported] desktop 68/68 e web 1/1 após `e466dda` (maker e checker); [measured] desktop 68/68 e web 1/1 exit 0 após `3b3db03` e após `5f62f8c` (orquestrador); [measured] desktop 74/74 e web 1/1 exit 0 após `6a7ca17` (orquestrador); [measured] desktop 69/69 e web 1/1 exit 0 após `f461840` (orquestrador). Regras de código: `python tools/check_rules.py` (0 violações).
- **Repositório:** branch `master` (a `gemini` foi mesclada por fast-forward e apagada em 2026-11-07), sem remoto. Último commit de código `7042396` (Lote F1b-F1d, irPara em voo: abrir que falha volta ao de antes do abrir); antes `83ffe7a` (Lote F1+F3+F4); antes `efac1e5` (Lote G4+G5, edição na fila descartada após abrir; abrir sobre abrir volta ao de antes); antes `6a7ca17` (Lote G3, `deslocar`/`remover` mudam `selecionada` junto com a edição; `mudarAgora` restaura a seleção de antes); antes `e88543d` (Lote G2, SSE de shader com 404 remonta o painel e mostra o erro); antes `84bf0d6` (Lote G1, `novo()` restaura quando o runtime recusa); antes `f13c66f` (Lote S1, só `tests/test_strip.c`); antes `05799d2` (Lote G0e, MA → `web/abertura.js`); antes `db020f9` (Lote K, teto do tint linear 65504); antes `01b19c4` (Lote J, A1/A2 da fila), `f07fbe4` (Lote G0d, MF → `web/fila.js`), `ef22da0` (Lote G0c, MH → `web/historico.js`), `0236cda` (testes MH: abrir em voo e relógio falso). Antes, `8120cb2` (Lote G0b: máquina MV extraída para `web/edicao_viva.js`, 2026-11-07; antes, `f461840` (Lote G0: máquina `geracaoShaders` extraída para `web/carga_shaders.js`), `5f62f8c` (Lote I: restauro que dá certo remonta o painel uma vez só), `3b3db03` (Lote H: restauro que falha remonta o painel), `e466dda` (Lote G: painel defasado e viva contra `efeitoDoPainel`), `0661834` (Lote F/M9: aviso de alvo float degradado em `vfx_last_error`), `fde538d` (viva em voo da fila), `e7bd579` (adicionar), `a6d976a` (LOWs do Lote D), `081015e` (Lote D/M2, fila em `mudar()`), `5c735ce` Lote C/M4, `c9516d1` Lote B/M1, `bafc0b2`, `437df5a` Lote A, faíscas 3D, e `ad0fb3e`, lotes LOW A–E).

- **Gestos de canvas (curva, gradiente):** `pointercancel` desfaz o arrasto (restaura o estado de antes do `pointerdown`, inclusive `ed.sel` no gradiente) sem chamar `aoMudar`.
- **Painel defasado (Lote G):** `efeitoDoPainel` é o efeito que o painel e a timeline mostram (gravado no `aplicar(true)`); enquanto `efeito !== efeitoDoPainel` (abrir/irPara em voo) `mudar`, `ajustar` e `enviarUniform` ignoram a edição, e a viva fecha comparando com ele; restauro que falha ressincroniza.
- **Extração de máquinas de `app.js` (G0, 2026-11-07):** uma máquina por lote; testes de caracterização verdes antes, intocados depois (hash conferido); harnesses `vm` com lista fixa só ganham o arquivo novo na lista. Inventário no `task.md`.
- **Extração MV (G0b, 2026-11-07):** `pendente`, `fechamento`, `antesDaEdicaoViva`, `fecharEdicaoViva` em `web/edicao_viva.js`, script clássico com `var` (globais); carregado antes de `app.js`. Só movimento; C1 de caracterização escrito antes.
- **Restauro que falha (Lote H):** `mudarAgora` e `irPara` chamam `remontarPainel()` quando o `aplicar(true)` de restauro falha; o painel nunca fica com closures sobre um objeto que já saiu de `efeito` (o runtime segue com o conteúdo de antes).

- **Extração MH e MF (G0c/G0d, 2026-11-07):** `historico` e `andarAgora` em `web/historico.js`; `filaDeEdicoes`, `vivasEmVoo`, `mudar`, `mudarAgora`, `guardarViva` e `fecharNaFila` em `web/fila.js`. Só movimento; scripts clássicos com `var` globais, carregados nesta ordem: `edicao_viva.js`, `historico.js`, `fila.js`, `app.js`. Testes que caracterizam o comportamento vêm antes da extração.
- **Teto do tint (Lote K, 2026-11-08):** `VFX_TINT_MAX` do shader padrão linear com `vertex_srgb` é 65504 (máximo do half float), não 1024; o Godot não limita e o teto antigo achatava a razão R/G das faíscas. AoE02 com a cor média das faíscas a ±5 do Godot. O acúmulo aditivo pode dar Inf; encode e glow o absorvem. [measured] portão desktop e web exit 0 após `db020f9`. Ver `.ai/sessions/2026-11-08-01-lote-k-teto-tint.md`.
- **Extração MA (G0e, 2026-11-08):** `geracao`, `emAbertura` e `abrir` em `web/abertura.js`, só movimento; `irPara`, `novo` e `andarAgora` ficam em `app.js`. C1 de caracterização (`tests/test_abertura.js`, 8 casos) verde no HEAD antes do movimento e com o mesmo hash depois. [measured] portão desktop e web exit 0 e check_rules 0 violações após `05799d2`. Achado fora de escopo: `abrir()` superada ainda chama `vfx_load_json` com o efeito mais novo (backlog de G4/G5).
- **Teste strip (Lote S1, 2026-11-08):** `test_strip` imprime relatório quando a tira diverge (`f13c66f`, só teste; asserção de bytes intacta). [measured] 0 falhas em cerca de 410 rodadas; a causa segue em aberto, com hipótese de GPU ou driver (não medida). Correção (S2) só com evidência do relatório. Ver `.ai/sessions/2026-11-08-03-lote-s1-strip.md`.
- **Fila (Lote J, 2026-11-07):** `fecharNaFila` tem `.catch` (um throw não rejeita a fila). `mudanca()` entra no `try` de `mudarAgora`: um throw vira falha de edição (restaura `antes`, refaz as vivas, mostra o motivo). Se `mudanca` lança, `pendente` não é alterado, porque a guarda `base !== undefined` vale só depois de `mudanca`.
- **SSE de shader com 404 (Lote G2, 2026-11-08):** `aoMudarEmDisco` captura o erro de `carregarShaders` (que continua lançando), remonta o painel e mostra a mensagem da falha (`e88543d`; teste `G2:` em `tests/test_low_c.js`). Ver `.ai/sessions/2026-11-08-05-lote-g2-sse-shader.md`.
- **Restauro em `novo()` (Lote G1, 2026-11-08):** `novo()` volta ao estado de antes quando o runtime recusa, pelo mesmo critério de `irPara` (`84bf0d6`; testes em `tests/test_novo_restaura.js`). Ver `.ai/sessions/2026-11-08-04-lote-g1-novo.md`.
- **Seleção na edição (Lote G3, 2026-11-08):** `deslocar` e `remover` mudam `selecionada` dentro da `mudanca` (na vez da fila), não antes; `mudarAgora` restaura a seleção de antes junto com `efeito` quando a edição falha (`6a7ca17`; testes em `tests/test_fila_correcoes.js`). Ver `.ai/sessions/2026-11-08-06-lote-g3-selecionada.md`.
- **Edição na fila e abrir (Lote G4+G5, 2026-11-08):** `documento` (web/abertura.js) sobe quando abrir grava o efeito; `mudar` captura e `mudarAgora` descarta a edição se mudou. Não usa `geracao` (o desfazer a incrementa). `abrir(c)` sobre `abrir(b)` em voo: se c falha, volta ao estado de antes de b e reaplica (`restaurarAbertura`). `efac1e5`; testes G4-a/b/c e G5-a/b. Ver `.ai/sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md`.
- **Itens fora do G4+G5 (Lote F1+F3+F4, 2026-11-08):** `documento` sobe em `novo()` e `importarGodot()`; `mudarAgora` não empilha nem restaura quando um abrir trocou o documento; `irPara` zera `emAbertura` ao terminar (ok ou recusado) e um `abrir` que falha volta ao de antes do abrir superado (`83ffe7a`, `7042396`). Testes F1, F1b-F1d, F3, F3b, F3c, F4-a/b. Ver `.ai/sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md`.
- **Fim de linha (E1, 2026-11-09, `eaf0ff7`):** `.gitattributes` com `* text=auto eol=crlf`; exceções em LF (fixtures, third_party, sprites, arquivos do Godot, `vfx/*.json`). O conteúdo versionado não muda. [measured] portão desktop e web exit 0.
- **Gestos de canvas (C2, 2026-11-09, `e098926`):** botão direito que apaga um ponto ou mudança de cor/alfa no meio do arrasto confirma o arrasto; com arrasto ativo, `pointerdown` é ignorado e move/up/cancel filtram por `pointerId`. [measured] portão desktop e web exit 0; JS 132/132.
- **Abertura em cadeia (N1, decisão do usuário 2026-11-09):** a última abertura recusada volta ao estado de antes da primeira; coberto por F1 e G5. [measured] `tests/test_abertura.js` verde.

## Arquivo do Bastao (retirado do task.md em 2026-11-10)

### Lotes fechados pós-E1/C2 (N1, I1, 3a, 3b, AoE-F1, rev5, A1, A2, MF1, TX1, BB1 descartado, 1.d)
- [x] Lote N1 (`55bea65`) — `salvar()` espera troca em voo (`trocasEmVoo` em `web/app.js`, `tests/test_salvar_em_voo.js`) — `.ai/sessions/2026-11-09-01-lotes-e1-n1-m1-c2.md`
- [x] `/reflect` + `/compact` (`3d10f70`) — poda do bastão, propostas 1–6; reporta desktop 75/75, web 1/1, check_rules 0 — `.ai/sessions/2026-11-09-02-reflect-e-compact.md`
- [x] Lote I1 (`7c0076f`) — importador segue `instance=` de `.tscn` (`VFX_AoE` importa AoE01/AoE02, 24 camadas; fixture `6g` regravada) — `.ai/sessions/2026-11-09-08-lote-i1-instance-tscn.md`
- [x] Lote 3a (`1a93d6c`) — textura de gradiente 2D com wrap em clamp; topo do Cylinder do AoE01 a 0–3 px do Godot 4.7.2 — `.ai/sessions/2026-11-09-06-lote-3a-clamp-gradiente.md`
- [x] Lote 3b (`827dc3a`) — `u_time` dos materiais 3D é o quadro do efeito; ShockwaveRings 38,5% → 9,0%, HalfSphere 8,1% → 3,5% — `.ai/sessions/2026-11-09-07-lote-3b-u-time-efeito.md`
- [x] Lote AoE-F1 (`1e4603b`) — nascimento das `particles3d` (`fractional_delta`, regra F1b do `one_shot`); faíscas q4–q18 → 1,00–1,05, cauda q38–q44 → 0,97–1,05 — `.ai/sessions/2026-11-09-09-lote-aoe-f1-nascimento-3d.md`
- [x] Oráculo das faíscas revisão 5 (`5c6d170`) — 48 seeds, q25 0,944, q33 0,912, q38 0,964 (tolerância 15%); cilindro q0 Godot = nosso q1 — `.ai/sessions/2026-11-09-10-oraculo-faiscas-revisao-5.md`
- [x] Lote A1 (`2ede389`, `365e158`) — camada `particles3d` com `start > 0` não desenha no quadro do start; AoE01 q30 MAD 2,74 → 1,41; `test_tempo3d` no q61; portão 77/77 — `.ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md`
- [x] Lote A2 (`4fee098`, fechado em `8bd9dae`) — `look()` interpola escala, rampa e alfa com meio texel; GroundMarkBright ímpares 31–39 de 0,05 a 0,40 (q37 dispensado pelo usuário); baseline regravada; `test_curvas3d_idade.c`; portão 78/78 — `.ai/sessions/2026-11-09-05-lote-a2-fechado.md`
- [x] Lote MF1 (`4fe5a3e`, `739026b`) — `tools/godot_ref/comparar_aoe.py` e `dump_aoe.c` (21 testes); b Cylinder aprovado (0,997/1,010/0,992); portão 79/79 — `.ai/sessions/2026-11-09-11-lote-mf1-medicao-harness.md`
- [x] Diagnóstico c/d e descarte do BB1 (`739026b`, `c4f840f`, `dc2c6d2`, `fba5572`) — ImpactFlare achata por `draw_facing` com up do mundo; BB1 descartado pelo usuário (muda Projectile01/02 sem referência Godot); código revertido — `.ai/sessions/2026-11-10-01-fidelidade-aoe-c-d-bb1.md` e `2026-11-10-03-descarte-bb1-compact.md`
- [x] Lote TX1 (`6356686`, `162b78b`) — textura de partícula 3D em modo linear filtrada já em linear com mipmaps em gama; ImpactParticles q40 0,825 → 1,001, ImpactFlare q40 0,834 → 0,865; portão 80/80 — `.ai/sessions/2026-11-10-02-lote-tx1-textura-linear.md`
- [x] Lote 1.d (`83b75ca`) — subitem d do AoE pela média de 24 seeds (100000k+7), diferença (2,94, 2,92, 2,25) ≤ 6, aprovado; portão 80/80 — `.ai/sessions/2026-11-10-04-lote-1d-media-24-seeds.md`
- [x] Lote S3 (`b4014b9`) — rastros Sparks cobertos por teste estrutural; oráculo estatístico sem SE válido — `.ai/sessions/2026-11-10-05-lote-s3-rastros-sparks.md`
- [x] Lote S4 (`fc21443`, ajuste `8b90f77`) — referência Projectile em 96 seeds; SE inclusivo de 5% corrigido; runtime fora da faixa em 8/12 medidas — `.ai/sessions/2026-11-10-06-lote-s4-medicao-projectile.md`

### Verbatim Residue anterior a TX1 e 1.d (retirado do task.md em 2026-11-10)
- M1 (commit `7dded1f`): HASH tests/test_abertura.js d2dcbb3c9829a89153a870f7dacce8704ae2b454e48b3d3d92359b1072359107 (112 testes JS); RESULT (medido): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; RED (reportado, checker): M1-b "pass 111 / fail 1" sem `selecionada = -1`, M1-c "pass 111 / fail 1" sem `limparHistorico()`, L3 vermelho sem `historico = novoHistorico();` em web/historico.js
- C2 (commit `e098926`): HASH web/curva.js bb12a0f05484f2fac55d50de9c250a91da7251ab0c0d40eec96cf59ba0c99838a; web/gradiente.js fcad09ca54d2d6b57ad7b3f4e9491c635c33ff0c5fb3e254363f36d01990a3f3; tests/test_gestos.js 0f0e28a6bfb7b05857027992994273a88241e87f9436f03a55b46fafc5429661
- RESULT (medido, C2): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas", JS "ℹ tests 132 / ℹ pass 132 / ℹ fail 0"; RED (reportado, confirmado pelo checker com stash): C2-1..C2-5 falham no HEAD (TypeError em gradiente.js:74 no move após contextmenu; cancel desfazendo cor; segundo ponteiro sobrescrevendo ed.antes)
- A1 (commit 2ede389): VERMELHO `test_draw3d` antes da correção: "FAIL quadro 10: o quadro do start (> 0) não desenha a idade 0: esperado (0,0,0), obtido (255,255,255)"; mutante `start >= 0`: 13 FAIL; `test_draw3d` exit 0 e `test_tempo3d` "medido: quadro 61 r=0, quadro 120 r=255" exit 0 (commit 365e158). Aviso não bloqueante: "WARNING: TEXTURE: [ID 6] No mipmaps available for TRILINEAR texture filtering". Hashes: `2ede389`, `365e158`.
- A2 (commit `4fee098`, Haiku 5.5): [measured] GroundMarkBright seed 1, MAD ímpares 31–39 depois, em ordem: 0,08 0,11 0,05 0,10 0,10 0,39 0,40 0,14 0,12 (antes: 3,65 0,11 1,50 0,43 0,64 0,63 0,21 0,08 0,15). Diagnóstico com 256 amostras (não commitado, `VFX_CURVE_SAMPLES` voltou a 64): máximo 0,15. Testes RED antes da correção: `test_curvas_e_cor` e `test_rampa_interpolada` com a amostra mais próxima. Desktop: `ctest` "The following tests FAILED: 2 - baseline6g (Failed)" depois de corrigir `test_nascimento3d` (antes "28/77 Test #28: nascimento3d ...***Failed"; 256 amostras davam "14 tests failed out of 77"). Saída do `baseline6g`: "FAIL T-07 tamanho da tira igual ao da linha de base", "FAIL T-07 bytes da tira iguais ao da linha de base". `python tools/check_rules.py`: "0 violações, 0 exceções usadas". Web: não rodado. Fechado em `8bd9dae` (desktop 78/78, web 1/1).
- MF1 (commit `4fe5a3e`): [measured] desktop exit=0 (79/79), web exit=0 (1/1), check_rules "0 violações, 0 exceções usadas"; `python tests/test_comparar_aoe.py` "Ran 21 tests ... OK" exit=0; `python tools/godot_ref/comparar_aoe.py <godot> <nossa>` sobre 97 capturas, exit=1, linhas literais no LEIAME. RED: checker BLOCK rodadas 1, 2 e 3 (mutantes vivos, corrigidos; rodada 3 com 7 mutantes que sobreviviam).
- MF1 remedido (2026-11-10, comandos e saídas da sessão): `python tools/godot_ref/comparar_aoe.py <godot> <nossa>` exit 1; linhas: `c ImpactFlare q40: média nossa 1505.29 | média Godot 1804.21 (SE 2.58%) | razão 0.834 (aceita 1 ± 0.15) -> FALHA`; `c ImpactParticles q40: média nossa 6030.96 | média Godot 7310.83 (SE 3.42%) | razão 0.825 (aceita 1 ± 0.15) -> FALHA`; `c ImpactFlare q45: média nossa 0.00 | média Godot 0 (não mensurável) -> não mensurável`; `d AoE01 seed 1 q45: cor nossa (91.24, 127.44, 164.09) | cor Godot (81.11, 116.23, 153.32) | diferença (10.14, 11.21, 10.77) (aceita <= 6) -> FALHA`. Captura antiga do Godot (MF1): 50 quadros com todos os pixels (77,77,77).
- BB1 (reportado pelo maker, Fable 5.2 medium, 2026-11-10; revertido sem commit): teste `billboard particles com mergulho`: vermelho `frente 102x102 (1.000), mergulho 110x92 (0.836)`, exit 8; verde `mergulho 102x102 (1.000)`. Portão desktop com a correção: exit 8, 78/79, só `baseline6g` (seis tiras: AoE01, AoE02, Projectile01 Impact e Muzzle, Projectile02 Impact e Muzzle). Descartado pelo usuário; reversão confirmada por `git status` limpo em `src/` e `tests/test_draw3d.c`.
- Pós-workstream (reportado nas mensagens de commit, não re-medido): `3d10f70` portão desktop 75/75 exit 0, web 1/1 exit 0, check_rules 0; `827dc3a` ShockwaveRings erro de área 9,0%, HalfSphere 3,5% (24 seeds, Godot 4.7.2).

## Fechamento da v0.1.0 (2026-11-11 a 2026-11-12)

Consolidado no `/reflect` de 2026-11-12-09. Os portões são os reportados em cada página de sessão; a coluna de commit vem de `git log`.

| Lote | Commit | Portão reportado | Sessão |
|---|---|---|---|
| Despachante do Triunvirato (`tools/dispatch.ps1`) | `98ca549`, `1ff7c27` (prompt via stdin no `codex exec`) | desktop 84/84, web 1/1 | `2026-11-11-07` |
| Linearização do rastro 3D (`trail3d`) | `65a34a2` | sem página de sessão própria | — |
| Oráculo VFX_Sparks em 144 seeds | `0d3d4bb` | desktop 85/85, web 1/1 | `2026-11-11-08` |
| Paridade 6/6 VFX_Sparks | `f2ff3c1` | desktop 85/85 (web não registrado na sessão) | `2026-11-12-01` |
| Oráculo tardio dos Impactos 3D em 144 seeds | `e96962c` | desktop 86/86, web 1/1 | `2026-11-12-03` |
| Runtime C99 e comparador dos Impactos, paridade 6/6 | `6a0646f` | desktop 87/87, web 1/1 | `2026-11-12-04` |
| Estresse e memória WASM | `8af9b0c` | desktop 87/87, web 2/2 | `2026-11-12-06` |
| CSS 3D e blindagem de palco/tira | `22f6d17` | desktop 88/88, web 2/2 | `2026-11-12-07` |
| Calibração da esteira | `22e4dfb` | só documentação e `tools/dispatch.ps1` | — |
| Parâmetros 3D no esquema e no painel | `8836515` | desktop 88/88, web 2/2 | `2026-11-12-08` |

- **Calibração da esteira (`22e4dfb`):** o modo `auto` do `tools/dispatch.ps1` passa a priorizar o Claude Code CLI (`fable` para arquitetura, oráculo e crítico; `sonnet` para implementação geral) com failover em cadeia `fable -> sonnet -> sol`; `Gemini 3.8 Flash (high)` fica banido como juiz de portão e o orquestrador na UI do Antigravity é `Gemini 4 Argon (medium)`. Detalhes em `.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md`.
- **Oráculo estatístico:** semente canônica `100000k + 7`; 96 seeds deram SE 5,84% em `VFX_Sparks01` e a amostra subiu para 144 em vez de afrouxar o teto de 5%. Faixa de razão `[0,85, 1,15]` inclusiva nos dois comparadores.
- **Invariante de sincronia multi-camada:** dois lotes seguidos (`22f6d17`, `8836515`) corrigiram superfícies que não conheciam `particles3d` e `trail3d`. Regra e lacunas abertas em `.ai/gotchas/sincronia-multi-camada-listas-manuais.md`.
