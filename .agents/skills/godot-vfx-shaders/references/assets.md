# Mapa dos exemplos fornecidos

Referência opcional ao pacote `assets/` distribuído com a edição de 2026. Os nomes abaixo correspondem aos 32 arquivos `.gdshader` por nome-base. Busque pelo nome dentro da pasta indicada. O include fica em `chapter_02/include/functions.gdshaderinc`. Consulte os fontes para conferir operadores, sinais e ordem das matrizes se uma equação estiver ambígua no PDF.

Segundo o `License.txt` do pacote, o código-fonte e os recursos não textuais têm permissões distintas. O arquivo identifica os assets que não são código, incluindo modelos e imagens, como CC BY-NC 4.0. Mantenha a demo pública independente desses recursos. Para efeitos distribuíveis, prefira as máscaras originais do projeto. A skill não requer a importação do pacote.

| Pasta | Shaders | O que investigar |
|---|---|---|
| chapter_01 | `billboard_effect`, `transformations` | Como separar orientação e posição |
| chapter_01 | `world_space`, `anime_eyes`, `anime_skin` | Padrão em mundo e paralaxe em tangente |
| chapter_02 | `lambert`, `blinn_phong`, `rim_fresnel` | Isolar difuso, realce e borda |
| chapter_02 | `anisotropic_reflection`, `unlit`, `hemisphere`, `normal_map` | Orientação das tangentes e contribuição de iluminação |
| chapter_03 | `procedural_shape`, `ui_animation` | Construção por desigualdades, pivô e segmento móvel |
| chapter_03 | `rotation_matrix`, `quaternions` | Comparar ordem e sinal da projeção de uma luz |
| chapter_04 | `vfx_camera_distance`, `vfx_gameboy` | Dither, alpha, paleta e quantização de UV |
| chapter_04 | `vfx_ray_marching`, `stencil_read`, `stencil_write` | Amostragem de volume e máscara entre passagens |
| case_study | `animated_outline`, `vfx_cracked_ice` | Deslocamento na normal e material estilizado |
| case_study | `crystal`, `die_glsl` | Vista tangente, reflexão e formas implícitas |
| case_study | `item_box_exterior`, `item_box_interior`, `item_box_symbol` | Separar casca aditiva, interior e símbolo |
| case_study | `procedural_animated_01`, `procedural_animated_02` | Animação por partes e simetria de primitivas |
| case_study | `watermelon_reflection`, `watermelon_specular` | Separar reflexão e brilho especular |

## Como transferir um estudo de caso

1. Identifique qual estágio fornece o resultado. Em `animated_outline` o ruído desloca vértices ao longo da normal. Usar somente o fragmento pode simular um recorte dentro da área desenhada, mas não estende a geometria além dela.
2. Liste recursos obrigatórios, canais, estado de blend, culling, transformação e relógio. Descubra se o resultado depende de um script, de outra superfície ou de ordem de desenho.
3. Refaça o menor experimento com geometria e entradas próprias. Por exemplo, a separação exterior/interior/símbolo sugere isolar base, pulso e detalhe do escudo. Confira o custo das camadas sobrepostas.
4. Verifique [o que atravessa a exportação](glsl-gdshader-parity.md). A presença de um GDShader no pacote não implica suporte do classificador.
