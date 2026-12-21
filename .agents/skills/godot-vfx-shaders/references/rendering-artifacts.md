# Diagnóstico de artefatos

Registre um quadro e uma região de interesse na resolução nativa. Capture separadamente o framebuffer e a apresentação no navegador. Compare com a mesma semente, câmera, tempo e escala. Mude uma variável por vez e anote a primeira etapa em que o sintoma aparece.

| Sintoma | Prova que separa as causas | Ação se confirmado |
|---|---|---|
| Cena toda em blocos | Compare canvas interno, tamanho CSS e DPR. Desative Pixel art e alterne 360p/720p | Verifique [prévia](../../../../web/previa.js), classe `pixel` e [canvas](../../../../web/shell.html) antes do shader |
| Quadrados acompanham a partícula | Amplie só o quad, depois troque pela máscara branca e exiba alpha sozinho | Confira borda transparente, pouca resolução, wrap, filtro e canal amostrado |
| Grade permanece fixa na tela | Desative pós e ruído. Procure `floor`, `mod`, amostragem discreta ou dither com UV de tela | Reative cada operação separadamente, como no [ch04](../chapters/ch04-vfx.md) |
| Halo retangular com centro suave | Desligue glow e religue um nível por vez. Observe a partícula antes do glow | Confira borda do quad e energia de entrada antes de ajustar a cadeia de reduções |
| Faixas em gradiente suave | Compare o canal bruto, o resultado antes da codificação e o PNG final | Confira precisão de entrada, alvo float, degradação para 8 bits e conversão sRGB duplicada |
| Núcleo branco e perda de matiz | Uma partícula, depois várias, com glow zerado | Localize saturação em RGB, ganho duplicado, alpha ou excesso de sobreposição |
| Anel pisca ao diminuir | Congele o tempo e varie escala e SSAA. Exiba campo de distância e cobertura | Ajuste largura de transição pelo pixel projetado e filtre a máscara reduzida |
| Textura muda de fase no segundo disparo | Compare o mesmo frame local em dois disparos separados por intervalo irregular | Rastreie frame do editor, TIME e origem do efeito |
| Distorção ou faixas só no navegador | Compare valores grandes de tempo e UV em precisão média e alta | Reduza magnitude antes de perder precisão ou teste `highp` nas operações críticas |
| Recorte ao orbitar | Desative temporariamente culling, depois confira profundidade e pivô | Verifique matriz, sentido das faces e ordem de desenho |

## Limites reais da imagem

- [Texturas 3D](../../../../src/vfx_tex3d.c) são redimensionadas proporcionalmente para lado máximo de 512. Subir um PNG para 2048 sem mudar o carregamento não entrega 2048 texels ao shader. Registre a dimensão após a carga. Trilhas e texturas comuns têm políticas de filtro distintas.
- [Máscaras](../../../../tools/generate_preset_masks.py) de anel e orbe usam 128, o flare HDR usa 256 e o escudo usa 512 nesta revisão. O gradiente de sampler do material é outro recurso. Verifique qual está em uso.
- [Glow](../../../../src/vfx_glow.c) combina níveis menores. Mudar a resolução mantendo pesos pode alterar o raio aparente. Compare com o mesmo tamanho antes de recalibrar. O [pós](../../../../src/vfx_screen.c) usa alvos alternados e sinaliza degradação. Registre a mensagem se o caminho linear cair para 8 bits.
- Uma borda que termina exatamente no limite do quad pode ficar visível mesmo com filtragem. No [gerador](../../../../tools/generate_preset_masks.py), `flare_hdr` suaviza a periferia e separa a potência entre RGB linear e alpha. Se ambos valem a raiz de P e a composição pondera RGB por alpha, o produto recupera P. Verifique a decodificação do RGB antes de reutilizar a técnica.

**Relatório mínimo.** Registre sintoma, hipótese, controle, quadro e evidência antes/depois. Marque como hipótese qualquer causa sem prova discriminante. Separe melhoria de apresentação no editor, correção do recurso exportado e ganho observado no Godot.
