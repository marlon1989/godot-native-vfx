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

- **`start` fracionário segue recusado no parser;** o importador arredonda com `Math.round` antes de emitir (`quadros()`). `start + life > 1e6` não é checado: decisão pendente.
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
