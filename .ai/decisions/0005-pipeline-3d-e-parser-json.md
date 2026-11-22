---
type: Decision
title: "Pipeline 3D e Parser JSON: materiais HDR/lineares, partículas, rastro 3D e contratos do parser"
tier: semantic
applies_to: ["src/vfx_3d*.c", "src/vfx_material3d.*", "src/vfx_particles3d.*", "src/vfx_tex3d.*", "src/vfx_trail3d.*", "src/vfx_json*.c"]
paths: ["src/vfx_3d.c", "src/vfx_material3d.c", "src/vfx_particles3d.c", "src/vfx_tex3d.c", "src/vfx_trail3d.c", "src/vfx_json.c", "src/vfx_json3d.c", "src/vfx_json_curve.c", "src/vfx_json_glow.c", "src/vfx_json_space.c", "src/vfx_json_trail.c"]
enforced_by: none
abstract: "Pipeline 3D: HDR = vértice/8 em sRGB e u_hdr em linear (teto 65504), samplers desde a unidade 1, simulação espelhando o Godot (hash 0x45d9f3bu, 3 sorteios), rastro length-1 segmentos e defaults do parser."
summary: "Consolida decisões extraídas de comentários de vfx_3d, material3d, particles3d, tex3d, trail3d e vfx_json*: cor HDR/linear, ordenação alfa, paridade de emissão com o Godot, texturas e parser. Débitos: DESC-005..009 em tasks/issues-desculpas.md."
evidence_count: 3
supporting_sessions: [2026-11-21-01, 2026-11-21-02, 2026-11-21-04]
valid_from: 2026-11-20T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: [decisions/0004-runtime-c99-core.md]
cites: [decisions/0001-stack-architecture.md, decisions/0004-runtime-c99-core.md, tasks/issues-desculpas.md]
cited_by: []
---

# Pipeline 3D e Parser JSON

## Status
Aceito. Registro retroativo das decisões que viviam em comentários de `src/vfx_3d*`, `vfx_material3d*`, `vfx_particles3d*`, `vfx_tex3d*`, `vfx_trail3d*` e `vfx_json*` (removidos pela catraca `no-comments`). Cabeçalhos `rlgl.h` e GLSL de 2D estão em `0004`.

## Decisão

### 1. Cor, espaço de cor e textura (`vfx_3d.c`, `vfx_tex3d.c`)
- `color_space: "linear"` sem shader customizado carrega a textura por `vfx_3d_texture_linear` (`TEX_LINEAR`, `RGBA16F` já linearizada e filtrada em linear, sem `s2l` no shader). Em `srgb` ou com shader de usuário usa `vfx_3d_texture` (`RGBA8` em gama): shaders customizados assumem entrada sRGB.
- Em `srgb`, `tint_of` divide o RGB da partícula por `VFX_HDR_SCALE` (8) nos bytes de cor do vértice, sem dividir o alfa; o shader `__vfx_hdr` multiplica por 8. Isso empacota HDR (>1.0) no vértice de 8 bits.
- Em `linear` (`vertex_of`), o vértice leva só a rampa normalizada (`rgba / color`, ou 0 se `color <= 0`) e nunca divide o alfa; a cor-base HDR vai no uniform `u_hdr` (`C-H3-03`), evitando saturar/quantizar HDR alto no vértice. `vertex_srgb` aplica a segunda conversão sRGB→linear ao tint limitada a `65504` e é inerte em efeitos `srgb`; shader de usuário sem `u_hdr` recebe só a rampa no vértice, e conversão PNG RGB→RGBA8 preenche alfa `255`.
- `draw_facing` passa o eixo Y da matriz de visão da câmera (`view.m1, m5, m9`) como `up` em `DrawBillboardPro` (salvo `align_y` ou `VFX_BB_FIXED_Y`). Para `VFX_BB_FIXED_Y`, `draw_facing` trava `up = (0, 1, 0)` e `camera_axes` zera `f.y` em `mesh_matrix` (fallback `f.z = -1` se `fx^2 + fz^2 < 1e-12`), mantendo quads e malhas verticais em torno de Y. Para `align_y` sem billboard, `z = cross(x_base, y)` e `x = cross(y, z)` como no `ParticleProcessMaterial` do Godot (não `cross(y, z_base)`).
- `u_time` do material é o `frame / 60` global do efeito, não `frame - start` da camada: espelha o `TIME` global do Godot (contraste com o 2D, em `0004`).
- Camada cuja textura explícita falhou (`tex.id == 0`) não desenha (como o flipbook), em `vfx_3d.c` e `vfx_trail3d.c`; só camada sem textura usa `vfx_3d_white()`. Não se mascara asset ausente com blocos brancos.
- Ordenação alfa 3D (`before`): `priority` crescente, `dist2` decrescente (mais distante primeiro) e, no empate, `layer` decrescente (`a.layer > b.layer`). Replica a travessia inversa de criação dos nós do Godot.
- Camadas `particles3d` com `l->start > 0` não desenham no quadro `frame == l->start`; aparecem de `start + 1` (paridade de início atrasado, Lote A1).
- Texturas (`vfx_tex3d.c`): em linear com `use_red_as_alpha`, `png_path` vai como `""` para `vfx_texture_linear` (o PNG bruto alimenta o canal vermelho do shader; `R-H3-02`). Partículas `linear` usam `TEXTURE_FILTER_TRILINEAR` sem `GenTextureMipmaps` (a cadeia já vem de `vfx_texture_linear`); `srgb` gera mipmaps + trilinear (casa com o `.import` do Godot); rastros ficam com `mipmaps = 1`, filtro bilinear e `TEXTURE_WRAP_REPEAT` (UVs roladas saem de `0..1`). Variantes de rastro e lineares são chaveadas no cache como `"<nome>#<modo>"`, separadas de `"<nome>"`.

### 2. Materiais e shaders 3D (`vfx_material3d.c`)
- Samplers customizados ligam a partir da unidade de textura `1`; a unidade `0` é do `texture0` do batch padrão da raylib.
- `GradientTexture2D`: `GRAD_SIDE = 64` (padrão do Godot), `TEXTURE_FILTER_BILINEAR` e wrap de GPU `TEXTURE_WRAP_CLAMP`, com repetição/espelho já calculados na CPU em `wrap_t`. `nearest` daria degraus; `REPEAT` na GPU sangraria a ponta oposta na borda (anel na boca de malhas como `Cylinder`).
- O shader padrão HDR ocupa o slot interno `__vfx_hdr`, imune a shader de usuário com o mesmo nome.
- `HDR_LIN_SRC` (`__vfx_hdr_lin`): `tint = u_hdr * colDiffuse.rgb * fragColor.rgb`; com `u_vtx > 0.5` limita `s2l(tint)` a `VFX_TINT_MAX = 65504.0` (overflow de half-float: `s2l(131.4) = 107061 > 65504`); lê o albedo sem `s2l` com `uniform highp sampler2D texture0` (sem dupla conversão do `TEX_LINEAR` e sem o `lowp` padrão do GLSL ES quantizar escuros lineares); preserva o alfa.
- O `Material` base da raylib vem de uma única chamada a `LoadMaterialDefault()` (que aloca a cada chamada) e é copiado por valor para cada camada.
- `s2l_hdr` limita cada canal a `[0, 8]` com `x > 0 ? ... : 0` (NaN e negativos caem em 0 antes da curva).
- `u_hdr` é reservado no material 3D (`8` em `srgb`, `s2l(color)` em `linear`) e sobrescreve uniform homônimo do JSON.
- `rlDrawRenderBatchActive()` precede qualquer troca de shader, sampler ou uniform da camada (`vfx_material3d.c` e `vfx_trail3d.c`): descarrega a geometria acumulada com o estado anterior.
- `set_cull(c->cull)` vale também para o material padrão (sem `material.shader`): o `StandardMaterial3D` do Godot usa backface culling `back`.

### 3. Simulação de partículas 3D (`vfx_particles3d.c`)
- `phase_random` reproduz o hash de fase `uint32_t` (módulo `2^32`, constante `0x45d9f3bu`) do shader `GPUParticles3D`.
- `instant()` calcula o ciclo pela fase de `i` antes da compressão por `explosiveness`; `birth_age()` usa `ceilf(t)` e inclui nascimentos na borda direita do quadro.
- `emission()` consome sempre 3 sorteios do RNG por nascimento, para qualquer forma (`point`, `box`, `sphere`, `sphere_surface`), mantendo o fluxo alinhado entre formatos.
- `VFX_EMIT_SPHERE`: raio linear em `u[2]` (`mix(0, superfície, p)`), não raiz cúbica (distribuição do `ParticleProcessMaterial`). `cone()` implementa `get_random_direction_from_spread` do Godot (em `spread = 180`, usa `fabsf(c2)` para evitar esmagar `v.y` em `0`).
- Colisão 3D com o chão em CPU (`vfx_particles3d.c`): no quique aplica `v.y = bounce * |v.y|`, atrito em XZ `1 - friction` e redução de escala `base *= 0.70`; abaixo do limiar de ricochete `th = 2 / (bounce + 1)` zera a velocidade sem quicar; se já abaixo do chão com `v.y >= 0`, fixa `pos.y` no chão sem quicar nem aplicar atrito.
- A velocidade inicial multiplica `dir` unitário por `c->transform` (`mat3`) sem renormalizar: a escala da base escala a velocidade, como no Godot.
- `look()` interpola linearmente entre amostras de curva/rampa e desloca a idade por `(age/life * 256 - 0.5) / 255`: elimina degraus de 2 quadros em vidas longas (`life = 113` sobre 63 intervalos) e casa com o centro de texel da textura 256x1 linear do Godot.
- `noise_freq` = `powf(scale, 0.25f) * 4 / powf(10, 0.25f) - 4` (sem fator `TAU`), que anula a frequência em `scale = 10` (`turbulence_noise_scale`). A direção da turbulência (`vfx_noise3d.c`) porta `grad`/`noise` 4D, `noise_3x`, `curl_3d` e `get_noise_direction` do `ParticleProcessMaterial` do Godot 4.7.2-stable (licença MIT, Godot Engine contributors; função 3D curl noise e three-noise adaptada para 4D com permissão amigável de Isaac Cohen), aplicando `adj_contrast = max(strength - 1, 0) * 70` no `epsilon = 0.001 + adj_contrast` e restringindo `turbulence.strength` a `[0.01, 20]` no parser. `turbulence()` propaga o tempo global do quadro (`frame * DT` em `EmissionFrame.time`, alinhado ao uniform `TIME` do Godot) e amostra `p = (pos * f + tsec * speed, tsec * speed_random)` (`noise_time = TIME * vec4(speed, speed_random)`), sem `q->speed_mul` nem consumo extra de RNG em `spawn_look` (`12` sorteios por partícula).
- Em `one_shot`, `birth_age()` bloqueia emissão quando `t > 0 && t >= life - 1` (incluindo o limite inteiro `t_i == life - 1`): no Godot 4.x (`particles_storage.cpp` + `particles.glsl`), o intervalo não-wrap testa `restart_phase >= prev_system_phase && restart_phase < system_phase` (excluindo estritamente `t_i == life - 1` no passo `life - 1`) e, no passo de virada `life` (`[(life - 1)/life, 1.0)`), `new_phase < prev_phase` vira `particles->emitting = false` antes do despacho do shader, suprimindo todo `t_i >= life - 1`. Confirmado pelo oráculo de 48 seeds em `tests/fixtures/godot_ref/LEIAME.txt` (`AnticipationParticles`, `q38` razão `0,964` vs `1,350` sem F1b) e coberto em `tests/test_nascimento3d.c`.

### 4. Rastro 3D (`vfx_trail3d.c`)
- `strip_buf` (`6 * (VFX_TRAIL3D_MAX - 1)` vértices) é `static` de arquivo, não automático: a pilha do WASM/Emscripten é pequena.
- `TRAIL_LIN_VS` + `TRAIL_LIN_SRC` no slot `"__vfx_trail_lin"` (via `vfx_shader_set_vs`): `rlNormal3f(w, 0, 0)` entrega `vertexNormal.x` (`fragScale`); o VS (com `precision highp float;` na 1ª linha para WebGL2 sobrepor o `mediump` de `vfx_shader_build`) multiplica `vertexTexCoord * fragScale` e `vertexColor * fragScale`, e o FS divide ambos por `fragScale` com guarda `fragScale != 0.0` (sem limiar artificial em `1e-6`, preservando escalas pequenas com `0` seguro), reproduzindo o `dewiggle` projetivo de UV e `color_ramp` do `trail_draw_pass.gdshader` sem alterar o orçamento de 7 slots internos. Ativo em todos os modos: em `srgb` sem HDR (`u_srgb_target > 0.5 && u_hdr_ramp <= 0.5`) mantém a multiplicação direta `col.rgb * tx.rgb`; com `linear` ou HDR aplica `u_hdr`, `s2l` e `l2s1`; `u_red_alpha` só vale em `linear` (em `srgb`, `vfx_3d_trail_texture` já converte vermelho em alfa na CPU).
- `trail_shader()` consulta `vfx_shader_source(TRAIL_LIN_SLOT)` e chama `vfx_shader_set_vs` (idempotente) em vez de manter flag própria, garantindo sobrevivência a recargas e preservando `s->dirty` + `s->cerr` (com `saved` antes do `free` em `reset_slot`) em falha de alocação.
- Fase da rolagem (`scroll`): `vfx_3d_draw` passa o `frame` global em `VfxTrailView`, e `scroll_phase` calcula `posmod` em `double` (`fmod(frame * speed, VFX_FPS) / VFX_FPS`) passado em `u_uv_offset` e subtraído apenas da UV após o `dewiggle` (`GPUTrail3D.gd:184–185`), evitando perda de precisão float para `scroll * frame` grande e mantendo a rampa sem rolagem.
- Billboard sem deslocamento extra de meia largura no ramo não degenerado (`basis[1] × tangent != 0`): no Godot, `_update_billboard_transform` desloca `origin += basis[1]` após escalar por `0.5`, mas `trail.gdshader` emite `b = origin - basis[1] = global_pos` e `trail_draw_pass.gdshader` usa `my_model_matrix[3] = b` como centro da fita (`b ± up0`); assim o deslocamento se cancela e centrar os vértices em `g->c` bate com o Godot nesse ramo (o ramo degenerado `basis[1] × tangent == 0` no `GPUTrail3D.gd:207` pula a escala `0.5` e o deslocamento e permanece fora do runtime C).
- O buffer circular guarda no máximo `length - 1` segmentos (mínimo 1), como o `GPUTrail` do Godot para `length = N`. `draw_strip` tem pós-condição explícita de zerar a normal no `rlgl` (`rlNormal3f(0, 0, 0)`) para não vazar a última largura ao próximo desenho imediato, e chama `rlDrawRenderBatchActive()` antes de `rlSetTexture(0)`, `rlEnableBackfaceCulling()` e `EndShaderMode()`.

### 5. Parser JSON (`vfx_json*.c`)
- `trail3d` com `"life"` ausente grava `0`, sentinela de duração total do efeito.
- `defaults3d` preenche `particles3d` com os padrões do Godot 4.4: `amount=8`, `radius=1`, `direction=[1,0,0]`, `spread=45`, `gravity.y=-9.8` (JSON editado à mão pode omitir).
- `parse_param` rejeita `"curve"` em `"life"` e `"angle"`: ambos são sorteados no nascimento e não variam ao longo da vida.
- `glow.levels` aceita 7 pesos (Godot) ou 2 pesos (níveis 6 e 7, com 1..5 zerados). `glow.enabled` é `false` por padrão e preserva os demais valores guardados; defaults do demo `0.5, 1.5, 0.1, {..., 0.13, 0.25}`.
- `color_space: "linear"` recusa camadas 2D (`flipbook`, `flash`, `particles`, `trail`, `shader`) na linha da camada e só permite `screen`, `particles3d` e `trail3d` (2D escreve sRGB direto e sairia clara demais em alvo linear).
- `parse_trail_length`: `length_seconds` (`round(s * 60)`, mínimo 1) tem precedência sobre `length` (`1..600`); ambos ausentes = `100` segmentos (padrão do `GPUTrail`). A terceira curva de `curve_xyz` controla `scale_z`. Erros de parser preservam prefixo e terminação NUL dentro de `errsz`, e apontam a linha exata ignorando chaves aninhadas e texto escapado (ou abertura do objeto se ausente).

## Consequências aceitas
- `turbulence_initial_displacement_min/max` não nulo já falha alto no importador (`web/godot_import.js`). No rastro 3D, `vfx_Projectile01.tscn` grava `flags = 46` (inclui bit `32` de `clip_overlaps`, sem efeito nas trajetórias retilíneas atuais mas não implementado para curvas auto-intersectantes) e `fixed_fps = 75` (reamostrado via `length_seconds` para `VFX_FPS = 60`, ex.: `10` amostras em vez de `12` em `0.16s`), além de permanecerem omitidos `vertical_texture` (`false`), `snap_to_transform` (`false` em `flags = 46`) e o ramo degenerado `basis[1] × tangent == 0` do billboard. Guardas de teste 3D preservadas em código: `baseline6g` exige `4` efeitos `vfx/` + `9` fixtures `import_*`; `test_3d_sem_estado_global` marca a textura antiga para detectar reciclagem de ID pelo driver; `test_material3d` usa fundo verde não-branco contra falso positivo de dissolve; `test_godot_ref` usa média arredondada de `4` seeds espaçadas (`100000*s + 7`) para `AoE` (`luma >= max - 2` e média RGB `7x7`), faíscas usam `48` seeds espaçadas (`SE <= 5%`, `±15%`), e `Sparks01/02` usam testes estruturais por camada com seed fixa.
