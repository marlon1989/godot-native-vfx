---
name: godot-vfx-shaders
description: "Crie, porte, revise e depure shaders, máscaras procedurais e presets do godot-vfx. Use para SDF, UV, billboards, animação, Fresnel, HDR, glow, serrilhado, artefatos quadriculados e paridade entre raylib GLSL 330, WebGL 2 e Godot Forward+. Consulte também por capítulo de The Godot Shaders Bible, de Fabrizio Espíndola."
---

# Shaders para o godot-vfx

Use a raiz do repositório como diretório de trabalho. Os links são relativos à skill. Leia somente o material necessário para a tarefa. Para uma consulta ao livro, abra o capítulo indicado e cite a seção e a página impressa. Para uma mudança no projeto, confirme a implementação vigente antes de editar.

## Comece pelo resultado visível

1. Identifique preset, camada, instante, câmera, plataforma e destino da exportação. Separe a aparência desejada do sintoma. Preserve seed, curvas e duração ao investigar o desenho de uma partícula.
2. Escolha o caminho mais simples que mantenha os controles pedidos e o destino compatível. Verifique [contratos de integração](references/glsl-gdshader-parity.md) antes de introduzir um material.
3. Faça uma prova isolada. Mostre primeiro UV, máscara ou vetor como cor. Reintroduza textura, intensidade, composição e glow em etapas. Para depuração, use o [diagnóstico por sintoma](references/rendering-artifacts.md).
4. Implemente a matemática comum e adapte entradas e saídas em cada ambiente. Registre a unidade dos controles, extremos, padrão, relógio e espaço de cor. Diferencie valores de máscara, cor e energia.
5. Valide os caminhos afetados pelo [roteiro de qualidade](validation/visual-quality.md). Relate evidências, diferenças remanescentes e o que ficou sem teste. Em pedidos de análise, limite a entrega ao diagnóstico e às recomendações.

## Decida onde calcular

| Necessidade | Primeiro caminho | O que conferir |
|---|---|---|
| Forma fixa que só muda de tamanho, cor ou opacidade | Máscara gerada uma vez e curvas do preset | Resolução efetiva da textura e filtragem |
| Movimento de textura ou mistura já suportada | Reutilizar `godot_scroll` ou `godot_dissolve` | Canal lido, modo de mistura e fase |
| Contorno dependente de parâmetros ou animação interna | Função de distância no fragmento | Suavização em pixels, custo e portabilidade |
| Orientação da partícula ou posição da silhueta | Transformação existente da geometria, CPU ou estágio de vértices | Espaço, pivô, subdivisões e equivalente no destino |
| Efeito que lê a imagem composta | Pós-processamento da cena | Ordem, resolução e suporte no exportador |
| Portal com stencil ou volume 3D | Prova de capacidade separada | Buffers, unidades de textura e custo por fragmento |

Um preset linear exportável usa as camadas aceitas pelo exportador. Uma camada 2D `shader` pode ilustrar uma fórmula, mas não serve diretamente como material de `particles3d`. Uma máscara estática de anel mais escala animada mantém o fluxo nativo atual. Espessura independente do raio pode justificar outro material.

## Índice do livro

Fabrizio Espíndola, *The Godot Shaders Bible*, Jettelly, primeira edição de 2026, versão 0.1.2. Quatro capítulos, 361 páginas no PDF. Os exemplos da edição chegam ao Godot 4.6 rc1. Confira a versão usada nos testes do repositório.

| Capítulo | Seções e páginas | Quando abrir |
|---|---|---|
| [ch01 · Introduction to Mesh Composition](chapters/ch01-mesh.md) | 1.1–1.12, pp. 9–92 | UV, pipeline, espaços, tangentes, billboard, matrizes |
| [ch02 · Lighting and Rendering](chapters/ch02-lighting.md) | 2.1–2.14, pp. 93–185 | Lambert, Blinn-Phong, sRGB, Fresnel, anisotropia, normais |
| [ch03 · Procedural Shapes and Vertex Animation](chapters/ch03-procedural.md) | 3.1–3.8, pp. 186–279 | Máscaras, distância ao segmento, brilho animado, rotações |
| [ch04 · Advanced VFX and Post-Processing](chapters/ch04-vfx.md) | 4.1–4.5, pp. 280–350 | Paleta, Shadertoy, transparência, volumes e stencil |

## Índice por tarefa

- **Animação, aura, dissolução, escudo, feixe e onda de choque** → [receitas de efeitos](patterns.md) e ch03.
- **Artefatos, brilho e cor** → [diagnóstico](references/rendering-artifacts.md) e ch02.
- **Billboard, câmera e eixos** → ch01 e ch03.
- **Custo, desempenho e regressão** → [validação](validation/visual-quality.md) e ch04.
- **Exportação, importação e tempo** → [paridade](references/glsl-gdshader-parity.md) e [verificador local](scripts/check-shaders.js).
- **Iluminação e materiais** → ch02. **Pós-processamento e portais** → ch04.
- **Revisão rápida** → [decisões](cheatsheet.md), [glossário](glossary.md) e [mapa de exemplos do pacote](references/assets.md).

## Uso com o projeto

Se houver referência de vídeo, use `vfx-reverse-engineering` quando disponível para separar silhueta, ritmo e camadas. Para o piloto de impacto, siga [validar-impacto-3d](../validar-impacto-3d/SKILL.md) se for preciso comprovar disparos no Godot. Não extrapole esse resultado para os demais presets.

A técnica de origem está nos capítulos. Receitas, correções de portabilidade, limites, programas e critérios de teste são adaptações locais. [Proveniência](provenance.json) identifica o PDF. A skill funciona sem o livro instalado. Os exemplos de código aqui são recortes técnicos curtos ou reconstruções. Não há dependência das cenas e texturas do pacote.
