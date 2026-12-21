# 3 · Procedural Shapes and Vertex Animation

**Ideia central.** Defina a forma por uma função das coordenadas. Separe domínio, contorno, cobertura, movimento e cor para controlar cada aspecto sem redesenhar a textura. O capítulo começa com desigualdades e desenvolve também uma distância a segmento. Nem toda máscara implícita representa uma distância em unidades físicas.

## Compor formas · §§3.1–3.3, pp. 187–225

O exercício da caveira de pirata organiza o desenho em cabeça, mandíbula, olhos, nariz, bandana, sobrancelhas e ossos. A sequência é útil para qualquer emblema simétrico.

1. Centralize a textura. No desenho do capítulo `p = vec2(UV.x - 0.5, 0.5 - UV.y)` coloca Y para cima. Escolha explicitamente o sentido no destino. Em domínio retangular, corrija a proporção se quiser raios iguais em pixels.
2. Construa uma forma de cada vez. Para o disco, `dot(p,p) < r*r` evita raiz se só interessa saber se o ponto pertence à região. Se a espessura precisa ser expressa em unidades do domínio, use `length(p)-r`.
3. Para dois olhos, dobre o domínio com `abs(p.x)` e só depois subtraia a distância ao eixo. A ordem oposta produz outro centro. Desloque o rosto por um parâmetro comum.
4. Defina uma peça alongada em coordenadas locais, desloque a origem até o pivô e rotacione os pontos de consulta. Espelhe a peça para a outra metade. Ao girar o domínio, a forma aparente gira no sentido inverso.
5. Recorte as cavidades, limite a bandana à cabeça e exclua os ossos de uma região um pouco maior que a cabeça. No exercício, a margem de 0,03 acompanha o tamanho da cabeça. Reveja a margem ao mudar a escala do domínio.
6. Pinte em ordem. Separe as operações que abrem furos, as que cobrem a camada anterior e as que somam luz. Inspecione alpha sozinho em fundo escuro e claro.

| Operação | Máscaras binárias de interior 1 | Distâncias negativas no interior |
|---|---|---|
| União | `max(a,b)` | `min(da,db)` |
| Interseção | `a*b` | `max(da,db)` |
| Recorte A menos B | `a*(1.0-b)` | `max(da,-db)` |
| Borda de meia largura h | Construa duas regiões aninhadas | `abs(d)-h` |

A coluna de distâncias é uma generalização para o projeto. Min/max conservam a região e o sinal, mas o resultado pode perder exatidão métrica junto às interseções. Para bordas suaves, combine os campos antes de suavizar. Em máscaras já filtradas, produtos sucessivos escurecem as transições.

**Por que parametrizar as dependências.** Se só o raio da cabeça cresce, a mandíbula e os ossos deixam de acompanhar o desenho. Experimente os extremos de cada controle. Em um escudo, defina a borda, a margem da grade e o símbolo no mesmo sistema local ou justifique o que fica fixo em pixels.

## Animação de vértices · §3.4, pp. 226–238

O exercício de interface usa uma oscilação de escala e uma compensação de centro. Para um pivô c, derive `p2 = c + (p-c)*scale`. Se a origem for o canto e o tamanho da peça for L, a compensação é `L*(scale-1.0)/2.0`. Verifique o tamanho da peça na tela antes de inferi-lo da textura, sobretudo em atlas.

O exemplo varia a fase por `dot(COLOR.rgb,COLOR.rgb)` e calcula uma escala `1 + A + A*sin(phase)`. Para A positivo, o intervalo vai de 1 a 1+2A. A fase avança com PI vezes a velocidade por segundo. Um ciclo leva 2 dividido pela velocidade. Se a intenção for oscilar em torno de 1, retire o deslocamento A conscientemente.

**Adaptação.** Duas cores distintas podem ter o mesmo módulo. Em partículas com gradiente animado, derivar a fase da cor pode causar saltos. Prefira a idade ou uma fase estável já disponível. Se a camada inteira pulsa, compare usar a curva de escala existente antes de criar um estágio de vértices novo.

## Worked Example — reflexo móvel na interface · §3.5, pp. 239–251

O exemplo `ui_animation.gdshader` simula um brilho especular que atravessa a figura. Construa o segmento vertical com extremos em Y = 0,8 e 0,2 e X = 0,5 + deslocamento. Projete o ponto na reta e restrinja a projeção ao segmento.

```glsl
float segment_sd(vec2 uv, vec2 p0, vec2 p1)
{
    float h = projection(uv, p0, p1);
    h = clamp(h, 0.0, 1.0);
    vec2 p2 = p0 + h * (p1 - p0);
    return distance(p2, uv);
}
```

A projeção escalar é `dot(uv-p0,p1-p0) / dot(p1-p0,p1-p0)`. Se os extremos coincidirem, retorne a distância a p0. No centro da tela com deslocamento zero, h = 0,5 e a distância é zero. Em (0,5, 1), h é limitado a zero e a distância é 0,2. Sem o limite surgiria uma reta infinita.

1. Faça `t = TIME / 2.0` e `offset = fract(t)*3.0 - 1.5`. A faixa começa e termina fora da peça. O exercício desativa a faixa em ciclos alternados.
2. Varie o domínio com o canal azul da textura para quebrar a uniformidade da faixa. Preserve uma variante sem deformação para testar a orientação.
3. A função acima devolve distância **sem sinal**. Subtraia um raio para obter o campo de uma cápsula. Para a transição do exemplo, use a forma portável `1.0 - smoothstep(0.1,0.2,d)` com limites crescentes.
4. Aplique a máscara temporal também à cor. Preserve alpha original. Na interface do capítulo há saturação de RGB. Em um emissor HDR local, avalie energia antes de qualquer saturação.

## Rotações · §§3.6–3.8, pp. 252–279

Para uma rotação no plano, leve o pivô à origem, aplique seno e cosseno e recoloque a origem. Converta graus uma vez. Teste o vetor (1,0) em ângulo zero e em um quarto de volta. Se a rotação for para amostrar uma projeção, use a transformação inversa do projetor.

Na projeção de luz por quaternion, subtraia a posição da luz da posição mundial. Construa `q = (normalize(axis)*sin(angle/2), cos(angle/2))` para eixo não nulo. O exemplo usa ângulos negativos e compõe `qz * (qx * qy)` com produto de quaternions. Embuta o vetor em (x,y,z,0) e calcule `q p conjugate(q)` para q unitário. Projete XY, some 0,5 e use a máscara para interpolar as duas texturas. Trocar a ordem muda a projeção em rotações combinadas. Compare matriz e quaternion com dois eixos ativos.

Para um anel com suavização por derivadas e alternativas offline, consulte [receitas](../patterns.md). Para conversão do relógio de animação, veja [paridade](../references/glsl-gdshader-parity.md).
