# Validação de shader, imagem e desempenho

Rode os comandos na raiz. Escolha o conjunto de acordo com os arquivos alterados. Não altere presets do usuário para registrar medições. Use cópias temporárias e identifique a versão da build usada.

## 1. Interfaces e compilação

```powershell
node .agents/skills/godot-vfx-shaders/scripts/check-shaders.js --compile
node --test tests/test_godot_shaders.js tests/test_godot_export.js tests/test_previa.js
```

O [verificador](../scripts/check-shaders.js) usa Node e os dois registros `PORTADOS` reais. Sem `--compile`, verifica assinaturas, classificação e modos. Com a opção, exige `glslangValidator` no PATH e testa todos os `shaders/*.fs` com os cabeçalhos extraídos de `vfx_shader_build`. As expressões regulares atendem às declarações simples do repositório. Adapte o leitor se mudar a sintaxe. Nomes `godot_*.fs` são tratados como famílias portadas. O teste de interface não desenha na GPU, não compara o corpo das fórmulas e não valida valores padrão. Confira a serialização no teste de exportação. Para trilhas, inclua `tests/test_godot_export_trail.js`.

Depois de mudanças no C, nos arquivos empacotados ou no caminho de renderização, atualize as builds conforme o [README](../../../../README.md). Confirme as dependências locais de CMake, desktop, Emscripten, Python e Playwright com Chromium.

```powershell
cmake --workflow --preset desktop
cmake --workflow --preset web
python tools/build_demo.py
python tools/check_presets.py --all
```

O último comando usa o parser desktop para os JSON selecionados e testa no navegador a interseção com o índice da demo. `teste.json` é uma fixture local omitida da demo. O [validador](../../../../tools/check_presets.py) seleciona o maior contraste entre frames amostrados, guarda PNG em `build/presets` e verifica a presença de cena empacotada nos lineares. O mínimo de contraste atual é 2%. A ferramenta usa renderização de software e não mede a GPU do usuário. Confira se o arquivo esperado foi realmente listado e abra as imagens. Para limitar o teste, passe os nomes dos presets no lugar de `--all`.

## 2. Comparação visual

1. Guarde a referência antes de alterar a implementação. Registre id, JSON, seed, frame, duração, câmera, fundo, resolução interna e de saída, DPR, glow e modo de exportação. Confira se há avisos de degradação.
2. Capture nascimento, pico e cauda. Em loop acrescente último e primeiro quadro. Em animação temporal repita o disparo e faça pausa e busca. Veja a sequência também em movimento.
3. Compare 640 × 360 com a referência nessa dimensão, depois 1280 × 720 e 1920 × 1080. Na Web, compare 720p com SSAA 2×2 ao mesmo tamanho de saída. O SSAA usa 2560 × 1440 internamente. Tiras e comparações fixas de 360p não demonstram a qualidade da prévia maior.
4. Inspecione em escala 1:1 e amplie recortes sem suavização só para contar pixels. Examine contorno, canto do quad, saturação RGB, vazamento de alpha e mudanças de raio. Separe brilho central e halo. Em partículas estocásticas compare distribuição e envelope temporal se não houver correspondência partícula a partícula.
5. Abra a exportação em um projeto descartável no Godot Forward+ de referência. Veja logs de compilação e recursos ausentes. Alinhe chão, câmera e ambiente para `paraJogo`. Compare quadros equivalentes e diferenças observáveis. Para Impacto Brilho 3D use [o piloto](../../../../docs/piloto-impacto.md) e a [skill de validação](../../validar-impacto-3d/SKILL.md). Para qualquer outro preset registre a evidência própria.
6. Em uma alteração global, faça inventário dos JSON e marque para cada um parser, prévia e Godot como verificado, falhou, pendente ou fora do suporte. Nunca generalize uma captura do piloto para o conjunto.

## 3. Custo

Meça no hardware alvo com a mesma cena e tamanho. Aqueça antes da coleta, repita o mesmo intervalo de animação, registre mediana e p95 do tempo por frame e informe se a medição é de CPU, GPU ou total. Compare primeiro uma partícula e depois o pico de sobreposição. Dobre a dimensão de cada lado para testar sensibilidade ao preenchimento. Quatro vezes a área de pixels não implica quatro vezes o tempo total. Avalie textura amostrada, número de passagens, overdraw e memória de alvos HDR. Reporte custo e variação sem inventar uma meta universal.

## 4. Evidências mínimas

| Preset e frame | Alvo e resolução | Controle | Mudança | Evidência e conclusão |
|---|---|---|---|---|
| Impacto, pico | Web e Godot em 360p | Glow desligado | Níveis originais | Registrar borda do anel e halo |
| Escudo, órbita | Web, desktop e Godot | Somente brasão | Pulso ativo | Conferir alinhamento e espessura |
| Cura, fim → início | Mesma câmera | Halo isolado | Todas as camadas | Conferir continuidade e saturação |

Esta tabela é um plano. Preencha os resultados somente após observar os quadros.
