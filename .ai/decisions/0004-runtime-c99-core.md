---
type: Decision
title: "Runtime C99 Core: simulação 2D, pós-processamento linear, shaders, glow e rastro 2D"
tier: semantic
applies_to: ["src/**/*.c", "src/**/*.h"]
paths: ["src/main.c", "src/stage.c", "src/vfx.c", "src/vfx.h", "src/vfx_params.c", "src/vfx_particles.c", "src/vfx_screen.c", "src/vfx_shader.c", "src/vfx_glow.c", "src/vfx_glow_src.c", "src/vfx_trail.c", "src/vfx_texture_linear.c"]
enforced_by: none
abstract: "Invariantes do núcleo C99: estado = f(efeito, frame) por resim, erro em camadas, FBO float com degradação, 7 slots internos __*, glow espelhando Godot 4.7.2, rlgl.h após raylib.h e mipmaps lineares na CPU."
summary: "Consolida decisões extraídas de comentários de src/ (auditoria 2026-11-20): determinismo, API de erro, cadeia de pós em RGBA16F, slots de shader, glow, rastro 2D e texturas lineares. Débitos conhecidos em tasks/issues-desculpas.md (DESC-001..004)."
evidence_count: 3
supporting_sessions: [2026-11-21-01, 2026-11-21-02, 2026-11-21-04]
valid_from: 2026-11-20T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: [decisions/0005-pipeline-3d-e-parser-json.md]
cites: [decisions/0001-stack-architecture.md, _rules/critical-constraint.md, tasks/issues-desculpas.md]
cited_by: []
---

# Runtime C99 Core: simulação 2D, pós-processamento linear, shaders, glow e rastro 2D

## Status
Aceito. Registro retroativo das decisões que viviam em comentários de `src/` (removidos pela catraca `no-comments`). Complementa `0001` (stack) sem alterá-lo.

## Contexto
`tools/check_rules.py` passou a proibir comentários. Cada comentário de decisão não óbvia foi promovido para cá; tautologias e desatualizados foram apenas apagados e as desculpas foram para `tasks/issues-desculpas.md`.

## Decisão

### 1. Host, núcleo e determinismo
- `vfx.c` roda a mesma lógica no desktop e na web, sem `#ifdef __EMSCRIPTEN__` (paridade determinística, reforça `0001`).
- No desktop, `draw_error()` desenha `vfx_last_error()` no canto da janela e o loop recarrega do disco. Na web, a página HTML mostra a barra vermelha e injeta o JSON com `vfx_load_json` depois de `vfx_play(1)`. Motivo: não acoplar `main.c` à DOM e manter a inicialização assíncrona compatível com Emscripten.
- `ClearBackground(BLACK)` vem imediatamente antes de `vfx_present(shown)`: o shake desloca a cena e expõe faixas de borda sem cena.
- Depois de `LoadRenderTextureEx(..., PIXELFORMAT_UNCOMPRESSED_R16G16B16A16)` confere-se `rlFramebufferComplete(scene.id)`, porque a função devolve `id > 0` mesmo com framebuffer incompleto (WebGL2 sem `EXT_color_buffer_float`).
- O estado da simulação é função pura de `(efeito, frame)`, reconstruída por `resim()` desde o frame 0. Camadas depois de `end` passam por `reset_layer` (0 partículas vivas). `vfx_reseed()` só troca a seed e re-simula, sem recarregar texturas, malhas ou shaders.
- Partículas 2D: CPU, passo fixo de `1/60 s`, pool estático `VfxParticle p[VFX_MAX_PARTICLES]` (sem `malloc`), `vfx_layer_seed` nunca devolve 0 (estado 0 trava o `xorshift32`). Sem feedback de GPU, a cópia de estado do `resim` é barata e o resultado é idêntico entre desktop e WebGL2.
- `SCHEMA` (`vfx_params.c`) define faixas de slider estritamente dentro do que `vfx_param_apply` aceita, com `def` para omissão no JSON: tolerância de API/JSON é separada da faixa ergonômica da UI.

### 2. API e erros
- `vfx_load_json` carrega em um buffer `pending`; JSON inválido mantém o efeito anterior.
- `vfx_load_shader` só guarda o fonte; a compilação ocorre no próximo desenho, com contexto GL ativo.
- `vfx_last_error` prioriza `last_error` > `vfx_shader_error` > avisos de degradação float (`vfx_screen_warning`/`vfx_glow_warning`). Os avisos refletem o último `vfx_post_draw` e não somem com `set_param`/`set_uniform` nem ao carregar efeito novo antes do primeiro draw.
- `vfx_shader_error` reporta: erro de camada do efeito > erro de slot interno > `uerr` do frame. Erro de anotação fica em `s->cerr` como erro de compilação até novo carregamento do mesmo shader.
- Falha em `compile()` preserva o shader anterior compilado (`UnloadShader(sh)` é no-op no shader padrão): o efeito segue visível durante edição ao vivo com erro de sintaxe.

### 3. Desenho 2D e captura
- `draw_flash` replica a divisão inteira `((int)(center.x * 2.0f) - target.width) / 2` de `stage_draw` (evita desvio de 1 px em largura ímpar).
- `paste` copia pixels com `memcpy`, não `ImageDrawImage` (sem mistura de alfa na tira). `on_stage` desenha fundo opaco antes do pós (shaders de pós amostram fundo opaco). `ImageFlipVertical` corrige a imagem de `RenderTexture`. `count > STRIP_MAX_BYTES / 4 / view.width / view.height` valida o teto de memória sem overflow de `int`/`long long` nem OOM. `vfx_capture_strip_with(VfxTarget, ...)` recebe alvo/dimensões explícitos e avança a simulação incrementalmente em `O(N)` (`advance_to`), restaurando `frame` e `resim()` ao final; `vfx_capture_strip()` preserva o wrapper legado sobre `(last_target, last_w, last_h)` para WASM/JS.
- Modo linear (`C-H1-07`): o palco usa shader `s2l1` próprio, carregado uma vez, mantendo `stage` desacoplado de `vfxcore`, e troca `ClearBackground` por `DrawRectangle` sob `BeginShaderMode`, porque `ClearBackground` não passa por shader na raylib. Assim fundo, xadrez e sprite convertem sRGB→linear de modo uniforme.

### 4. Contrato de dados em `vfx.h`
- Cor HDR de partícula 3D vai no vértice como `rgb / VFX_HDR_SCALE` (`8`); o shader multiplica por `8`. `transform[12]` = base por linhas + origem (`Transform3D` do Godot). `cull` vale com e sem shader (padrão `back`). `shader.uniform_count + sampler_count <= VFX_MAX_UNIFORMS`. `VfxTrail3d.hdr_scale[3]` guarda o máximo por canal para recompor a rampa linear a partir dos bytes de `VfxGradient`.

### 5. Ordem de `#include`
- `#include "rlgl.h"` fica sempre depois de `raylib.h` (que chega via `vfx.h`), em `vfx_screen.c`, `vfx_shader.c`, `vfx_glow.c`, `vfx_trail.c` e nos arquivos 3D: ambos definem/usam `Matrix`, e a ordem inversa quebra a compilação. Isso fura de propósito a ordem alfabética.

### 6. Pós-processamento (`vfx_screen.c`)
- `vfx_screen_shake` é sem estado, derivado só de `(effect_seed, layer, elapsed)`. `vfx_screen_draw` exige nenhum alvo ativo na chamada.
- `pp[2]` usa `R16G16B16A16` em linear; sem `EXT_color_buffer_float` degrada para 8 bits e avisa em `pp_degraded`.
- `begin_copy` usa `BLEND_CUSTOM` (`RL_ONE`, `RL_ZERO`): `BLEND_ALPHA` elevaria o alfa ao quadrado. `copy_rt` usa altura negativa para inverter o Y do FBO. `chain` recebe o ponteiro `k` para encadear com um passe prévio (glow).
- `ENCODE_SRC` converte linear→sRGB com `x > 0.0 ? min(x, 1.0) : 0.0` (NaN→`0`, +Inf→`1`, alfa intacto) e é pulado em efeitos sRGB.

### 7. Gerenciador de shaders (`vfx_shader.c`)
- `VFX_INTERNAL_SLOTS = 7` separa os slots `"__*"` (glow 3, HDR 2, encode 1, trail linear 1) da cota de usuário de `VFX_MAX_LAYERS`; o prefixo `__` é recusado a shaders de usuário.
- Ao atingir `VFX_MAX_LAYERS` shaders de usuário, `vfx_shader_store` valida o identificador, copia o fonte imediatamente (evitando UAF caso `source` aponte para `vfx_shader_source`), valida metadados `@range`/`@color` via `vfx_shader_meta_json` antes da evicção (em tabela cheia, carga com anotação inválida falha sem evictar residente nem alterar a ordem LRU) e só então aplica evicção **LRU** via contador `unsigned long long` de 64 bits (`used_seq` atualizado em `store`, `ready` e `vfx_shader_source`), protegendo slots internos `"__*"` e todos os shaders do efeito ativo (`vfx_shader_set_active(&effect)` em `vfx_load_json`, cobrindo `SHADER`, `SCREEN` e `PARTICLES3D`). O slot evictado libera GPU/memória via `UnloadShader` + `free` + `memset`; se todos os `VFX_MAX_LAYERS` estiverem pinados pelo efeito ativo, recusa com erro explícito sem remover nenhum ativo (`DESC-004`). Para revisita após evicção e troca de efeito saindo de `32/32` pinados, `vfx_shader_missing` / `vfx_shader_active_missing` sinalizam ausência no runtime para recarga sob demanda no desktop (`src/main.c`) e no editor web (`web/carga_shaders.js` + `web/app.js`, que reinstala pendentes após `vfx_load_json` atualizar os pins).
- `u_time`/`u_frame` recebem `elapsed` local ao `start` no 2D e o frame do efeito nos materiais 3D. `vfx_shader_post` usa altura negativa na fonte (FBO invertido).

### 8. Glow (`vfx_glow.c`, `vfx_glow_src.c`)
- O pipeline espelha o Godot 4.7.2 Forward+ em alvos `RGBA16F` com passes internos `BLUR`, `UP`, `ADD`. Se qualquer FBO float ficar incompleto (WebGL2 sem `EXT_color_buffer_float`), libera todos os alvos e desliga o glow.
- Os shaders operam em coordenadas de imagem top-down (`n.y - 1 - linha`) e fixam as constantes do Godot: `cap=12`, `strength=1`, `bloom=0`, `exposure=1`, `WL=luma/12`.
- O upsample é B-spline bicúbico de 4 toques (`tonemap.glsl` L266-330) e depende de `TEXTURE_FILTER_BILINEAR` e `TEXTURE_WRAP_CLAMP`.
- Motivo geral: paridade matemática com o Godot, sem NaN/+Inf nem falha silenciosa em alvo LDR.

### 9. Rastro 2D e texturas lineares
- O rastro 2D é analítico e sem estado: `vfx_trail_point` recalcula pontos passados a cada quadro (seek sem dependência de ordem). `ribbon_triangles` chama `rlDrawRenderBatchActive` antes e depois de `rlDisableBackfaceCulling`, para a fita aparecer em qualquer orientação sem vazar o estado de culling para o batch vizinho.
- Mipmaps de textura 3D em linear são gerados na CPU: média 2x2 simples de bytes em gama (`mip_down`, descarta coluna/linha ímpar, sem ponderar pelo alfa, como o Godot), sem `glGenerateMipmap`, convertidos nível a nível para `RGBA16F` por `half_of`. `half_of` supõe só normais IEEE-754, pois o menor positivo é `s2l(1/255) = 3e-4`. `RGBA16F` filtra no core do WebGL2; `RGBA32F` exigiria `OES_texture_float_linear`.

### 10. Contratos consolidados de validação, playback e 2D (`tests/`)
- **Protocolo dos testes & auxiliares (`harness.h`, `parse_check.c`):** `gpu_open()` sai com `SKIP_CODE` (`77`) sem OpenGL, mas erros de parser antes da janela falham com `1` (nunca `SKIP`); `pixel_at` converte o Y invertido de `RenderTexture` para coordenadas de tela. `parse_check` usa códigos `0` (aceito), `1` (recusado com erro em `stdout`) e `2` (falha de leitura), e `--schema` preserva LF byte a byte no Windows. `test_rng` usa referência externa de Marsaglia (`xorshift32`, seed `1`).
- **Limites estruturais & memória (`test_layers32.c`, `test_layer_end.c`):** `VFX_MAX_LAYERS = 32` e `sizeof(VfxEffect)` permanece em `[200000, 220000]` bytes (`~216856 B`); a seed de cada camada depende apenas da seed do efeito e do índice. `start` aceita inteiro em `[0, 1e6]`; `end` opcional aceita inteiro em `(start, 1e6]` (`0` = nunca) e desativa simulação/desenho/pós no próprio quadro `end`; `follow` é exclusivo de `3D` (padrão `true`).
- **Playback, recarga, reseed e `set_param` (`test_reload.c`, `test_reseed.c`, `test_set_param.c`):** `vfx_load_json` preserva `frame < duration` e zera `frame >= duration`, mantendo o efeito ativo em erro; `vfx_reseed` reinicia em `0` sem recarregar e reproduz RGBA idêntico à carga limpa. `vfx_set_param` mantém `frame` e efeito íntegro em erro/NaN; no `trail`, `width`/`velocity`/`gravity` são vivas e `duration`/`texture` estruturais; no `trail3d`, `length` (`1..600`) e `life` (`>= 1`) são vivas e `length_seconds` estrutural.
- **Aritmética 2D (`test_curve.c`, `test_gradient2d.c`, `test_flipbook.c`, `test_flash.c`, `test_particles.c`, `test_particle_draw.c`, `test_trail.c`, `test_trail_draw.c`):** curvas e gradientes viram `64` amostras na CPU com clamping nas pontas; `GradientTexture2D` projeta no centro do texel e espelha `2 - t` em `repeat = 2`. Flipbook trunca `(frame - start) * fps / 60` e omite índice `>= frames` ou folha ausente; flash decai linearmente com alfa 8 bits e satura soma em `255`. Partículas 2D têm lado base `8` px em escala `1`, ângulo `90°` para baixo, gravidade discreta a `60 Hz` e índice de curva arredondado `(int)(k/life*63 + 0.5)`; rastro 2D omite textura ausente e afina largura linearmente até `0` na janela `duration`.
- **Pós, shaders, glow e degradação (`test_screen.c`, `test_shader*.c`, `test_glow*.c`, `test_degradacao.c`, `test_hdr*.c`, `test_linear_*.c`):** shake soma deslocamentos em `float` com `A·(1−D)^elapsed` e RNG `(effect_seed, layer, elapsed)` antes de arredondar; passe identidade e `vfx_present` preservam RGBA e orientação vertical; erro de compilação preserva shader anterior, funciona com `LOG_NONE` e prioriza camada > interno > uniform; erros de anotação ficam no slot (sem truncar JSON em buffer curto). Glow aplica limiar após blur por `max(R,G,B)`, preserva alpha da cena, roda antes dos shaders de tela, ignora pesos `<= 0,01` como topo e reusa o último mip acima do topo; em `RGBA16F`, frente opaca sobre `+Inf` fica finita e soma aditiva pode ir a `65504` ou `+Inf` por driver. Degradação mantém aviso em `vfx_last_error` até recuperação ou desativação e recria alvos na troca de formato linear/sRGB (`ENCODE_SRC` roda uma vez).

## Consequências aceitas
- Todos os débitos `DESC-001`..`DESC-004` estão quitados (`vfx_shutdown()` libera alvos/caches em `vfx_screen.c`, `stage.c`, `vfx_glow.c`, `vfx_shader.c`, `vfx_material3d.c`, `vfx_tex3d.c` e `vfx_trail3d.c`, idempotente e reconstruível em recarga).
