# Plano da ferramenta de VFX e shaders na web

> Para o Claude Code: este é o plano do projeto. Trabalhe uma fase por vez, na ordem da seção "Fases", e só considere uma fase pronta quando o critério de pronto dela passar. Antes de começar uma fase, apresente o plano de implementação e espere aprovação.

## Resumo

O escopo é uma ferramenta no navegador para criar efeitos visuais e shaders 2D; a engine de combate fica fora deste plano. A decisão central: o runtime de VFX é um módulo em C sobre raylib compilado para WebAssembly, e os painéis de edição são HTML em volta dele. O mesmo módulo depois roda dentro do jogo, sem conversão.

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

Os editores de curva e de gradiente ficam para a Fase 4 de propósito: até lá o ajuste é pelo painel gerado e pelo JSON.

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
