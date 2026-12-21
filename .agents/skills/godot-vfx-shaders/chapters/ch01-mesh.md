# 1 · Introduction to Mesh Composition

**Ideia central.** Antes de escolher uma equação, identifique em que espaço seus operandos existem e em que estágio o resultado precisa variar. O mesmo deslocamento pode ficar preso à superfície, permanecer no mundo ou acompanhar a câmera.

## Dados e estágios · §§1.1–1.5, pp. 10–39

Isole uma superfície e um material. Verifique se o recurso é compartilhado antes de modificar a instância. Use uma textura assimétrica, escala conhecida e câmera controlável. Uma esfera disfarça erros de rotação, um quad com cantos identificáveis os revela.

| Dado | Papel | Teste de inspeção |
|---|---|---|
| Posição de vértice | Localiza um ponto na geometria | Mova apenas o objeto |
| Índices | Determinam triângulos e orientação | Inspecione as duas faces com culling controlado |
| UV | Parametriza a superfície | Visualize `vec3(UV, 0.0)` |
| Normal | Orienta a superfície | Mostre `0.5 + 0.5 * normalize(NORMAL)` |
| Tangente e binormal | Definem os eixos da textura sobre a malha | Compare os sinais nas costuras e ilhas espelhadas |
| Cor de vértice | Transporta tintura ou outro atributo interpolado | Substitua temporariamente a textura por branco |

Decida a frequência do cálculo. Um `uniform` serve a uma entrada comum ao desenho. `vertex()` modifica os vértices disponíveis. A rasterização interpola atributos e `varying` pelo triângulo. `fragment()` avalia textura, cor e cobertura naquele ponto. Uma deformação calculada só nos quatro cantos de um quad não produz uma borda ondulada detalhada. Use mais geometria se a silhueta física for essencial ou recorte pela máscara no fragmento.

**Teste de interpolação.** Calcule uma direção nos vértices, transporte-a e normalize no fragmento antes de medir ângulos. Para uma função não linear, compare calcular a função em cada vértice com calcular sobre os dados interpolados. Pontos distantes em um triângulo grande podem esconder uma variação no meio.

## Coordenadas e matrizes · §§1.6–1.8, 1.10–1.12

Nomeie os valores por espaço, como `pos_os`, `pos_ws` e `pos_vs`. Para vetores coluna, a transformação mais à direita atua primeiro.

| Passagem | Operação em shader espacial | Invariante útil |
|---|---|---|
| Objeto → mundo | `MODEL_MATRIX * vec4(pos_os, 1.0)` | Origem local vira a posição da instância |
| Mundo → vista | `VIEW_MATRIX * pos_ws` | Origem da câmera vai à origem de vista |
| Vista → recorte | `PROJECTION_MATRIX * pos_vs` | Preserve W para a divisão de perspectiva |
| Vista → mundo | `INV_VIEW_MATRIX * pos_vs` | Ida e volta recuperam o ponto |
| Vista → tangente | Projeções sobre T, B, N da superfície em vista | Vista frontal dá XY próximo de zero |

A componente homogênea 1 incorpora translação. Com 0, o deslocamento da origem desaparece e a parte linear ainda pode alterar comprimento. Na rota padrão espacial, verifique o significado de `VERTEX` por estágio. Com `skip_vertex_transform`, assuma explicitamente as transformações omitidas. Se gravar `POSITION`, forneça o resultado em espaço de recorte.

Escolha o espaço pelo movimento relativo. Para poeira fixa no ambiente, derive o padrão da posição mundial. Para uma marca que acompanha a partícula, prefira UV ou posição local. Para uma vinheta, escolha coordenadas de tela. Faça três verificações separadas movendo modelo, câmera e orientação.

## Worked Example — billboard · §1.11, pp. 75–82

O exercício `billboard_effect` troca a base de orientação da malha pela base da câmera e conserva a posição do objeto. O trecho central do exemplo é a construção por colunas.

```glsl
mat4 BILLBOARD_MATRIX = mat4(
    INV_VIEW_MATRIX[0],
    INV_VIEW_MATRIX[1],
    INV_VIEW_MATRIX[2],
    MODEL_MATRIX[3]
);
```

1. Salve a posição local antes de transformá-la. A quarta coluna da matriz de modelo mantém o centro no mundo.
2. Multiplique o ponto local pela nova matriz, depois pela vista e pela projeção. No exemplo, o caminho manual termina em `POSITION`.
3. Aplique a textura nas UV originais e preserve alpha. Orbite a câmera. A face deve continuar legível sem o centro deslizar.
4. Altere a escala do modelo. Como as três colunas originais foram substituídas, a escala da instância precisa de tratamento próprio se fizer parte do desenho.

**Adaptação local.** O código de [exportação](../../../../web/godot_export_shader.js) já recompõe escala pelos comprimentos das colunas e rotação por `INSTANCE_CUSTOM.x` em `MODELVIEW_MATRIX`. Uma substituição literal pelo exemplo perderia controles. Compare ângulo zero e um quarto de volta usando uma textura assimétrica e escala desigual. Inspecione a orientação da frente e o culling antes de inverter UV.

## Paralaxe e composição · §§1.7–1.9, pp. 49–70

No exemplo `anime_eyes`, projete o observador em uma base tangente ortonormal. Use profundidade local para dosar o desvio da camada interna e preserve contorno e reflexo nas coordenadas originais.

```glsl
vec3 view_ts = normalize(vec3(dot(T, V), dot(B, V), dot(N, V)));
vec2 uv_inner = uv + view_ts.xy * depth * amount;
vec3 eye = mix(inner, border.rgb, border.a);
eye = mix(eye, eye + shine.rgb, shine.a);
```

Aqui `inner` é a amostra em `uv_inner`. No exercício, o sinal da tangente é invertido para a orientação do modelo. Determine o sinal por movimento lateral conhecido. Deslocar também a borda destrói a leitura de profundidade. Se `amount = 0`, recupere exatamente a amostra original. Em uma textura isolada, repetir fora de 0–1 pode trazer a íris da margem oposta.

**Decisões finais.** Escolha o espaço antes do ruído. Preserve transformações existentes ao alterar a orientação. Separe a coordenada que movimenta a textura da que limita o efeito. Para vetores usados em iluminação, siga [ch02](ch02-lighting.md). Para ordem de rotação, veja [ch03](ch03-procedural.md).
