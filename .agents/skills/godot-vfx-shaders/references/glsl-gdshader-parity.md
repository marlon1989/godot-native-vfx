# Paridade entre GLSL e GDShader

Guia do repositório. Reconfirme as listas, limites e testes quando a arquitetura mudar. Consulte [ch01](../chapters/ch01-mesh.md) para coordenadas e [ch02](../chapters/ch02-lighting.md) para cor.

## Identifique o caminho real da camada

| Origem | Renderização local | Exportação nativa v1 |
|---|---|---|
| `shader` 2D | `vfx_shader_draw`, quad, `fragTexCoord`, `finalColor` | Recusada em efeito linear |
| `screen` com pós | `vfx_shader_post` recebe `texture0` e o retângulo de origem já inverte Y | Sem camada correspondente na v1 |
| `particles3d` comum | Material HDR padrão e textura | `StandardMaterial3D` |
| `particles3d` com `material.shader` | Arquivo GLSL de fragmento, valores e samplers da camada | `ShaderMaterial` com código gerado para famílias reconhecidas |
| `trail3d` | [vfx_trail3d.c](../../../../src/vfx_trail3d.c) | Trilha e shader próprios, incluindo troca de UV e opção de vermelho como alpha |

[Espaço do JSON](../../../../src/vfx_json_space.c) por omissão é sRGB. Em linear, `flipbook`, `flash`, `particles`, `trail` e `shader` são recusados. O [exportador](../../../../web/godot_export.js) exige `color_space: "linear"` e aceita `particles3d` e `trail3d`. A opção `paraJogo` omite chão, câmera e glow da cena autônoma. Ao comparar, replique o ambiente no jogo ou faça a prova na cena autônoma.

## Especifique as entradas antes de escrever o código

- [Cabeçalho e parâmetros](../../../../src/vfx_shader.c) acrescentam `#version 330` no desktop e `#version 300 es` com `precision mediump float;` na Web. Deixe o arquivo `.fs` sem essas linhas. A carga padrão de fragmento não injeta um novo estágio de vértices, tangentes, câmera ou profundidade.
- `u_frame` é o frame recebido pelo shader. `u_time` divide esse valor por `VFX_FPS`, hoje 60. O material 3D usa `ctx->frame`. O escudo lê `u_phase` (idade da partícula dividida pela vida) e usa `INSTANCE_CUSTOM.y` no Godot. A camada 2D recebe `elapsed`. Rastreie o chamador antes de assumir tempo local da partícula. O GDShader gerado usa `TIME` global em scroll e dissolve. Para fase reproduzível, defina origem e atualização do tempo nos dois lados e teste pausa, busca e redisparo. Uma nova entrada também afeta a identificação do shader.
- [Metadados](../../../../tests/test_shader_meta.c) aceitam `uniform float Radius; // @range 0 1` e `uniform vec3 Tint; // @color` na mesma linha. Verifique o consumidor da interface para a camada alvo. Use nomes válidos e distintos dos reservados. Um uniform eliminado por falta de uso pode ficar inativo.
- [JSON de materiais](../../../../src/vfx_json_mat.c) limita valores e samplers juntos a `VFX_MAX_UNIFORMS`, hoje 8. Nome com menos de `VFX_NAME_LEN` caracteres, hoje 64. Para textura use caminho relativo de PNG com barra normal ou gradiente com `gradient`, `from`, `to` e `repeat`. O gradiente local tem 64 × 64 texels. Repetição 0 limita, 1 repete e 2 espelha.
- O leitor C aceita escalar e vetores de 2 a 4 componentes em material. O serializador `valorParametro` aceita número, vetor de 2 ou 3 componentes, textura por caminho e gradiente. Evite vec4 configurável, matriz, booleano ou volume 3D até haver suporte de ponta a ponta. Defina padrões idênticos quando o JSON omitir valores e confira o comportamento após trocar de preset.

## Cor, cobertura e escala

[Material 3D](../../../../src/vfx_material3d.c) envia `u_hdr` pelo caminho de cor do efeito. O shader linear padrão combina textura, `colDiffuse`, `fragColor` e tintura. O controle `u_vtx` vale para esse material padrão. Verifique separadamente o shader personalizado. Samplers nomeados por arquivo usam `vfx_3d_texture` e a textura base linear tem caminho próprio. Registre o canal e a interpretação de cada recurso antes de acrescentar `source_color` ao destino.

| Semântica | GLSL local de material personalizado | GDShader exportado |
|---|---|---|
| Coordenadas | `fragTexCoord` | `UV` |
| Modulação | `fragColor * colDiffuse` e `u_hdr` no RGB conforme a família | `COLOR` com valores da partícula |
| Cor da superfície | `finalColor.rgb` | `ALBEDO` em material `unshaded` |
| Cobertura | `finalColor.a` | `ALPHA` |
| Composição | Estado do desenho | `blend_mix/add/sub/mul`, culling e ordem |

Não multiplique o ganho HDR novamente no destino. Teste uma textura branca e tintura conhecida com uma única partícula. Compare alpha e energia antes de adicionar partículas sobrepostas. Verifique se a fórmula de blend multiplica alpha antes de pré-multiplicar RGB.

## Exemplo de equivalência para scroll

Compare estas expressões reduzidas com os fontes reais antes de alterar a fase. A máscara deve permanecer fixa enquanto a textura se move.

~~~glsl
// GLSL em godot_scroll.fs
float a = texture(MainTex, fragTexCoord + u_time * Speed).r
        * texture(Mask, fragTexCoord).r;
vec4 tint = fragColor * colDiffuse;
finalColor = vec4(tint.rgb * u_hdr, tint.a * a);
~~~

~~~glsl
// GDShader no corpo de fragment()
float a = texture(MainTex, UV + TIME * Speed).r * texture(Mask, UV).r;
ALBEDO = COLOR.rgb;
ALPHA = COLOR.a * a;
~~~

Como prova controlada, use UV (0,25, 0,5), velocidade (0,5, 0) e relógio de 0,5 s nos dois caminhos. MainTex deve ser lida em (0,5, 0,5), Mask em (0,25, 0,5). Com amostras vermelhas de 0,8 e 0,5 e alpha de entrada de 0,5, espere alpha de saída 0,2 antes do blend. Se a máscara gerada tiver RGB branco e forma somente em alpha, o canal vermelho será constante. Use uma máscara de dados apropriada ou defina outra família com semântica explícita.

## Portar ou revisar uma família

1. Abra [gdshader gerado](../../../../web/godot_export_shader.js) e [classificador](../../../../web/godot_shader.js). Hoje existem `godot_scroll` e `godot_dissolve`. O primeiro amostra vermelho de MainTex animada e Mask fixa. O segundo mistura canais e alpha, sem recorte por limiar.
2. Defina uma função comum. Para um anel, use a [receita](../patterns.md) e passe `fragTexCoord` no editor e `UV` no destino. Compare primeiro um valor constante de raio, depois a curva. Declare nomes, tipos, canais e unidades equivalentes.
3. Inclua o novo `.fs` no caminho de distribuição desktop/Web. Confirme descoberta na máquina de shaders e nos arquivos empacotados. Registre a família em ambos os mapas `PORTADOS` e gere o material com modos válidos. Billboards personalizados aceitam `none` e `particles`. Preserve escala e rotação da partícula.
4. O classificador compara a lista ordenada de nomes dos uniforms. Nomes idênticos podem rotular duas fórmulas diferentes como a mesma família. Teste esse caso explicitamente. Se houver ambiguidade, introduza diferenciação verificável no formato e mantenha compatibilidade com os materiais antigos. Tipos e corpo também merecem revisão.
5. Confira [testes de ida e volta](../../../../tests/test_godot_export.js). Compare shader, valores, valores omitidos, caminhos, gradiente, blend, cull, prioridade e billboard. Inclua um caso inválido. Faça a prova no Godot sem depender das pastas do livro.

Use o [verificador](../scripts/check-shaders.js) e depois o [roteiro visual](../validation/visual-quality.md). Coincidência dos parâmetros não comprova igualdade entre imagens.
