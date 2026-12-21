# Receitas para presets

Adaptações ao projeto. As relações geométricas vêm de [ch03](chapters/ch03-procedural.md), a separação entre cor e luz de [ch02](chapters/ch02-lighting.md). Os valores de teste são sugestões locais. Confira a [paridade](references/glsl-gdshader-parity.md) ao criar parâmetros.

## Onda de choque · Impacto Brilho 3D

**Quando usar.** Expansão com centro vazio, sem mover partículas individuais.

**Como executar.** Na camada `OndaChoque` de [impacto_brilho_3d](../../../vfx/impacto_brilho_3d.json), comece com `ring.png`, curva de escala e fade. Se a largura precisar variar independentemente do raio, o núcleo abaixo funciona em fragmentos GLSL e GDShader. Chame com UV de um quad quadrado. Use razão largura/altura para X se o domínio for de tela.

```glsl
float ring_mask(vec2 uv, float radius, float half_width) {
    vec2 p = uv - vec2(0.5);
    float r = length(p);
    float aa = max(0.5 * fwidth(r), 0.0001);
    float d = abs(r - radius) - half_width;
    return 1.0 - smoothstep(-aa, aa, d);
}
```

Calcule derivadas antes de desvios por fragmento. Teste raio 0,30 e meia largura 0,015 em UV. O centro e os cantos devem ficar vazios e o círculo de raio 0,30 deve ser contínuo. Com raio menor que a meia largura aparece um disco. Use fade no nascimento se necessário. Deixe margem para `radius + half_width + aa`. Para larguras muito menores que um pixel, meça cintilação e conservação de energia.

**Custo.** A curva de escala também escala a espessura. A função dá controle por fragmento e exige nova família para exportação. [onda_choque.fs](../../../shaders/onda_choque.fs) é um efeito 2D separado. Ao revisá-lo, prefira uma rampa crescente complementada a limites invertidos em `smoothstep`.

## Escudo de energia · contorno e pulso

**Quando usar.** Um emblema deve permanecer nítido enquanto a borda pulsa.

**Como executar.** No [escudo](../../../vfx/escudo_energia_3d.json), isole `Brasao`, depois `PulsoBorda` e `FaiscasCampo`. O gerador usa o máximo de semiplanos para a silhueta e duas grades deslocadas para o padrão. Derive a borda do mesmo campo que limita o interior. Modifique a amplitude da borda sem alterar a escala da grade. Confira o alinhamento no começo e no fim do ciclo.

**Custo.** Máscaras pré-calculadas usam menos operações por fragmento. Uma grade que se desloca por baixo de um contorno fixo pede duas coordenadas distintas. Use scroll somente se a máscara estiver no canal esperado. Fresnel angular requer normais adequadas.

## Aura pulsante · Cura Verde 3D

**Quando usar.** Um halo deve permanecer visível durante o ciclo.

**Como executar.** Use [aura.fs](../../../shaders/aura.fs) como estudo 2D. Normalize a distância por raio positivo e multiplique uma rampa de entrada por outra de saída. A oscilação `0.75 + 0.25*sin(2πt)` mantém ganho entre 0,5 e 1. Em [cura_verde_3d](../../../vfx/cura_verde_3d.json), experimente primeiro modular `HaloBase` mantendo o movimento de `OrbesCura` e `CentelhasDouradas`. Confira o último e o primeiro quadro com os demais emissores desligados.

**Custo.** Uma curva resolve um pulso comum. Para uma espiral, varie fase por ângulo e raio em coordenadas locais e teste a costura angular.

## Feixe · faixa com brilho móvel

**Quando usar.** Linha com extremidades arredondadas ou reflexo que percorre uma superfície.

**Como executar.** Use a projeção limitada do [segmento](chapters/ch03-procedural.md). Com extremos iguais, use distância ao ponto. Subtraia o raio, suavize e multiplique a faixa pela cobertura da peça. Para fluxo contínuo, experimente uma textura repetível e `godot_scroll`. Em trilhas, confira a permuta dos eixos e o sinal da velocidade no shader próprio.

**Custo.** Uma faixa em UV é barata, mas estica com a malha. Uma trilha acompanha a trajetória e exige validar curvatura, continuidade e largura ao mover a câmera.

## Dissolução · escolha o significado do controle

**Quando usar.** A cobertura precisa desaparecer durante a animação.

**Como executar.** Em [godot_dissolve.fs](../../../shaders/godot_dissolve.fs) o alpha antes da modulação é `main_tex.a * (1.0 - DissolveAmount)`. O ruído altera RG da mistura. Teste 0, 0,5 e 1. Para corrosão espacial, compare um canal de ruído a um limiar móvel com uma transição de largura positiva. Mova o limiar além dos extremos para garantir cobertura total e desaparecimento completo. Extraia o filete emissivo pela diferença entre duas rampas deslocadas.

**Custo.** O shader existente implementa uma mistura específica. Uma nova semântica exige distinguí-la na importação e preservar cenas antigas.

## Clarão e faíscas · controle de energia

**Quando usar.** O núcleo perde a cor ou aparece uma borda quadrada no halo.

**Como executar.** Isole `Clarao` de [fogos_artificio_3d](../../../vfx/fogos_artificio_3d.json) ou do impacto. Compare a mesma máscara com glow desligado, depois com um nível e depois com a pilha original. Inspecione alpha nas quatro bordas. Compare `flare` e `flare_hdr` respeitando a codificação de cada uma.

**Custo.** Mais partículas aditivas aumentam o trabalho e a luminância. Com a câmera fixa, compare cobertura de pixels e saturação antes de aumentar a contagem.
