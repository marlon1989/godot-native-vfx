# 2 · Lighting and Rendering

**Ideia central.** Escolha o sinal que produz o efeito antes de ajustar intensidade. Uma luz difusa depende da direção da luz, um reflexo depende também da câmera e um contorno desenhado em UV pode dispensar ambos. Avalie cada termo isoladamente em escala de cinza.

## Material e luz · §§2.1–2.6, pp. 94–121

Use uma esfera de albedo neutro, uma fonte de luz e uma câmera móvel. Retire textura, ambiente e brilho até compreender o sinal. Ao testar propriedades do material padrão, isole a função de iluminação personalizada. Ao escrever `light()`, trate separadamente a acumulação difusa e especular por luz. Um material `unshaded` exige calcular no próprio material qualquer aparência de luz desejada.

Adote N normal da superfície, L direção do ponto até a luz e V direção até a câmera, todas unitárias no mesmo espaço. Para luz pontual, subtraia posições antes de normalizar. Para uma direção, elimine a translação.

| Modelo | Cálculo essencial | Quando escolher |
|---|---|---|
| Lambert | `max(dot(N,L),0.0) * ATTENUATION` | Volume difuso, sem dependência de V |
| Lambert estilizado | Remapeie o termo difuso com `smoothstep(0.0,0.05,D)` no exercício | Corte suave entre sombra e luz |
| Phong | `pow(max(dot(reflect(-L,N),V),0.0),m)` | Controle direto do reflexo da luz |
| Blinn-Phong | `H = normalize(L+V)` e `pow(max(dot(N,H),0.0),m)` | Realce em torno do vetor intermediário |
| Rim | `s * pow(1.0 - max(dot(N,V),0.0),m)` | Separação visual da silhueta |

Proteja o caso L próximo de −V antes de normalizar H. Desative o especular quando a face não recebe aquela luz. Aumentar o expoente estreita a mancha. Confira a atenuação em cada parcela e a resposta ao duplicar a luz. Um termo emissivo adicionado dentro de cada avaliação de luz pode crescer com o número de luzes.

## Worked Example — Rim (Fresnel) · §§2.8–2.9, pp. 127–136

No exercício da malha Suzanne, desligue temporariamente `light()` e examine `RIM`, `ROUGHNESS` e `RIM_TINT`. Altere um de cada vez para separar força, largura e cor. Reative a iluminação manual e reconstrua o termo angular explicitamente.

```glsl
float fresnel(vec3 n, vec3 v, float m, float s)
{
    float f = 1.0 - max(0.0, dot(n, v));
    return s * pow(f, m);
}
```

Com os valores do exemplo complementar `rim_fresnel.gdshader`, m = 5 e s = 2. De frente, N·V = 1 produz 0. A meio caminho, N·V = 0,5 produz 0,0625. Em incidência rasante, N·V = 0 produz 2. O termo pode ultrapassar a unidade. Inspecione antes do limite de exibição. Para uso robusto, garanta base em [0,1] por saturação do produto escalar e expoente positivo.

**Transferência ao escudo.** Uma placa frontal plana oferece pouca variação de N·V e não descreve o contorno de um escudo recortado em alpha. Use a distância ao contorno em UV ou a máscara `rim.png` para o desenho atual. Reserve o termo angular para geometria curva ou normais que variam de forma intencional. Compare de frente e em órbita. Numa malha dupla face, decida explicitamente como tratar o verso.

## Cor linear e sRGB · §2.7, pp. 122–126

Classifique cada canal como cor codificada, radiância linear ou dado. Faça somas e produtos de iluminação em linear. Para uma entrada de cor sRGB, use a conversão do recurso ou uma conversão explícita no limite correto. Para valores não negativos, as funções por componente do capítulo se resumem a:

| Operação | Ramo baixo | Ramo alto |
|---|---|---|
| sRGB → linear | `x / 12.92` até 0,04045 | `((x + 0.055) / 1.055)^2.4` |
| Linear → sRGB | `12.92 * x` até 0,0031308 | `1.055 * x^(1/2.4) - 0.055` |

A tabela usa potência matemática. Em GLSL use `pow`. Como controle, 0,5 sRGB equivale a aproximadamente 0,214 linear. Alpha de cobertura 0,5 continua 0,5. Se essa diferença aparecer no formato de uma máscara, investigue o formato da textura e `source_color`. Para um dado escalar, decodificar como cor muda o limiar do efeito.

**Adaptação local.** Há uma conversão artística no especular do exemplo. Confira o [caminho de cor do projeto](../references/glsl-gdshader-parity.md) antes de transportar essa etapa. Verifique o RGB antes do glow, depois do glow e depois da saída. Limitar a energia a 1 cedo demais altera a contribuição do halo. A conversão de saída duplicada clareia os meios-tons.

## Anisotropia e luz hemisférica · §§2.10–2.12, pp. 137–169

- **Ashikhmin-Shirley.** Para o cabelo do exemplo, escolha os eixos pela orientação das tangentes. Projete H em T e B e pese os quadrados por `au` e `av`. Divida a soma por `1 − (N·H)²` para obter o expoente direcional. Compare parâmetros iguais e depois troque-os. O alongamento deve trocar de eixo.
- **Revisão de implementação.** Quando H coincide com N, a fração acima pode virar 0/0. Trate a incidência normal e denominadores rasantes. O trecho intermediário da p. 156 atribui N·H à variável `VdotH`. Distinga as duas projeções ao implementar e teste com V oblíquo. Um trecho didático intermediário também pode retornar uma constante.
- **Hemisfério.** Transforme a normal para mundo. Remapeie Y com `t = 0.5 * N.y + 0.5` e use `smoothstep(s,1.0-s,t)` para misturar solo e céu, mantendo s abaixo de 0,5. Ao girar apenas a câmera, o céu deve ficar no alto do mundo.

## Reuso e normal map · §§2.13–2.14, pp. 170–185

O `ShaderInclude` do pacote agrupa cálculos comuns. Confira se o arquivo incluído acompanha qualquer cena exportada. O gerador atual embute código, portanto teste o pacote isolado de `res://assets`.

Para amostra RGB de normal tangente com três componentes válidos, decodifique `2.0 * rgb - 1.0`, normalize e transforme pela base TBN. Ao usar uma entrada do motor que já decodifica o mapa, entregue o formato que essa entrada espera. Uma amostra neutra (0,5, 0,5, 1) deve recuperar N. Se a cavidade parecer uma saliência, verifique orientação de Y, origem da textura e sinal da binormal.

Consulte [ch01](ch01-mesh.md) para a base tangente e [ch04](ch04-vfx.md) para separar efeitos de superfície dos efeitos de tela.
