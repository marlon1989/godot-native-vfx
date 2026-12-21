# 4 · Advanced VFX and Post-Processing

**Ideia central.** Escolha a informação que falta ao fragmento. A própria textura resolve um símbolo, a cor da cena resolve um filtro, a distância ao observador resolve um fade e uma máscara escrita por outro objeto exige comunicação entre desenhos. Cada escolha traz dependências de renderização.

## Worked Example — paleta e grade do efeito Game Boy · §§4.1–4.2, pp. 282–298

O exemplo `vfx_gameboy.gdshader` coloca um material `canvas_item` sobre a cena, lê `hint_screen_texture` com `SCREEN_UV` e combina redução de resolução, paleta e padrão alternado. Para reproduzir ou diagnosticar o efeito, ligue as três etapas separadamente.

1. Confirme a cópia sem efeito. Use um detalhe em cada canto para conferir a orientação. `SCREEN_PIXEL_SIZE` mede o passo de um pixel em UV. Seu inverso é a resolução.
2. Converta UV em pixels. Com um bloco de lado s positivo, obtenha `cell = floor(px / s)`. O shader do pacote amostra `cell*s + s`. Uma variante que reduz o viés de margem amostra `cell*s + 0.5*s`. Normalize novamente e teste o último bloco quando a resolução não é múltipla de s.
3. Calcule a luminância ponderada e converta-a em um índice discreto.

```glsl
float t = max(0.0, dot(color, vec3(0.2126, 0.7152, 0.0722)));
t = smoothstep(0.1, 0.9, t);
int idx = min(3, int(floor(t * 4.0)));
```

4. Busque o centro da entrada na paleta vertical. O exemplo usa X = 0,5 e Y = `1.0 - (0.125 + 0.25*float(idx))`. Com branco, t = 1 produziria índice 4 sem a proteção. Com cinza linear 0,5, o índice fica em 2.
5. O exercício portado de Shadertoy cria `mod(cell.x + mod(cell.y,2.0),2.0)`. Multiplicar RGB por esse fator apaga casas alternadas. Desative-o independentemente da paleta e da amostragem em blocos.

**Leitura diagnóstica.** A grade do capítulo é intencional. Uma textura suave com amostragem quantizada pode parecer de baixa resolução. Se o problema ocorrer apenas em um halo e a cena continuar detalhada, investigue as reduções e a reconstrução do glow antes de atribuir a causa a esse padrão.

## Portar por unidade · §4.2

| Entrada de origem | Equivalência conceitual | Teste mínimo |
|---|---|---|
| `mainImage` e saída de cor | `fragment()` e `COLOR` em canvas, `main()` e `finalColor` em GLSL local | Cor constante e alpha conhecido |
| Coordenada em pixels | `SCREEN_UV / SCREEN_PIXEL_SIZE` | Compare cantos e centro de pixel |
| Resolução do alvo | `1.0 / SCREEN_PIXEL_SIZE` | Mude a resolução mantendo o aspecto |
| Textura da imagem | Cópia de tela ou cena anterior em `texture0` | Cópia idêntica antes de deslocar amostras |
| Tempo | Escolha entre tempo global e tempo do efeito | Pause, busque e repita |

As colunas de teste e o mapeamento para raylib são adaptações. Uma dependência de passagens anteriores ou feedback exige recursos próprios. Verifique o domínio Y no destino e aplique a inversão somente se a cópia estiver invertida.

## Transparência pela distância · §4.3, pp. 299–314

O exemplo `vfx_camera_distance` separa a cor da opacidade. Passe a posição mundial do vértice ao fragmento. Para distância máxima D positiva, calcule `u = clamp(distance(pos_ws,CAMERA_POSITION_WORLD)/D,0.0,1.0)` e `focus = u*u`. Com metade da distância, a contribuição é 0,25. O efeito desaparece perto da câmera.

- Visualize `focus` sozinho. Um erro de espaço aparece como mudança de intensidade ao transladar objeto e câmera juntos.
- Misture a cor de borda com a base usando `focus`. A opacidade do exemplo usa `alpha * mix(noise,1.0,focus) * focus`. Quando focus chega a 1, a máscara original volta integralmente.
- O ruído do exemplo depende de `SCREEN_UV`. A superfície pode deslizar sob o padrão. Para ruído preso à peça, escolha UV local. Desative o ruído ao comparar os relógios de dois renderizadores.
- Separe teste de profundidade, escrita de profundidade e ordem de transparência. Reproduza duas superfícies cruzadas antes de propor uma pré-passagem de alpha. O fade por câmera não fornece a distância até outra geometria.

## Ray Marching em textura 3D · §4.4, pp. 315–332

O exemplo de nuvens amostra **densidade** num volume. Uma densidade não fornece o tamanho seguro de avanço que uma distância até a superfície poderia fornecer. Decida se é preciso integrar um meio ou achar a primeira superfície.

1. Obtenha origem e direção do raio no mesmo espaço do volume. O exemplo usa um deslocamento e inverte Y na amostra. Para uma caixa rotacionada ou escalada, transforme para o domínio local e delimite entrada e saída.
2. Avance pelo raio e leia densidade. Verifique o volume em fatias antes de adicionar iluminação. Para cada amostra, sonde também a direção da luz e converta a densidade acumulada em atenuação exponencial.
3. Acumule a contribuição iluminada ponderada pela transmitância restante. Use a transmissão para a opacidade e uma rampa sombra–meio–luz para a cor.
4. Os parâmetros do exemplo são 128 avanços de 0,01 e 6 amostras de luz de passo 0,05 por avanço. Isso pode chegar a 896 leituras de volume por fragmento. Não adote esse orçamento automaticamente para partículas sobrepostas.

**Adaptação.** Ao variar a contagem, conserve a extensão do percurso e verifique a opacidade de um meio homogêneo. Uma integração por segmento com `T *= exp(-sigma * density * ds)` torna explícito o comprimento ds. Pare ao sair da caixa ou quando a contribuição restante for desprezível para a imagem. Meça o erro. Para o caminho 3D atual, considere fatias ou flipbook pré-calculado apenas se houver suporte ao formato no destino.

## Stencil Buffer · §4.5, pp. 333–350

O portal do capítulo associa duas superfícies. A primeira marca pixels com `stencil_mode write, 1;`. A segunda seleciona a mesma referência com `stencil_mode read, compare_equal, 1;`. Teste a silhueta de escrita, depois o leitor com cor sólida e enfim a textura. Examine sequência de desenho, profundidade e interferência de referências entre portais. Desligar o teste de profundidade pode tornar o interior visível através de paredes.

No projeto, confirme que há stencil no alvo, estado de escrita/leitura e controle de ordem nas duas implementações. Um arquivo de fragmento sozinho não cria essas condições. Para uma abertura contida em uma única superfície, teste o [recorte de ch03](ch03-procedural.md). Para pós local consulte [paridade](../references/glsl-gdshader-parity.md).
