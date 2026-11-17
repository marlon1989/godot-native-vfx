# Plano da ferramenta de VFX e shaders na web

> Para o Claude Code: este é o plano do projeto. Trabalhe uma fase por vez, na ordem da seção "Fases", e só considere uma fase pronta quando o critério de pronto dela passar. Antes de começar uma fase, apresente o plano de implementação e espere aprovação.

## Resumo

O escopo é uma ferramenta no navegador para criar efeitos visuais e shaders 2D, e, a partir da Fase 6, efeitos 3D importados do Godot; a engine de combate fica fora deste plano. A decisão central: o runtime de VFX é um módulo em C sobre raylib compilado para WebAssembly, e os painéis de edição são HTML em volta dele. O mesmo módulo depois roda dentro do jogo, sem conversão.

Do Godot vale copiar o modelo de partículas em CPU (cada parâmetro com mínimo, máximo e curva), as curvas e gradientes como dados e os sliders gerados a partir dos uniforms do shader. A análise usou o commit `b251066` do Godot (2 nov 2026).

## O que o Godot ensina

| Arquivo | Linhas | Ideia |
| --- | --- | --- |
| [`cpu_particles_2d.cpp`](https://github.com/godotengine/godot/blob/master/scene/2d/cpu_particles_2d.cpp) | 1.782 | Partículas simuladas na CPU, portáveis para qualquer GPU |
| [`particle_process_material.cpp`](https://github.com/godotengine/godot/blob/master/scene/resources/particle_process_material.cpp) | 2.856 | A mesma lógica como shader de GPU; mais rápida, mais complexa |
| [`curve.h`](https://github.com/godotengine/godot/blob/master/scene/resources/curve.h) e [`gradient.h`](https://github.com/godotengine/godot/blob/master/scene/resources/gradient.h) | — | Curvas e gradientes são recursos de dados, pré-amostrados em tabela |
| [`shader_language.cpp`](https://github.com/godotengine/godot/blob/master/servers/rendering/shader_language.cpp) | 12.329 | Linguagem própria, com `hint_range` e `source_color` nos uniforms |
| [`shader_compiler.cpp`](https://github.com/godotengine/godot/blob/master/servers/rendering/shader_compiler.cpp) | 1.714 | Traduz essa linguagem para o GLSL de cada backend |
| [`curve_editor_plugin.cpp`](https://github.com/godotengine/godot/blob/master/editor/scene/curve_editor_plugin.cpp) e [`gradient_editor_plugin.cpp`](https://github.com/godotengine/godot/blob/master/editor/scene/gradient_editor_plugin.cpp) | 1.772 | Os dois editores visuais que mais importam para VFX |
| [`modules/visual_shader/`](https://github.com/godotengine/godot/tree/master/modules/visual_shader) | ~28 mil | Editor de shader por nós, opcional |

- **Parâmetro = mínimo, máximo e curva.** `CPUParticles2D` tem uma lista fixa de parâmetros (velocidade, aceleração radial e tangencial, ângulo, escala, variação de matiz, velocidade de animação) e cada um aceita `set_param_min`, `set_param_max` e `set_param_curve`. Com esse formato único, um único controle de interface serve para todos.
- **Rajada e repetição como números.** `one_shot` e `explosiveness_ratio` cobrem de um fluxo contínuo até uma explosão num só frame.
- **Reprodução estável.** `set_use_fixed_seed`, `set_seed` e `set_fixed_fps` fazem o efeito sair igual toda vez, o que torna a tira de frames comparável entre versões.
- **CPU para portabilidade.** O editor do Godot converte partículas de GPU em CPU. Na web com WebGL, as de CPU são o caminho seguro.
- **Sliders saíram do shader.** O inspector lê os hints dos uniforms e monta os controles.
- **Uma linguagem, vários GLSL.** O Godot resolve GLSL de desktop vs GLSL ES com um compilador. Aqui, um cabeçalho por plataforma resolve o mesmo problema.

## Copiar e evitar

| Do Godot | Decisão | Na ferramenta |
| --- | --- | --- |
| Partículas em CPU | Copiar | Simulação em C, desenho em lote com raylib; igual no desktop e no WebGL |
| Parâmetro com mínimo, máximo e curva | Copiar | Todo parâmetro numérico tem a forma `{"min", "max", "curve"}` |
| Curvas e gradientes pré-amostrados | Copiar | Tabela de 64 amostras gerada ao carregar o JSON |
| Seed fixa e fps fixo | Copiar | Todo efeito tem `seed`; a pré-visualização roda a 60 frames fixos |
| Hints nos uniforms | Copiar, em GLSL puro | Comentários `// @range 0 5` e `// @color` geram os sliders |
| Partículas em GPU | Evitar por enquanto | Só se um efeito passar de alguns milhares de partículas |
| Linguagem de shader própria | Evitar | GLSL sem `#version`, com cabeçalho por plataforma |
| Editor de shader por nós | Evitar | GLSL escrito em texto; ajuste nos sliders |
| Inspector genérico | Evitar | Painel gerado a partir de um esquema por tipo de camada |

## Arquitetura

Princípio: tudo o que a ferramenta grava são arquivos de texto no git.

- **Navegador**
  - **Painéis (HTML e JS):** timeline de camadas, play e avanço frame a frame, controles gerados por esquema, editores de curva e de gradiente. Chamam o runtime.
  - **Runtime de VFX (wasm):** `vfx.c` + raylib com WebGL2. Simula e desenha o efeito e captura a tira de PNG.
- **Servidor local (Python):** serve a página e o wasm. Grava os arquivos quando a página salva e avisa a página quando um arquivo muda em disco, para ela recarregar.
- **Arquivos no git (fonte da verdade):** `vfx/*.json`, `shaders/*.fs`, `sprites/` (spritesheets).
- **Jogo (desktop, depois):** o mesmo `vfx.c` compilado nativo, lendo os mesmos arquivos.

Arrastar um slider chama `vfx_set_param` e o próximo frame já mostra a mudança; o JSON só é gravado ao salvar. Para usar `#version 300 es`, o raylib precisa ser compilado para a web com OpenGL ES 3 (WebGL2).

```c
/* vfx.h: o que a página chama via Emscripten */
int  vfx_load_json(const char *json);           /* 0 = ok; erro com linha e campo */
void vfx_set_param(int layer, const char *path, float value);
void vfx_set_uniform(int layer, const char *name, const float *v, int n);
void vfx_play(int loop); void vfx_seek(int frame);
int  vfx_capture_strip(int every_n_frames, int on_stage); /* PNG com os frames lado a lado */
const char *vfx_schema_json(void);              /* campos e faixas de cada camada */
```

Parâmetros "vivos" (cor, intensidade, tamanho, uniforms) mudam sem reiniciar o efeito; parâmetros estruturais (máximo de partículas, troca de spritesheet) recriam a camada. O efeito toca em loop na pré-visualização.

## Formato de um efeito

Um efeito é uma pilha de camadas numa timeline em frames; o shader é um dos tipos de camada.

| Camada | Uso | Parâmetros principais |
| --- | --- | --- |
| Partículas | Faíscas, poeira, estilhaços | taxa, rajada, vida, velocidade, gravidade, tamanho e cor ao longo da vida |
| Flipbook | Spritesheet animada (corte, explosão) | spritesheet, frames, fps, escala, rotação, blend |
| Rastro | Fita que segue um ponto | largura, duração, gradiente, textura |
| Flash | Tinta no sprite alvo | cor, intensidade, duração |
| Tela | Shake, zoom, shader de pós-processamento | amplitude, decaimento, uniforms |
| Shader | Material próprio numa camada | uniforms anotados |

Exemplo, `vfx/impacto_corte.json`:

```json
{
  "id": "impacto_corte",
  "duration": 24,
  "seed": 1337,
  "layers": [
    {"type": "flipbook", "start": 0, "sheet": "fx_slash", "frames": 8, "fps": 30, "blend": "add"},
    {"type": "particles", "start": 2, "burst": 30,
     "life":  {"min": 8, "max": 16},
     "speed": {"min": 120, "max": 260},
     "scale": {"min": 0.8, "max": 1.2, "curve": [[0, 1.0], [1, 0.0]]},
     "color": {"gradient": [[0, "#fff6c0"], [1, "#ff6a0000"]]}},
    {"type": "flash", "start": 0, "color": "#ffffff", "frames": 3},
    {"type": "shader", "start": 0, "shader": "onda_choque", "uniforms": {"u_intensity": 2.5}}
  ]
}
```

Shader `shaders/onda_choque.fs`, sem `#version`, com anotações que viram sliders:

```glsl
uniform float u_intensity; // @range 0 5
uniform float u_radius;    // @range 0 1
uniform vec3  u_tint;      // @color
```

O carregador acrescenta `#version 330` no desktop e `#version 300 es` com `precision mediump float;` na web antes de compilar.

## Fases

Cada fase só termina quando o critério de pronto passa no navegador.

| Fase | Entrega | Critério de pronto |
| --- | --- | --- |
| 0 · Base web | CMake + Emscripten, raylib com WebGL2, página e servidor Python | Um sprite desenhado na web e no desktop |
| 1 · Flipbook e flash | Carregar o JSON, tocar em loop, recarregar quando o arquivo muda | Editar o JSON e ver a mudança sem recarregar a página |
| 2 · Partículas | Mínimo, máximo e curva por parâmetro, seed fixa, painel gerado por esquema | A mesma seed gera a mesma tira de PNG |
| 3 · Shaders | Cabeçalho por plataforma, sliders das anotações, erro de compilação na tela | O mesmo shader compila na web e no desktop |
| 4 · Timeline e editores | Camadas arrastáveis, editores de curva e gradiente, salvar | Montar um impacto sem abrir o JSON |
| 5 · Rastros e tela | A: editor mais amigável (timeline, painel, atalhos, desfazer); B: rastros; C: shake e pós-processamento na tira de PNG; D: efeitos de referência | Os três efeitos de referência prontos |
| 6 · Importar o demo do Godot | A: importador `.tscn` → JSON; B: palco 3D (câmera, transform por camada, texturas reduzidas); C: partículas 3D com colisão no chão; D: billboard, meshes `.obj` e materiais (3 Visual Shaders portados); E: rastro 3D (GPUTrail); F: glow; G: prefabs compostos (projétil, muzzle, impacto) | Os 8 prefabs de `sprites/demo/Prefabs` e as faíscas de `VFX_Sparks` carregam no navegador sem erro, tocam e geram a tira; comparação lado a lado com capturas do Godot |

Os editores de curva e de gradiente ficam para a Fase 4 de propósito: até lá o ajuste é pelo painel gerado e pelo JSON.

### Fase 6: formato 3D

`sprites/demo` é um projeto Godot 4.4 em 3D (curso GAP_VFX_BeginnerCourse + plugin GPUTrail). O importador (`web/godot_import.js`, funções puras) lê o texto do `.tscn` e devolve o objeto do efeito; o JSON gerado continua sendo a fonte da verdade. Fica fora: céu, neblina, profundidade de campo, luzes, CSG, física, mira e scripts de jogo.

- **Unidades:** distâncias em metros do Godot; tempo em frames a 60 fps (`lifetime` 0,6 s → `life` 36); velocidades e acelerações por segundo, como no 2D.
- **Atraso:** o `delays` do script `PlayParticleSystems.gd` vira o `start` de cada camada (0,5 s → 30).
- **Câmera:** `"camera": {"position": [x,y,z], "target": [x,y,z], "fov": graus}` na raiz, opcional; sem ela, o padrão é `position [0,2,6]`, `target [0,-0.5,0]`, `fov 50`. Efeito com camada 3D é desenhado com essa câmera em perspectiva, por cima do palco 2D.
- **Transform:** `"transform"` com os 12 números do `Transform3D` do Godot, na mesma ordem (base por linhas, depois origem), já composto com os nós pais.
- **Curvas:** a curva Bézier do Godot (pontos com tangentes e `_limits`) é amostrada em 16 pontos lineares, o limite do parser.
- **Gradientes:** `offsets` e `colors` viram `[[t, "#rrggbbaa"], ...]`; sem `offsets`, vale o padrão do Godot (preto → branco).
- **Recursos:** texturas, meshes e shaders por caminho relativo a `sprites/` (`demo/Textures/Beam01.png`, `demo/Models/Ring.obj`); shaders do Godot pelo nome do arquivo (`S_Shader01`), portados à mão na etapa D.

- **Simulação (6C):** CPU, passo de 1/60 s, RNG da camada, refeita do frame 0 como no 2D. `life` é a vida de cada partícula; `amount` partículas por ciclo de `life`, a partícula i nasce em `t_i = i/amount · life · (1 − explosiveness)` e aparece no quadro `ceil(t_i)` já com idade `ceil(t_i) − t_i` (como o `fractional_delta` do Godot); `one_shot` emite um ciclo só, sem as partículas com `0 < t_i` e `t_i >= life − 1` (regra inferida de medição contra o Godot 4.7.2, Lote AoE-F1), senão repete até o fim do efeito. Emissão e `direction` no espaço da camada (transform), gravidade e chão no mundo. Partículas transparentes não escrevem profundidade.

- **Materiais (6D):** o demo tem 13 Visual Shaders, mas só dois corpos: rolagem (`Speed`, `MainTex`, `Mask`: alfa = COLOR.a · main.r · mask.r, cor = COLOR) e dissolve (`MainTex`, `DissolveTiling`, `DissolveSpeed`, `DissolveTex`, `DissolveAmount`: COLOR · mix(main, (main.xy · dissolve.xy, 0, 0), amount)). O importador classifica pelo conjunto de uniforms e grava `"shader": "godot_scroll"` ou `"godot_dissolve"`, com `blend` e `cull` do `render_mode`, `billboard` quando o vertex usa a matriz de billboard e todos os uniforms explícitos (padrões tirados do código, porque GLSL ES não aceita inicializador em uniform). Os dois são portados à mão em `shaders/*.fs`; uniforms de textura aceitam caminho ou `GradientTexture2D`, gerada no runtime. `TIME` é o tempo do efeito (quadro / 60), global como no Godot: com o tempo da camada, a rolagem das camadas com atraso ficava defasada (ShockwaveRings do AoE01, medido contra o Godot 4.7.2).
- **Meshes (6D):** `draw.mesh` `.obj` é desenhado por partícula com `LoadModel`; escala = escala da partícula (`curve_xyz` por eixo) × escala do transform; com `billboard`, o mesh também vira para a câmera; `angle` só vale em billboard, como no Godot.

- **Movimento (6E):** `"motion": {"velocity": [x,y,z]}` na raiz, opcional, desloca todas as camadas por `velocity · t` (t = frame/60). O importador grava `[0,0,-speed]` quando a raiz usa `ProjectileMove.gd` (o projétil anda para −Z, o `FORWARD` do Godot). Partícula com `local_coords` acompanha o emissor; sem ele, nasce na posição atual do emissor e fica para trás.
- **Rastro (6E):** como o GPUTrail, a cada frame o rastro guarda o segmento `a = T·(0,1,0)`, `b = T·(0,−1,0)` do emissor no mundo; a fita liga os últimos `round(length_seconds · 60)` segmentos (0 = o mais novo). `u` ao longo da idade (0 → 1) amostra `curve` (largura) e `color_ramp`; a textura usa `uv − scroll·t`; `use_red_as_alpha` dá cor branca com alfa = vermelho; com `billboard`, a largura gira para a câmera. Blend mix, sem culling, sem escrita de profundidade.

- **Glow (6F; cadeia do Godot 4.7.2 na 6H-H2):** `"glow"` opcional na raiz: `{"enabled", "threshold", "scale", "intensity", "levels": [7 pesos, um por nível do Godot]}`. `levels` com 2 números é `[nível 6, nível 7]` (os outros 0); arquivos escritos com 2 valores mudam de imagem, de propósito, pelo novo kernel. `enabled` é `false` por padrão. Cadeia: a cena em half float é sanitizada (NaN = 0, +Inf = 65504), comprimida (`x / (1 + luma/12)`), borrada em 9×9 separável com a regra do quarteto do Godot, descomprimida; `threshold` e `scale` são o smoothstep sobre o `max(r,g,b)` do pixel já borrado (não o pixel da cena). Cada nível tem metade da resolução do anterior, sobe por bicúbico B-spline e soma com o seu peso num acumulador; a saída é `cena + intensity × acumulado`, em linear antes do encode. Constantes do Godot fixas (sem campo JSON): cap 12, strength 1, bloom 0, exposure 1. Padrões do parser sem a chave: threshold 0,5, scale 1,5, intensity 0,1, níveis 6 e 7 = 0,13 e 0,25 (o demo). O importador lê o `WorldEnvironment` com os padrões do Godot 4.7.2 (threshold 1, scale 2, intensity 0,3, níveis 2, 3 e 4 = 0,8, 0,4, 0,1); só o modo aditivo (`glow_blend_mode = 0`) é portado; `glow_strength`, `glow_bloom` e `glow_hdr_luminance_cap` diferentes do padrão, `glow_normalized` e `glow_map` são erro explícito. Referência do teste: `tests/fixtures/6h2/glow_ref.txt`, do modelo `glowref.py` escrito a partir do código-fonte 4.7.2 (não é render do Godot: ver R-H2-01 do contrato). Com intensity 0 ou sem nível acima de 0,01, o passe não roda e a saída é a da cena.
- **Cor HDR (6F):** a `color` da partícula 3D chega à cena sem cortar em 1. O vértice leva `cor / VFX_HDR_SCALE` (8), cortado em [0,1]; o alfa não se divide. Um shader 3D de usuário (`material.shader`) recebe essa cor já dividida e precisa multiplicar o rgb por 8, como os `godot_*`; sem isso sai escuro. O shader padrão (sem `material.shader`), o `godot_scroll` e o `godot_dissolve` multiplicam o rgb por 8. Em malhas, `colDiffuse` leva o mesmo `cor / 8`. O rastro 3D não muda: a rampa fica em [0,1] e não usa esse shader. Custo: a cor passa a ter passo de 8/255 por canal, então uma cor LDR pode mudar até 4 níveis de 8 bits. Efeitos sem glow também mudam: cores acima de 1 agora chegam à cena half float, e um alfa parcial multiplica o valor HDR inteiro.
- **Cena HDR (6F):** a cena é half float (R16G16B16A16), o pós-processamento acumula acima de 1 e só a escrita final `out` é de 8 bits. Por isso efeitos sem glow saem diferentes de antes, pelo efeito descrito acima, não por um clamp novo (C-23). Os shaders internos (`__vfx_glow_blur`, `__vfx_glow_up` e `__vfx_glow_add`, do glow, e `__vfx_hdr`, do material padrão das partículas 3D) ficam em seis slots reservados (`VFX_INTERNAL_SLOTS` = 6), fora dos 16 dos shaders do usuário; o prefixo `__` é reservado e `vfx_load_shader` o recusa. A tira de capturas continua com 4 bytes por pixel na CPU, o que mantém o limite de 64 MB para 48 quadros de 640×360.

Camada `particles3d` (um `GPUParticles3D`):

```json
{"type": "particles3d", "name": "ImpactParticles", "start": 30,
 "transform": [1,0,0, 0,1,0, 0,0,1, 0,-0.8,0],
 "amount": 60, "life": 36, "life_random": 0, "one_shot": true, "explosiveness": 1, "randomness": 1, "local_coords": false,
 "emission": {"shape": "point"}, "direction": [1,0,0], "spread": 180,
 "speed": {"min": 5, "max": 25}, "gravity": [0,0,0],
 "radial_accel": {"min": 0, "max": 0}, "damping": {"min": 0.3, "max": 0.7}, "angle": {"min": 0, "max": 0},
 "scale": {"min": 0.1, "max": 0.3, "curve_xyz": [[[0,1],[1,0]], [[0,5],[1,0]], [[0,1],[1,1]]]},
 "color": [1.5,3,4,1], "color_ramp": [[0,"#ffffffff"],[1,"#000000ff"]], "alpha_curve": [[0,1],[1,0]],
 "turbulence": null, "align_y": true, "collision": null,
 "draw": {"mesh": "quad", "size": [0.8,1.3]},
 "material": {"texture": "demo/Textures/Beam01.png", "blend": "add", "billboard": "none", "cull": "disabled", "priority": 0}}
```

`emission.shape` é `point`, `sphere`, `sphere_surface` ou `box` (com `radius` ou `extents`); `scale.curve` ou `scale.curve_xyz`; `turbulence` é `{"strength","scale","speed","speed_random","influence":{"min","max"}}`; `collision` é `{"bounce","friction"}` e o efeito ganha `"floor": y` quando a cena tem `GPUParticlesCollisionBox3D`. `"seed"` na camada `particles3d` (opcional, inteiro) é a seed fixa do nó (`use_fixed_seed` + `seed` do Godot): o sorteio vem só dela, e camadas com a mesma seed sorteiam igual. Ordem de desenho das `particles3d`, como a lista alfa do Godot: `material.priority` crescente; na mesma priority, a camada com a origem mais longe da câmera primeiro; no empate, a que vem depois no JSON primeiro. Material de shader: `"shader": "S_Shader01"` e `"uniforms"` (vec2 como lista; textura como caminho; `GradientTexture2D` como `{"gradient","from","to","repeat"}`). Camada `trail3d` (nó com o script `GPUTrail3D.gd`): `transform`, `life`, `length`, `length_seconds`, `texture`, `scroll`, `color_ramp`, `curve`, `use_red_as_alpha`, `billboard`.

#### Fase 6H-H1: pipeline linear

- **Modo linear:** `"color_space": "linear"` na raiz (ausente ou `"srgb"` = o comportamento de sempre). A cena fica linear em half float; o albedo e a cor do vértice (com `material.vertex_srgb`) entram em linear, e o encode para sRGB roda no `compose`, com ou sem glow e screen. Camadas 2D (flipbook, flash, particles, trail, shader) são recusadas em linear; `trail3d` converte `texture` via `s2l` para RGBA16F e lineariza `color_ramp` no shader `__vfx_trail_lin`. Com `use_red_as_alpha`, `u_red_alpha` seleciona RGB branco e lê o vermelho linear da textura como alfa.
- **Teto (C-H1-03):** o tint linear fica em ≤ s2l(8) = 131,447, porque o vértice satura em 8. Acima de 65504 a conversão para half float pode produzir Inf: o encode trata Inf como 1 e NaN como 0; o glow trata NaN como 0 e Inf como 65504 (C-H2-08, R-H1-03 fechado em H2). O resultado do overflow no acúmulo aditivo depende do ROP: no AMD Radeon medido, saturou em 65504, tanto no Desktop GL 3.3 como no WebGL2 ANGLE/D3D11. **[measured, 2026-11-17]** `build/desktop/test_linear_post.exe --blend-inf` e `python tools/probe_linear_blend.py --use-angle=d3d11 --ignore-gpu-blocklist`: destino G = +Inf confirmado antes de BLEND_ALPHA; fonte RGB linear (0.1,0.2,0.4), fundo R/B = 0.3. Para alpha = 1/0.5/0, ambos deram RGBA sRGB `(89,124,170,255)` / `(123,255,160,191)` / `(149,255,149,255)`: a frente opaca ficou intacta, sem NaN. Duas partículas aditivas reais (cor 6.7, vertex_srgb, tint individual finito > 32768) saturaram em 65504; a camada alpha posterior também preservou a frente. Sem alteração em src/: limitar cada fragmento não protege a soma do ROP; tratar um destino inválido exigiria ler/copiar o FBO do chamador. Medição restrita a esses backends; o Chromium padrão selecionou SwiftShader, cuja escrita inicial de Inf retornou NaN, por isso a medição de +Inf usou D3D11 explícito e a sonda falha se não confirmar +Inf inicial.
- **Vértice de 8 bits (R-H1-04):** fechado em `trail3d` linear no Lote 2 v0.2.0: a `color_ramp` conserva os bytes sRGB no vértice e `__vfx_trail_lin` aplica `s2l` em float highp antes de multiplicar pela textura já linear, sem converter alfa. Remove a quantização intermediária em 8 bits lineares: `#060606` e `#0b0b0b` voltam a 6 e 11 após compose; textura e alfa também cobertos. No Lote 3 v0.2.0, `use_red_as_alpha` também passou a usar a textura half-float RGBA16F e `u_red_alpha` em `__vfx_trail_lin`, com remoção de `vfx_s2l_byte` e da quantização em 8 bits. Sobre preto, `#060000` e `#0b0000` resultam em `(6,6,6)` e `(11,11,11)` após compose. Em srgb, o contrato S_SEM/`u_hdr` permanece intacto: `u_hdr = 8` e o passo HDR de aproximadamente 0,031 por canal no vértice continuam pré-existentes; não foram alterados neste lote.

#### Fase 6H-H3: dupla conversão da cor da partícula

- **Dupla conversão (C-H3-02..06):** em linear, a cor da camada entra como `u_hdr = s2l(clamp(cor, 0, 8))` (uniform `vec3`, setado em todo shader que o declara; em srgb vale 8). O vértice leva só a rampa (`rgba / cor`, 0 se cor ≤ 0). O shader padrão linear faz `tint = u_hdr × colDiffuse × fragColor`, e com `material.vertex_srgb` aplica a 2ª conversão.
- **Tetos (C-H3-07):** a base é ≤ s2l(8) = 131,447; a 2ª conversão dá até 107 061, que estoura o half float, então o tint do padrão é limitado a 65504, o máximo do half float. Os portados (`godot_scroll`, `godot_dissolve`) usam `* u_hdr` e não fazem a 2ª conversão.
- **Fechado (`R-H3-02`):** `trail3d` usa uma conversão `s2l` para a textura e uma para a rampa, alinhado a `source_color` no `trail_draw_pass.gdshader`. O caminho linear com `use_red_as_alpha` carrega a textura RGBA16F a partir do PNG, ignora o `.mips` importado e usa o canal R já linear como alfa via `u_red_alpha`, configurado por camada com o batch anterior já enviado. HDR em `color_ramp` (`use_hdr`) segue clampado a `[0, 1]` no importador/`VfxGradient`. Shader do usuário sem `u_hdr` vê só a rampa em linear.
- **Testes:** o N1 usa `sprites/testes/bandas_h3.png` (256 px, faixas 255/120/31/12), porque o `load_3d` reduz texturas acima de 512 px e a Beam01 deixaria de ser oráculo. A tabela `tests/fixtures/6h3/h3_tabela.txt` não tem R7 nos shaders portados (o teto 65504 é só do shader padrão).

## Quem faz o quê

| Trabalho | Humano | Claude |
| --- | --- | --- |
| Runtime de VFX em C e build web | Aprova o desenho | Escreve e mantém |
| Página, painéis, editores de curva e gradiente | Diz o que incomoda no uso | Escreve e mantém |
| Shaders | Ajusta nos sliders | Escreve o GLSL com anotações |
| Efeitos | Ajusta timing, cores e curvas | Gera a primeira versão do JSON |
| Spritesheets | Desenha ou escolhe no Aseprite | Importa e confere o corte |
| Revisão | Manda a tira de PNG com o que mudar | Lê a imagem e corrige |

### Próximos passos

- [ ] Confirmar o build com CMake e Emscripten
- [ ] Escolher três efeitos de referência (por exemplo: impacto, aura, projétil)
- [ ] Separar uma spritesheet de efeito para o primeiro flipbook
- [ ] Começar a Fase 0 com `vfx.h` e as structs de camada
