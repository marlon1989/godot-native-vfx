# Issues de Desculpas (débito técnico removido dos comentários)

Origem: auditoria de comentários `/delete-comment` (swarm `comment-audit-and-ratchet`, relatórios #7, #8, #9 e #11 + lotes em `tests/`). Cada item era um comentário `shortcut:` ou convenção não verificada no fonte apagada do código; o improviso continua valendo até ser quitado, só deixou de estar escrito ao lado dele. Linhas são as originais, anteriores à remoção. Total: **27 desculpas** — **27 resolvidas (`DESC-001..DESC-027`)**, **0 abertas**.

Severidade: `alta` = comportamento incorreto ou falha silenciosa; `média` = limite artificial ou divergência do Godot; `baixa` = custo/ergonomia sem resultado errado.

| ID | Status | Subsistema | Arquivo | Severidade |
|---|---|---|---|---|
| DESC-001 | resolvida | Núcleo Runtime | `src/vfx.c` (cache de folhas) | alta |
| DESC-002 | resolvida | Núcleo Runtime | `src/vfx.c` (captura da tira) | média |
| DESC-003 | resolvida | Pós-processamento | `src/vfx_screen.c` | baixa |
| DESC-004 | resolvida | Gerenciador de Shaders | `src/vfx_shader.c` | média |
| DESC-005 | resolvida | Renderização 3D | `src/vfx_3d.c` | média |
| DESC-006 | resolvida | Simulação 3D | `src/vfx_particles3d.c` (`noise3`) | média |
| DESC-007 | resolvida | Simulação 3D | `src/vfx_particles3d.c` (`turbulence`) | alta |
| DESC-008 | resolvida | Rastro 3D | `src/vfx_trail3d.c` | média |
| DESC-009 | resolvida | Parser JSON | `src/vfx_json.c` | baixa |
| DESC-010 | resolvida | Editor Web | `web/app.js` | média |
| DESC-011 | resolvida | Editor Web | `web/painel.js` | baixa |
| DESC-012 | resolvida | Editor Web | `web/painel_uniforms.js` | baixa |
| DESC-013 | resolvida | Editor Web | `web/curva.js` | média |
| DESC-014 | resolvida | Importador Godot | `web/godot_import.js` (`caminho`) | média |
| DESC-015 | resolvida | Importador Godot | `web/godot_import.js` (`camadasDaInstancia`) | média |
| DESC-016 | resolvida | Importador Godot | `web/godot_prefab.js` | média |
| DESC-017 | resolvida | Simulação 3D (`one_shot`) | `src/vfx_particles3d.c` (via `tests/test_nascimento3d.c`) | baixa |
| DESC-018 | resolvida | Simulação 3D (`speed_random`) | `src/vfx_particles3d.c` | média |
| DESC-019 | resolvida | Simulação 3D (`turbulence` tempo) | `src/vfx_particles3d.c` | baixa |
| DESC-020 | resolvida | Importador Godot (`turbulence`) | `web/godot_import.js` | média |
| DESC-021 | resolvida | Testes 2D/3D (`end` câmera) | `tests/test_layer_end_draw.c` | baixa |
| DESC-022 | resolvida | Testes de Recarga (`M_RESET`) | `tests/test_reload.c` | baixa |
| DESC-023 | resolvida | Testes da Tira (`report_diff`) | `tests/test_strip.c` | baixa |
| DESC-024 | resolvida | Testes de Glow (`NaN` sRGB) | `tests/test_glow.c` | baixa |
| DESC-025 | resolvida | Testes de Glow (`half-float` subnormal) | `tests/test_glow_godot.c` | baixa |
| DESC-026 | resolvida | Testes JS (harness VM duplicado + JSON) | `tests/test_novo_restaura.js`, `tests/test_low_c.js`, `tests/test_gestos.js` | baixa |
| DESC-027 | resolvida | Testes JS (stubs permissivos e fila pendente) | `tests/test_low_c.js`, `tests/test_novo_restaura.js`, `tests/test_fila_correcoes.js`, `tests/test_salvar_em_voo.js` | baixa |

## Runtime C99 (Núcleo, Pós-processamento, Shaders)

### DESC-001 — Cache de folhas sem limite checado *(Resolvida)*
- **status:** `resolvida` (2026-11-20) — `src/vfx.c` (`vfx_sheet_texture`), `src/vfx_layer.h`, `tests/test_sheet_cache.c`.
- **subsistema:** Núcleo Runtime
- **arquivo:** `src/vfx.c`
- **linha_original:** `31-32`
- **comentario_original:** `/* shortcut: cache de folhas por nome, até VFX_MAX_LAYERS; falha de carga também fica em cache até o próximo vfx_load_json. */`
- **improviso:** `sheet_texture()` grava em `sheets[VFX_MAX_LAYERS]` sem checar `sheet_count < VFX_MAX_LAYERS` nem truncar `strcpy(sheets[sheet_count].name, name)`, e mantém em cache texturas cuja carga falhou (`tex.id == 0`) até o próximo `vfx_load_json`.
- **severidade:** alta (escrita fora do vetor / estouro de `name` em C).
- **correcao_sugerida / criterio_de_aceite:** checar `sheet_count < VFX_MAX_LAYERS` e o tamanho de `name`, sinalizando erro em `last_error`; não cachear falha de `LoadTexture` (ou permitir nova tentativa). Teste vermelho: efeito com mais de `VFX_MAX_LAYERS` folhas distintas devolve erro em `vfx_last_error()` sem corromper memória.
- **resolucao:** `vfx_sheet_texture` agora valida `len >= VFX_NAME_LEN`, rejeita `sheet_count >= VFX_MAX_LAYERS` com erro explícito `"sheet: ..."` em `last_error` e retorna `tex` sem cachear quando `tex.id == 0`; coberto por `tests/test_sheet_cache.c` com mutantes mortos.

### DESC-002 — Captura da tira depende de estado global e re-simula do zero *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx.h` (`VfxTarget`, `vfx_capture_strip_with`), `src/vfx_layer.h` (`vfx_sim_steps`), `src/vfx.c`, `tests/test_strip.c`.
- **subsistema:** Núcleo Runtime
- **arquivo:** `src/vfx.c`
- **linha_original:** `382-383`
- **comentario_original:** `/* shortcut: o flash usa o último alvo de vfx_draw (sem alvo, retorna 0); cada quadro re-simula do zero, custo quadrático na duração. Melhorar com efeitos longos (centenas de frames). */`
- **improviso:** `vfx_capture_strip()` depende do estado global implícito (`last_target`, `last_w`, `last_h`) da última chamada de `vfx_draw`, e `draw_strip_frame()` executa `resim()` desde o frame 0 para cada quadro da tira (custo O(N²)).
- **severidade:** média (retorna 0 sem alvo; lento em efeitos de centenas de frames).
- **correcao_sugerida / criterio_de_aceite:** receber alvo e dimensões explicitamente (ou separar a inicialização da captura) e simular incrementalmente de `0` até `duration` em O(N), restaurando o estado ao final. Aceite: tira de efeito longo com tempo linear em frames e saída byte a byte igual à atual.
- **resolucao:** `vfx_capture_strip_with(VfxTarget view, int every_n_frames, int on_stage)` recebe alvo e dimensões explícitos (com `vfx_capture_strip` mantido como wrapper para WASM/JS), reseta as camadas uma vez e avança incrementalmente via `advance_to()` em `O(N)` restaurando `frame` e `resim()` ao final (`baseline6g` caiu de `43,88s` para `16,24s` com 13 de 13 tiras com tamanho e hash idênticos à referência); coberto por `tests/test_strip.c` (`test_explicit_target_before_draw`, `test_linear_steps`) com mutantes mortos.

### DESC-003 — Alvos da cadeia de pós nunca liberados *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx.{h,c}`, `src/vfx_screen.{h,c}`, `src/stage.{h,c}`, `src/vfx_glow.{h,c}`, `src/vfx_shader.{h,c}`, `src/vfx_material3d.c`, `src/main.c`, `tests/test_shutdown.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx.h`, `src/vfx.c`, `src/vfx_screen.{h,c}`, `src/stage.{h,c}`, `src/vfx_glow.{h,c}`, `src/vfx_shader.{h,c}`, `tests/test_shutdown.c`.
- **subsistema:** Pós-processamento e Cadeia Linear
- **arquivo:** `src/vfx_screen.c`
- **linha_original:** `44`
- **comentario_original:** `/* shortcut: os alvos da cadeia ficam alocados até o fim do processo (sem vfx_shutdown). */`
- **improviso:** `pp[2]` (`load_pingpong`) permanece alocado na GPU durante toda a vida do processo por falta de `vfx_shutdown`; mesmo padrão nos caches estáticos de `stage.c`, `vfx_glow.c` e `vfx_shader.c`.
- **severidade:** baixa (processo curto; vaza só ao encerrar).
- **correcao_sugerida / criterio_de_aceite:** expor `vfx_shutdown()` que libere render textures, shaders e buffers de `vfx_screen.c`, `stage.c`, `vfx_glow.c` e `vfx_shader.c`. Aceite: chamar `vfx_shutdown()` duas vezes não falha e uma recarga depois dele reconstrói os recursos.
- **resolucao:** `vfx_shutdown()` exposta em `src/vfx.h` e chamada em `main.c`, liberando de forma idempotente FBOs, shaders e caches estáticos de `vfx_screen.c`, `stage.c`, `vfx_glow.c`, `vfx_shader.c`, `vfx_material3d.c` e `vfx.c`, reconstruindo recursos na recarga; coberto por `tests/test_shutdown.c`.
- **resolucao:** `vfx_shutdown()` exposta em `src/vfx.h` e implementada em `src/vfx.c` liberando `vfx_screen_shutdown()`, `vfx_glow_shutdown()`, `vfx_shader_shutdown()`, `stage_shutdown()`, `strip_png` e recursos do efeito ativo de forma idempotente; coberta por `tests/test_shutdown.c`.

### DESC-004 — Tabela de shaders sem remoção *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_shader.h`, `src/vfx_shader.c`, `src/vfx.h`, `src/vfx.c`, `src/main.c`, `CMakeLists.txt`, `web/carga_shaders.js`, `web/app.js`, `tests/test_shader_evict.c`, `tests/test_maquina_shaders.js`, `tests/test_wasm_estresse.js`.
- **subsistema:** Gerenciador de Shaders
- **arquivo:** `src/vfx_shader.c`
- **linha_original:** `90`
- **comentario_original:** `/* shortcut: no máximo VFX_MAX_LAYERS shaders do usuário (mais os internos, de nome "__...") guardados, sem remoção. */`
- **improviso:** a tabela estática `slots[VFX_MAX_LAYERS + VFX_INTERNAL_SLOTS]` não remove nem substitui entradas; depois de carregar mais de `VFX_MAX_LAYERS` nomes distintos de shader de usuário, novas cargas falham.
- **severidade:** média (sessão longa de edição de shaders esgota a cota).
- **correcao_sugerida / criterio_de_aceite:** descarte/evicção (LRU ou descarregar shaders não referenciados pelo efeito ativo) com `UnloadShader` e `free`. Aceite: carregar `VFX_MAX_LAYERS + 1` nomes distintos em sequência não falha e o shader do efeito ativo nunca é removido.
- **resolucao:** `vfx_shader_store` valida identificador, copia o fonte imediatamente (sem UAF em aliasing com `vfx_shader_source`), valida metadados `@range`/`@color` antes de evictar (preservando os `32` residentes e o LRU em erro) e evicta o slot de usuário menos recentemente usado (`used_seq`/`use_clock` 64-bit atualizado em `store`, `ready` e `vfx_shader_source`), protegendo slots internos `"__*"` e todos os shaders do efeito ativo (`vfx_shader_set_active(&effect)` em `vfx_load_json`, cobrindo `SHADER`, `SCREEN` e `PARTICLES3D`), liberando GPU/memória via `UnloadShader` + `free` + `memset` e recusando se todos os `32/32` estiverem ativos; `vfx_shader_missing` / `vfx_shader_active_missing` garantem recarga na revisita após evicção no desktop (`src/main.c`) e no editor web (`web/carga_shaders.js` + `web/app.js` com reinstalação de pendentes após `vfx_load_json` em trocas `32/32`); coberto por `tests/test_shader_evict.c`, `tests/test_maquina_shaders.js` e `tests/test_wasm_estresse.js` com `7` mutantes mortos isoladamente.

## Pipeline 3D e Parser JSON (C99)

### DESC-005 — `fixed_y` desenha como `enabled` *(Resolvida)*
- **status:** `resolvida` (2026-11-20) — `src/vfx_3d.c` (`draw_facing`, `camera_axes`, `mesh_matrix`), `tests/test_billboard_fixed_y.c`.
- **subsistema:** Renderização 3D
- **arquivo:** `src/vfx_3d.c`
- **linha_original:** `137-138`
- **comentario_original:** `/* Uma partícula: quad no plano da base (billboard none) ou de frente para a câmera. shortcut: fixed_y desenha como enabled (o eixo y não é travado para cima na câmera). */`
- **improviso:** `draw_particle` trata `VFX_BB_FIXED_Y` igual a `VFX_BB_ENABLED` (`else draw_facing(...)`), girando a quad livremente para a câmera sem travar o eixo Y no Y do mundo.
- **severidade:** média (divergência visual do `BILLBOARD_FIXED_Y` do Godot).
- **correcao_sugerida / criterio_de_aceite:** em `draw_facing` e `mesh_matrix`, quando `c->billboard == VFX_BB_FIXED_Y`, fixar `up` em `(0, 1, 0)` do mundo em vez do Y da matriz de visão. Aceite: oráculo/teste com câmera inclinada mostra a quad vertical.
- **resolucao:** `draw_facing` trava `up` em `(0, 1, 0)` para `VFX_BB_FIXED_Y` e `camera_axes` zera `f.y` (com fallback `f.z = -1` se `fx^2 + fz^2 < 1e-12`) quando `fixed_y` está ativo em `mesh_matrix`; coberto por `tests/test_billboard_fixed_y.c` (quad e malha `.obj`) com mutantes mortos.

### DESC-006 — `noise3` não é curl noise *(Resolvida)*
- **status:** `resolvida` (2026-11-20) — `src/vfx_noise3d.h`, `src/vfx_noise3d.c`, `src/vfx_particles3d.c`, `tests/test_turbulencia3d.c`.
- **subsistema:** Simulação 3D
- **arquivo:** `src/vfx_particles3d.c`
- **linha_original:** `232`
- **comentario_original:** `/* shortcut: ruído senoidal barato e determinístico em [-1,1]^3; não é o curl noise do Godot. */`
- **improviso:** `noise3` usa combinação trigonométrica simples (`sinf`/`cosf`) no lugar do campo de curl noise 3D do Godot.
- **severidade:** média (turbulência com perfil diferente do Godot).
- **correcao_sugerida / criterio_de_aceite:** implementação determinística de curl noise 3D (rotacional de campo potencial gradient/simplex) alinhada ao `ParticleProcessMaterial`. Aceite: oráculo medido com tolerância e teto de SE fixados antes da implementação.
- **resolucao:** portado o pipeline `grad`/`noise` 4D + `noise_3x` + `curl_3d` + `get_noise_direction` do `ParticleProcessMaterial` do Godot 4.7.2-stable em `src/vfx_noise3d.{h,c}` (sem fator `TAU` extra em `noise_freq`), preservando paridade `Sparks` 6/6, `Projectile` 12/12 e `Impactos Tardios` 6/6.

### DESC-007 — `turbulence` ignora `strength` *(Resolvida)*
- **status:** `resolvida` (2026-11-20) — `src/vfx_noise3d.c`, `src/vfx_particles3d.c`, `src/vfx_json3d.c`, `tests/test_turbulencia3d.c`, `tests/test_vfx_json3d.c`.
- **subsistema:** Simulação 3D
- **arquivo:** `src/vfx_particles3d.c`
- **linha_original:** `243-245`
- **comentario_original:** `/* Turbulência do ParticleProcessMaterial: ... shortcut: n vem de noise3 (um período TAU por unidade de ruído), não do curl noise; strength não entra. */`
- **improviso:** `turbulence` usa a direção unitária de `noise3` em vez de curl noise e ignora `t->strength`, que `vfx_json3d.c` parseia mas a simulação nunca aplica.
- **severidade:** alta (parâmetro aceito no JSON sem efeito: falha silenciosa).
- **correcao_sugerida / criterio_de_aceite:** usar curl noise real e aplicar `t->strength` ao módulo/taxa da turbulência como o `ParticleProcessMaterial`. Aceite: teste com `strength` 0 e 2 produz deslocamentos distintos.
- **resolucao:** `vfx_noise_direction` aplica `adj_contrast = max(strength - 1, 0) * 70` no `epsilon = 0.001 + adj_contrast` do `curl_3d` e `mix(0.9 * dir, dir, strength - 9)` exatamente como o `ParticleProcessMaterial` do Godot 4.7.2-stable, e `src/vfx_json3d.c` restringe `turbulence.strength` à faixa `[0.01, 20]` (evitando vetor nulo em `strength = 0`); coberto por `tests/test_turbulencia3d.c` e `tests/test_vfx_json3d.c` com 4 mutantes mortos.

### DESC-008 — Rastro 3D omite 7 comportamentos do `GPUTrail3D.gd` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_trail3d.{h,c}`, `src/vfx_3d.c`, `src/vfx_shader.{h,c}`, `tests/test_trail3d.c`, `tests/test_trail3d_dewiggle.c`.
- **subsistema:** Rastro 3D
- **arquivo:** `src/vfx_trail3d.c`
- **linha_original:** `1-9`
- **comentario_original:** `/* Rastro 3D (Fase 6E): ... shortcut (simplificações em relação ao GPUTrail3D.gd): dewiggle não existe...; clip_overlaps não existe...; snap_to_transform fica sempre ligado...; vertical_texture não existe...; fixed_fps é 60 fixos (VFX_FPS)...; delay_trails_start fica no ProjectileMove.gd... (a fase da rolagem difere do atraso vezes scroll); o billboard não desloca a origem meia largura ao longo do movimento, como _update_billboard_transform faz. */`
- **improviso:** faltam `dewiggle`, `clip_overlaps` e `vertical_texture`; `snap_to_transform` fica sempre ativo; `fixed_fps` é fixo em 60 (`VFX_FPS`); a fase da rolagem conta de `start` e não de `ready` (diverge em `delay * scroll` com `delay_trails_start`); o billboard não desloca a origem meia largura, ao contrário de `_update_billboard_transform`.
- **severidade:** média.
- **correcao_sugerida / criterio_de_aceite:** correção de UV para `dewiggle`, deslocamento de meia largura no billboard e offset inicial de fase de `scroll` que compense `delay_trails_start`; os demais itens entram só se um prefab real os usar. Aceite: um item por lote, com oráculo Godot.
- **resolucao:** corrigidas as 2 divergências reais ativas escolhidas na Opção 1: (a) `vfx_3d_draw` passa o `frame` global no `VfxTrailView` e `scroll_phase` aplica `posmod` em `double` (`fmod(frame * speed, VFX_FPS) / VFX_FPS`) em `u_uv_offset` após o `dewiggle`, mantendo `color_ramp` sem rolagem (`GPUTrail3D.gd:184–185`), e (b) implementado `dewiggle` projetivo para UV e rampa RGBA (`TRAIL_LIN_VS` + `TRAIL_LIN_SRC` em `"__vfx_trail_lin"` via `vfx_shader_set_vs` + `rlNormal3f(w, 0, 0)`, com guarda `fragScale != 0.0`, ramo direto sRGB sem HDR, reset de normal `(0, 0, 0)` em `draw_strip` e `vfx_shader.c` endurecido contra aliasing em `reset_slot` e OOM em `build_pair`/`set_vs`), ativo em `linear`, `srgb` + HDR e `srgb` sem HDR; provado em `.ai/decisions/0005-pipeline-3d-e-parser-json.md` o cancelamento do deslocamento do billboard para o caso não degenerado `basis[1] × tangent != 0`. Residuais explicitamente aceitos documentados na ADR 0005: `clip_overlaps` de `flags = 46` (em `vfx_Projectile01.tscn`, sem efeito em trajetórias retilíneas mas ausente para curvas auto-intersectantes), reamostragem `fixed_fps = 75 -> 60 Hz` (`10` vs `12` amostras em `0.16s`), ramo paralelo `basis[1] × tangent == 0`, `vertical_texture` (`false`) e `snap_to_transform` (`false` em `flags = 46`). Coberto por `tests/test_trail3d.c` e `tests/test_trail3d_dewiggle.c` com 7 mutantes (`M1`–`M6b`) mortos isoladamente.

### DESC-009 — Linha de erro por camada estimada por `strstr` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_json.c`, `src/vfx_json_int.h`, `tests/test_vfx_json.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_json.c`, `src/vfx_json_int.h`, `tests/test_vfx_json.c`.
- **subsistema:** Parser JSON
- **arquivo:** `src/vfx_json.c`
- **linha_original:** `29-30`
- **comentario_original:** `/* shortcut: a linha da camada i é a da i-ésima chave "type" do texto; erra se outro objeto usar essa chave ou se uma camada não tiver "type". Melhorar ao ter o parser próprio. */`
- **improviso:** `layer_line()` estima a linha de `layers[i]` procurando por `strstr` a `(i+1)`-ésima ocorrência de `"type"`; erra se outro objeto contiver `"type"` ou se uma camada omitir `"type"`.
- **severidade:** baixa (só a linha mostrada no erro fica errada).
- **correcao_sugerida / criterio_de_aceite:** percorrer o texto respeitando strings e profundidade de `{`/`[` (como `root_line()`) para achar o array `"layers"` e o início de cada `layers[i]`. Aceite: JSON com `"type"` aninhado fora de `layers` e camada sem `"type"` reportam a linha correta.
- **resolucao:** `root_key`/`parse_layers`/`next_sibling`/`skip_str` em `src/vfx_json.c` escaneiam `"layers"` respeitando strings e profundidade de `{`/`[`; coberto por `tests/test_vfx_json.c`.
- **resolucao:** `layer_line()` em `src/vfx_json.c` agora usa scanner JSON com profundidade e strings para localizar `"layers"` e o início de cada `layers[i]`; coberto por `tests/test_vfx_json.c`.

## Editor Web

### DESC-010 — Espera heurística de dois quadros para ler erro de shader *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_shader.{h,c}`, `src/vfx.c`, `web/app.js`, `tests/test_shader.c`, `tests/test_maquina_shaders.js`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx.c`, `src/vfx_shader.{h,c}`, `web/app.js`, `tests/test_palco_tira.js`, `tests/test_fila_painel.js`.
- **subsistema:** Núcleo do Editor
- **arquivo:** `web/app.js`
- **linha_original:** `62`
- **comentario_original:** `// shortcut: o shader compila no próximo desenho e dois quadros bastam (heurística; aba oculta só mostra o erro ao voltar). Melhorar com um sinal do runtime.`
- **improviso:** `doisQuadros()` espera 2 `requestAnimationFrame` antes de consultar `vfx_last_error()` depois de `vfx_load_json`; com a aba oculta o erro só aparece ao voltar.
- **severidade:** média (condição de corrida por tempo).
- **correcao_sugerida / criterio_de_aceite:** compilar shaders de forma explícita na carga ou expor sinal/callback determinístico do runtime C quando a compilação terminar ou falhar. Aceite: erro de shader aparece sem depender de quadros, inclusive em aba oculta.
- **resolucao:** `vfx_shader_compile`/`vfx_shader_prepare` compilam e validam uniforms sincronamente na carga e `doisQuadros()` foi removida de `web/app.js`; coberto por `tests/test_shader.c` e `tests/test_maquina_shaders.js`.
- **resolucao:** `vfx_load_json` / `vfx_load_shader` chamam `vfx_shader_prepare` / `vfx_shader_compile` em `src/vfx_shader.c` compilando shaders e checando uniforms de forma síncrona na carga; `doisQuadros()` foi removida de `web/app.js`.

### DESC-011 — Slider preso à faixa do esquema *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/painel.js`, `tests/test_editor.js`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/painel.js`, `tests/test_editor.js`.
- **subsistema:** Painel
- **arquivo:** `web/painel.js`
- **linha_original:** `4`
- **comentario_original:** `// shortcut: valor do JSON fora da faixa do slider aparece preso na faixa; melhorar com faixa que acompanha o valor.`
- **improviso:** sliders usam `spec.min`/`spec.max` estáticos do esquema; valor válido do JSON fora dessa faixa aparece preso na extremidade.
- **severidade:** baixa (o JSON não muda; só a exibição engana).
- **correcao_sugerida / criterio_de_aceite:** expandir `min`/`max` do slider (ou indicar faixa excedida) quando o valor do JSON ultrapassar os limites do esquema. Aceite: valor fora da faixa aparece sem ser reescrito.
- **resolucao:** `expandirFaixa(e, valor)` em `web/painel.js` expande `min`/`max` e `step = "any"` sem truncar o JSON; coberto por `tests/test_editor.js`.
- **resolucao:** `expandirFaixa(e, valor)` em `web/painel.js` expande `min`/`max` e ajusta `step = "any"` do `<input type="range">` sem truncar nem reescrever o JSON; coberto por `tests/test_editor.js`.

### DESC-012 — Controle para uniform eliminado pelo driver *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_shader.{h,c}`, `web/painel_uniforms.js`, `tests/test_shader_meta.c`, `tests/test_editores.js`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_shader.c`, `web/painel_uniforms.js`.
- **subsistema:** Painel Uniforms
- **arquivo:** `web/painel_uniforms.js`
- **linha_original:** `4`
- **comentario_original:** `// shortcut: uniform anotado que o driver eliminou (não usado) ganha controle que não faz nada; melhorar checando GetShaderLocation.`
- **improviso:** o painel gera controle para toda anotação `@range`/`@color` do `.fs`, mesmo quando o driver GLSL eliminou o uniform.
- **severidade:** baixa.
- **correcao_sugerida / criterio_de_aceite:** filtrar ou marcar como inativos no runtime C com `GetShaderLocation(shader, name) >= 0` ao montar `vfx_shader_uniforms_json`. Aceite: uniform não usado não ganha controle, ou aparece desabilitado.
- **resolucao:** `vfx_shader_meta_for` checa `GetShaderLocation(*sh, name) < 0` com `s->loaded && !s->cerr[0] && s->sh.id > 0` emitindo `"active":false`, e `controlesShader()` omite controles inativos; coberto por `tests/test_shader_meta.c` e `tests/test_editores.js`.
- **resolucao:** `vfx_shader_meta_for` + `meta_json` em `src/vfx_shader.c` checam `GetShaderLocation(*sh, a.name) < 0` e marcam `"active":false`, e `web/painel_uniforms.js` omite controles com `a.active === false`.

### DESC-013 — Eixo vertical da curva fixo na criação *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/curva.js` (`lerPonteiro`, `arrastarCurva`, `zoomCurva`, `montarCurva`), `tests/test_gestos.js`.
- **subsistema:** Editor de Curva
- **arquivo:** `web/curva.js`
- **linha_original:** `2-3`
- **comentario_original:** `// shortcut: o eixo vertical é fixo na criação do editor (de min(0, pontos) a max(2, pontos)); para valores` / `// fora dele, edite o JSON; melhorar com zoom vertical.`
- **improviso:** `faixaDaCurva(pontos)` fixa `ed.f` uma única vez em `montarCurva`; pontos fora de `[min(0, pontos), max(2, pontos)]` não são editáveis pela UI e exigem edição manual do JSON.
- **severidade:** média.
- **correcao_sugerida / criterio_de_aceite:** zoom/pan vertical ou expansão dinâmica do intervalo ao mover/digitar pontos fora da faixa inicial. Aceite: ponto com valor fora da faixa inicial é editável pela UI.
- **resolucao:** `arrastarCurva` passa `solto = true` em `lerPonteiro` (faixa livre até `±CURVA_LIMITE = 1e6`) expandindo dinamicamente `ed.f`, `comecarArrastoCurva`/`onpointercancel` salvam e restauram `ed.fAntes`, e `zoomCurva` (`cv.onwheel`) amplia/reduz a faixa vertical mantendo sempre todos os pontos existentes dentro da área visível (`minY..maxY`); coberto por `tests/test_gestos.js` com 3 mutantes (`M1`–`M3`) mortos isoladamente.

## Importador Godot

### DESC-014 — Texturas assumidas em `Textures/` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/godot_import.js` (`indexarImports`, `caminho`), `web/app.js` (`coletarImports`, `leitorDeRecursos`), `tests/godot_import_util.js`, `tests/test_godot_import.js`.
- **subsistema:** Importador Godot
- **arquivo:** `web/godot_import.js`
- **linha_original:** `26`
- **comentario_original:** `// shortcut: o .godot não guarda a pasta de origem; no demo todas as texturas importadas estão em Textures/.`
- **improviso:** `caminho(res)` assume que toda textura `.godot/imported/<nome>-<hash>.ctex` vem de `demo/Textures/<nome>`; perde subpastas reais se existirem.
- **severidade:** média (textura errada ou ausente em outro projeto).
- **correcao_sugerida / criterio_de_aceite:** ler o `.import` correspondente ou receber um mapa `res://` real do projeto. Aceite: textura em subpasta resolve ao caminho original.
- **resolucao:** `GodotImport.indexarImports` indexa pares `res://.godot/imported/... -> source_file` a partir de arquivos `.import`; `web/app.js` (`coletarImports`/`leitorDeRecursos` sobre `/sprites/demo`) e `tests/godot_import_util.js` populam `ler.importados`, e `caminho(res, r)` resolve subpastas reais via mapa e falha alto se um recurso `.godot/imported/` não existir no mapa fornecido (preservando fallback apenas sem mapa); coberto por `tests/test_godot_import.js` e prefabs reais com 2 mutantes (`M4`–`M5`) mortos isoladamente.

### DESC-015 — Instância de prefab ignora o transform da raiz *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/godot_prefab.js` (`importarSub`), `web/godot_import.js` (`transformDaInstancia`, `camadasDaInstancia`), `tests/test_godot_prefab.js`.
- **subsistema:** Importador Godot
- **arquivo:** `web/godot_import.js`
- **linha_original:** `361`
- **comentario_original:** `// shortcut: instância sem transform usa a identidade, não o da raiz do prefab; ler a raiz se algum prefab tiver.`
- **improviso:** `camadasDaInstancia` aplica só `P = transformacao(no, r)` e ignora o `transform` do nó raiz do `.tscn` instanciado (`mundo()` devolve `IDENTIDADE` quando `no.pai === undefined`).
- **severidade:** média (posição/rotação erradas se um prefab tiver transform na raiz).
- **correcao_sugerida / criterio_de_aceite:** compor `matriz(raiz.props.transform)` antes de `c.transform` ao importar instâncias de `.tscn`. Aceite: prefab de teste com raiz transladada importa na posição correta.
- **resolucao:** `prefab.importarSub` retorna `{ layers, texto }` sem reler o arquivo (`ler` chamado 1 vez por instância) e `transformDaInstancia` usa `raiz.props.transform` (composto com `mundo(pai)`) quando o nó da instância omite `transform`, enquanto um `transform` explícito na instância continua sobrescrevendo o da raiz como no Godot; coberto por `tests/test_godot_prefab.js` com 2 mutantes (`M3` e `M4`) mortos isoladamente.

### DESC-016 — Tempo de voo do projétil fixo *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/godot_prefab.js`, `tests/test_godot_prefab.js`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/godot_prefab.js`, `tests/test_godot_prefab.js`.
- **subsistema:** Importador Godot (prefabs)
- **arquivo:** `web/godot_prefab.js`
- **linha_original:** `7`
- **comentario_original:** `// shortcut: tempo de voo fixo, sem colisão física; trocar quando houver colisão.`
- **improviso:** `VOO = 90` fixa o voo em 90 quadros (1,5 s) em vez de calcular o instante real de impacto.
- **severidade:** média (`end` das camadas e `start` de `Impact/` ficam errados se a velocidade ou a distância mudar).
- **correcao_sugerida / criterio_de_aceite:** calcular o quadro de contato por colisão física (ex.: com `floor` ou a geometria da cena) para derivar `end` das camadas e `start` de `Impact/`. Aceite: prefab com outra velocidade gera `Impact/` no quadro de contato calculado.
- **resolucao:** `quadrosDeVoo(vel, r)` calcula o impacto via interseção raio × OBB contra `StaticBody3D`/`CollisionShape3D`/`BoxShape3D` mantendo `90` apenas como fallback sem colisor; coberto por `tests/test_godot_prefab.js`.
- **resolucao:** `quadrosDeVoo(vel, r)` em `web/godot_prefab.js` calcula o contato por interseção raio × OBB contra `StaticBody3D`/`CollisionShape3D`/`BoxShape3D` (com fallback `VOO = 90` sem colisor no caminho); coberto por `tests/test_godot_prefab.js`.

## Testes 3D (inferência sem fonte do Godot)

### DESC-017 — Limite inteiro `t_i >= life - 1` do `one_shot` inferido sem ler o fonte do Godot *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_nascimento3d.c`, `.ai/decisions/0005-pipeline-3d-e-parser-json.md`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_nascimento3d.c`, `.ai/decisions/0005-pipeline-3d-e-parser-json.md`.
- **subsistema:** Simulação 3D (`one_shot`)
- **arquivo:** `tests/test_nascimento3d.c` / `src/vfx_particles3d.c` (`birth_age`)
- **linha_original:** `1-6` (`tests/test_nascimento3d.c`)
- **comentario_original:** `/* ... F1b: one_shot não emite a partícula com 0 < t_i no último quadro do ciclo (t_i >= life − 1). Regra inferida de medição em harness de rascunho (24 seeds, 2026-11-09...); o mecanismo do Godot não foi lido no fonte. O limite inteiro (t_i == life − 1 fica de fora) é convenção. */`
- **improviso:** a exclusão de `t_i == life - 1` no `one_shot` foi adotada como convenção empírica a partir de 24 seeds sem confirmar no shader/C++ do `GPUParticles3D` do Godot 4.7.2.
- **severidade:** baixa (regra empírica já calibrada contra 24 seeds, mas sem prova no fonte do Godot).
- **correcao_sugerida / criterio_de_aceite:** inspecionar o código-fonte real do `GPUParticles3D` / shader padrão do Godot 4.7.2 para confirmar se o caso exato `t_i == life - 1` emite ou não, registrando a confirmação no ADR `0005` ou ajustando `birth_age` com teste se divergir.
- **resolucao:** confirmado contra `particles.glsl` (`restart_phase < system_phase`) e `particles_storage.cpp` (`emitting = false` na virada `life`) + oráculo de 48 seeds (`q38`), registrado na ADR `0005` e reforçado em `tests/test_nascimento3d.c`.
- **resolucao:** confirmada a equivalência com `particles.glsl` (`restart_phase < system_phase` estrito no passo `life - 1`) e `particles_storage.cpp` (`emitting = false` na virada de fase) do Godot 4.7.2, registrada na ADR `0005` e reforçada em `tests/test_nascimento3d.c` (`vfx_seek(10)`).

### DESC-018 — `turbulence.speed_random` atua como multiplicador por partícula com consumo de RNG em vez do eixo `w` do ruído 4D *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_particles3d.{h,c}`, `tests/test_turbulencia3d.c`, `tests/test_godot_ref.c`, `tests/fixtures/6h/baseline_srgb.txt`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_particles3d.{h,c}`, `tests/test_turbulencia3d.c`, `tests/fixtures/6h/baseline_srgb.txt`, `tests/test_godot_ref.c`, `tests/test_particles3d.c`.
- **subsistema:** Simulação 3D (`turbulence`)
- **arquivo:** `src/vfx_particles3d.c` (`spawn_look`, `turbulence`)
- **linha_original:** `157, 224`
- **comentario_original:** *(identificado na inspeção do `ParticleProcessMaterial` do Godot 4.7.2-stable durante o lote `DESC-006`/`DESC-007`)*
- **improviso:** `spawn_look` sorteia `q->speed_mul = 1.0f - c->turbulence.speed_random * uni(s)` consumindo 1 chamada de RNG por partícula e multiplica `t->speed[0..2]`, enquanto no Godot `turbulence_noise_speed_random` é a 4ª componente (`w`) do vetor `noise_time = TIME * vec4(turbulence_noise_speed, turbulence_noise_speed_random)` sem sorteio no nascimento.
- **severidade:** média (divergência do Godot e consumo extra de RNG no nascimento).
- **correcao_sugerida / criterio_de_aceite:** remover `q->speed_mul` e o sorteio em `spawn_look`, passando `tsec * t->speed_random` em `p[3]` de `vfx_noise_direction`, e revalidar os testes de paridade e snapshots dependentes da sequência de RNG.
- **resolucao:** `q->speed_mul` e sorteio RNG removidos (`12` sorteios/partícula), `p[3] = tsec * t->speed_random` em `turbulence()`, `baseline_srgb.txt` revalidado e `test_godot_ref.c` usando média arredondada de 4 seeds espaçadas; coberto por `tests/test_turbulencia3d.c`.
- **resolucao:** `q->speed_mul` e o sorteio `uni(s)` em `spawn_look` removidos (12 sorteios/partícula); `p[3] = tsec * t->speed_random` em `vfx_noise_direction`, com `baseline_srgb.txt` atualizada e suíte `test_turbulencia3d.c` + paridade Godot verdes.

### DESC-019 — Tempo do ruído da turbulência usa a idade da partícula (`q->age * DT`) em vez do `TIME` global *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_particles3d.c`, `tests/test_turbulencia3d.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `src/vfx_particles3d.c`, `tests/test_turbulencia3d.c`.
- **subsistema:** Simulação 3D (`turbulence`)
- **arquivo:** `src/vfx_particles3d.c` (`turbulence`)
- **linha_original:** `222`
- **comentario_original:** *(identificado na inspeção do `ParticleProcessMaterial` do Godot 4.7.2-stable durante o lote `DESC-006`/`DESC-007`)*
- **improviso:** `turbulence()` calcula `tsec = q->age * DT` por partícula, enquanto o shader do Godot usa o uniform global `TIME` do efeito em `noise_time`.
- **severidade:** baixa (só afeta camadas com `turbulence.speed != [0,0,0]` ou quando combinado com `DESC-018` em emissões contínuas).
- **correcao_sugerida / criterio_de_aceite:** propagar o tempo global do quadro (`frame * DT`) até `turbulence()` em vez de `q->age * DT`. Aceite: partículas nascidas em quadros distintos na mesma posição amostram o mesmo campo de turbulência no mesmo quadro global.
- **resolucao:** `EmissionFrame.time = (float)frame * DT` propagado em `vfx_p3d_step` -> `advance` -> `step_one` -> `turbulence`; coberto por `tests/test_turbulencia3d.c`.
- **resolucao:** `EmissionFrame.time = (float)frame * DT` propagado de `vfx_p3d_step` até `turbulence(q, &c->turbulence, frame->time)`; coberto por `test_tempo_global_turbulencia` em `tests/test_turbulencia3d.c`.

### DESC-020 — Importador Godot descarta `turbulence_initial_displacement_min/max` em silêncio *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `web/godot_import.js` (`turbulencia`), `tests/test_godot_import.js`.
- **subsistema:** Importador Godot (`turbulence`)
- **arquivo:** `web/godot_import.js` (`turbulencia`)
- **linha_original:** `185-194`
- **comentario_original:** *(identificado na inspeção do `ParticleProcessMaterial` do Godot 4.7.2-stable durante o lote `DESC-006`/`DESC-007`)*
- **improviso:** `turbulencia(pm)` em `web/godot_import.js` ignora `turbulence_initial_displacement_min` e `turbulence_initial_displacement_max` sem importar nem falhar alto quando diferentes de zero.
- **severidade:** média (descarte silencioso de propriedade do `ParticleProcessMaterial`).
- **correcao_sugerida / criterio_de_aceite:** falhar alto no importador quando `turbulence_initial_displacement_min` ou `turbulence_initial_displacement_max` for diferente de `0` (ou suportar o deslocamento inicial `noise_direction * mix(min, max, rand)` no runtime e no schema JSON).
- **resolucao:** `turbulencia(pm)` agora falha alto com `Error("turbulence_initial_displacement não suportado")` quando `turbulence_enabled === true` e `turbulence_initial_displacement_min` ou `_max` difere de `0` (mantendo retorno `null` sem erro quando `turbulence_enabled` está desligada); coberto por `tests/test_godot_import.js` com 2 mutantes (`M1` e `M2`) mortos isoladamente.

## Testes 2D / Playback (auditoria de comentários)

### DESC-021 — Câmera padrão replicada à mão em `test_layer_end_draw.c` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/harness.h`, `tests/test_layer_end_draw.c`, `tests/test_draw_trail3d.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/harness.h`, `tests/test_layer_end_draw.c`, `tests/test_draw_trail3d.c`.
- **subsistema:** Testes de Renderização (`end`)
- **arquivo:** `tests/test_layer_end_draw.c`
- **linha_original:** `180`
- **comentario_original:** `/* Câmera padrão do efeito, escrita à mão (como em test_draw_trail3d): position (0,2,6), target (0,-0.5,0), fov 50. */`
- **improviso:** o teste replica manualmente os literais da câmera padrão (`position (0,2,6)`, `target (0,-0.5,0)`, `fov 50`) para projetar o ponto de referência (assim como `test_draw_trail3d`), podendo dessincronizar se os padrões de câmera mudarem no runtime.
- **severidade:** baixa (cópia em teste sem erro atual).
- **correcao_sugerida / criterio_de_aceite:** derivar o ponto de projeção a partir de uma constante/helper compartilhado da câmera padrão em `src/` ou em `tests/harness.h`.
- **resolucao:** `default_camera_3d()` e constantes `VFX_TEST_CAM_*` extraídos para `tests/harness.h` e compartilhados entre `test_layer_end_draw.c` e `test_draw_trail3d.c`.
- **resolucao:** constantes `VFX_TEST_CAM_*` e helper `default_camera_3d()` extraídos para `tests/harness.h` e compartilhados por `test_layer_end_draw.c` e `test_draw_trail3d.c`.

### DESC-022 — Casos `M_RESET` em `test_reload.c` omitem comparação pixel a pixel *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_reload.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_reload.c`.
- **subsistema:** Testes de Recarga
- **arquivo:** `tests/test_reload.c`
- **linha_original:** `14`
- **comentario_original:** `/* Quadros de A antes da recarga, dois casos: ... Quando esse frame é >= a duração de B, o vfx_load_json volta ao frame 0 e esse B é pulado: o número do frame do reset já é conferido em check_frame_zerado, e refazer H1 e a referência custava tempo (o teste reload caiu de ~57 s para ~27 s no CTest). Quando A dá a volta, B começa do frame 0 e é comparado normalmente. */`
- **improviso:** nos casos `m = 30` em que `frame_A >= B.duration`, `test_reload` pula a comparação RGBA e confia apenas em `check_frame_zerado` (`vfx_frame() == 0`) para economizar tempo no CTest.
- **severidade:** baixa (cobertura reduzida só no subcaso `M_RESET` por custo de execução).
- **correcao_sugerida / criterio_de_aceite:** comparar o quadro 0 após reset contra uma carga limpa de B sem estourar o orçamento de tempo do CTest.
- **resolucao:** `historia_recarga`/`historia_limpa` em `tests/test_reload.c` comparam pixel a pixel `q0` após reset e `h2`.
- **resolucao:** casos `M_RESET` em `tests/test_reload.c` agora comparam pixel a pixel o quadro 0 pós-reset e o quadro após `T` passos contra a carga limpa de `B` (`reload` em `21,22s` no CTest).

### DESC-023 — Andaime diagnóstico para falha intermitente não reproduzida em `test_strip.c` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_strip.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_strip.c`.
- **subsistema:** Testes da Tira
- **arquivo:** `tests/test_strip.c`
- **linha_original:** `159`
- **comentario_original:** `/* Relatório da segunda captura (em copy, tamanho m) contra a primeira; a causa da falha não foi reproduzida. */`
- **improviso:** `report_diff`/`save_pair` (`build/desktop/strip_primeira.png` e `strip_segunda.png`) permanecem no teste como diagnóstico herdado de uma falha intermitente antiga (`seed 1 de novo`, Lote S1) cuja causa raiz não foi isolada à época.
- **severidade:** baixa (código auxiliar de diagnóstico só roda em falha).
- **correcao_sugerida / criterio_de_aceite:** confirmar se a falha intermitente foi definitivamente eliminada ou extrair o utilitário de diff PNG fora do teste caso siga necessário.
- **resolucao:** `DUMP_DIR`/`save_pair`/`report_diff` removidos de `tests/test_strip.c` sem gravar PNGs órfãos.
- **resolucao:** removido o andaime diagnóstico (`DUMP_DIR`, `save_pair`, `report_diff`) de `tests/test_strip.c`, mantendo apenas diagnóstico enxuto em stdout.

## Testes Pós / Glow / Linear (auditoria de comentários)

### DESC-024 — Comparação sRGB pula canal G no pixel `NaN` em `test_glow.c` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_glow.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_glow.c`.
- **subsistema:** Testes de Glow (`NaN` sRGB)
- **arquivo:** `tests/test_glow.c`
- **linha_original:** `325`
- **comentario_original:** `/* No pixel do NaN, r, b e alfa devem bater com a cena sem glow; o G não é afirmado: NaN convertido para 8 bits é indefinido na GPU. */`
- **improviso:** o teste omite a asserção do canal G no pixel `NaN` e deixa indefinido o valor final desse canal na conversão sRGB de 8 bits.
- **severidade:** baixa (caso degenerado de `NaN` já filtrado no glow, sem cobertura de saída G no pixel-alvo).
- **correcao_sugerida / criterio_de_aceite:** se o runtime passar a sanitizar `NaN` antes do encode/present, fixar o valor determinístico esperado em R, G, B e A e afirmá-lo no teste.
- **resolucao:** `mesmo_pixel` valida R, G, B e A em sRGB e caso `linear` valida `G == 0` determinístico pós-`ENCODE_SRC`.
- **resolucao:** `tests/test_glow.c` valida explicitamente os 4 canais `(R, G, B, A)` em sRGB e no ramo `linear` (`ENCODE_SRC` determinístico).

### DESC-025 — Conversor de referência `half-float` devolve zero em subnormal em `test_glow_godot.c` *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_glow_godot.c`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_glow_godot.c`.
- **subsistema:** Testes de Glow (`half-float`)
- **arquivo:** `tests/test_glow_godot.c`
- **linha_original:** `133`
- **comentario_original:** `/* zero: a cena de teste não usa denormal */`
- **improviso:** o conversor de referência IEEE-754 `half-float` do teste retorna zero com sinal na faixa subnormal (`< 2^-14`) em vez de arredondar subnormais.
- **severidade:** baixa (as cenas atuais do teste não exercitam magnitudes subnormais).
- **correcao_sugerida / criterio_de_aceite:** implementar arredondamento completo de subnormais no conversor de referência de `test_glow_godot.c` e cobrir limites entre zero, subnormal e normal.
- **resolucao:** `meia_subnormal` implementa arredondamento IEEE-754 round-to-nearest-even com `test_meia_subnormal()` (25 vetores).
- **resolucao:** `meia_subnormal` em `tests/test_glow_godot.c` implementa arredondamento IEEE-754 round-to-nearest-even completo com 25 vetores de fronteira (`±0`, subnormal, `0x03ff`/`0x0400`, overflow e `NaN`).

## Testes JS / Editor / Godot (auditoria de comentários)

### DESC-026 — Harness VM duplicado em `test_novo_restaura.js` e comparação `cross-realm` via JSON *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/vm_harness.js`, `tests/test_novo_restaura.js`, `tests/test_low_c.js`, `tests/test_gestos.js`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/vm_harness.js`, `tests/test_novo_restaura.js`, `tests/test_low_c.js`, `tests/test_gestos.js`.
- **subsistema:** Testes JS (Harness VM)
- **arquivo:** `tests/test_novo_restaura.js` (e `tests/test_low_c.js`, `tests/test_gestos.js`)
- **linha_original:** `3` (`test_low_c.js:435`, `test_gestos.js:82`)
- **comentario_original:** `// Contexto vm como em test_low_c.js; o harness é repetido aqui (test_low_c.js já passa de 450 linhas).` e `// JSON: o array vem do contexto vm (outro realm) e deepStrictEqual compara protótipos.`
- **improviso:** a configuração de contexto `vm` foi copiada em `test_novo_restaura.js` para não estourar o teto de 500 linhas de `test_low_c.js`, e arrays oriundos de `vm` são serializados via `JSON.parse(JSON.stringify(...))` antes de `assert.deepStrictEqual`.
- **severidade:** baixa (duplicação local restrita a testes, sensível a `-0`/`undefined` na serialização).
- **correcao_sugerida / criterio_de_aceite:** extrair o harness VM comum para um módulo auxiliar de testes (`<= 500L`) e clonar valores do realm com `Array.from` / `structuredClone` antes de comparar.
- **resolucao:** extraído `tests/vm_harness.js` com clonagem cross-realm segura sem `JSON.parse(JSON.stringify(...))`.
- **resolucao:** harness VM extraído para `tests/vm_harness.js` e comparações cross-realm migradas para clonagem estrutural sem `JSON.parse(JSON.stringify(...))`.

### DESC-027 — Stubs permissivos de fetch e fila rejeitada em testes da máquina de edição *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/vm_harness.js`, `tests/test_low_c.js`, `tests/test_novo_restaura.js`, `tests/test_fila_correcoes.js`, `tests/test_salvar_em_voo.js`. *(Resolvida)*
- **status:** `resolvida` (2026-11-21) — `tests/test_low_c.js`, `tests/test_novo_restaura.js`, `tests/test_fila_correcoes.js`, `tests/test_salvar_em_voo.js`.
- **subsistema:** Testes JS (Fila / Abertura / Salvamento)
- **arquivo:** `tests/test_low_c.js`, `tests/test_novo_restaura.js`, `tests/test_fila_correcoes.js`, `tests/test_salvar_em_voo.js`
- **linha_original:** `test_low_c.js:390`, `test_novo_restaura.js:107`, `test_fila_correcoes.js:19, 21-22`, `test_salvar_em_voo.js:71`
- **comentario_original:** `// se o refazer pedir o shader de b, responde`, `// o restauro do b (sem a correção) pede o shader do b`, `// o timer não é o assunto... / no HEAD a fila fica rejeitada...` e `// o restauro de irPara fica pendente no harness: não se espera p`
- **improviso:** stubs de shader respondem a requisições extras de efeitos errados para alcançar asserções posteriores, um teste dispara o fechamento manual com `.catch` silencioso em `filaDeEdicoes`, e outro deixa a promessa `irPara` pendente ao concluir.
- **severidade:** baixa (testes passam, mas mascarariam requisições espúrias se falhas intermediárias deixassem de disparar a asserção final).
- **correcao_sugerida / criterio_de_aceite:** falhar imediatamente em fetch inesperado de shader, usar relógio falso/`Promise.allSettled` explícito em `test_fila_correcoes.js` e aguardar a resolução controlada de `irPara` em `test_salvar_em_voo.js`.
- **resolucao:** `fetchControlado` falha em requisição inesperada, `test_fila_correcoes.js` usa `Promise.allSettled` explícito e `test_salvar_em_voo.js` aguarda `irPara`.
- **resolucao:** stubs de fetch falham imediatamente em requisições inesperadas, `test_fila_correcoes.js` usa `Promise.allSettled` explícito e `test_salvar_em_voo.js` aguarda a resolução controlada de `irPara`.
