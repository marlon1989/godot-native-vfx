---
abstract: "S3: rastros de VFX_Sparks01/02 cobertos por teste estrutural; a pre-condicao do oraculo estatistico Godot falhou."
summary: "48 seeds Godot 4.7.2 por camada, q25/33/45: SE da area 8-13%, Sparks02 q25 com 15/48 mascaras vazias. Usuario aprovou trocar por teste deterministico metamorfologico. Mutantes align_y e curva Y morrem; checker APPROVE na rodada 2."
keep_tokens: "S3, VFX_Sparks, 48 seeds, 15/48, test_sparks_streaks, RunSparks, medir_sparks, checker rodada 2"
---

# Sessao 2026-11-10-05: lote S3, rastros de Sparks

## Contrato e revisao

- `rota: oraculo`. Maker principal: Codex na raiz (modelo/esforco nao expostos nesta sessao); tentativa de subagente `gpt-6-astra high` esgotou o limite de uso. Checker: `gpt-6.1-sol high`, rodada 1 BLOCK documental, rodada 2 APPROVE.
- Contrato inicial aprovado: Godot 4.7.2, VFX_Sparks01/02 isoladas, q25/33/45, 48 seeds `100000k+7`, luma >= fundo+60, comparar area e sigma x/y com razao 0,85-1,15 e SE relativo Godot <= 5%.
- A pre-condicao falhou na propria referencia. O usuario aprovou explicitamente o contrato substituto: teste estrutural deterministico, com as capturas Godot apenas para diagnostico. Nenhum `sparks.json` foi gerado.

## Medicao Godot e limite

- 96 execucoes de 47 quadros, resolucao 640x360 e fps 60; capturas fora do repo em `%LOCALAPPDATA%/Temp/godot-vfx-s3-20261110`.
- SE relativo da area: Sparks01 q25/33/45 = 10,18%/10,01%/8,23%; Sparks02 = 12,94%/8,00%/11,83%. Em Sparks02 q25, 15/48 mascaras vazias. `python tools/godot_ref/medir_sparks.py <raiz>` reproduz o relatorio sem gravar baseline.
- Duas capturas originais da seed 100007 coincidiram byte a byte em q25/33/45. Na auditoria, quatro repeticoes em copia limpa recem-importada coincidiram entre si, mas Sparks01 q45 teve area 301 px contra 332 px no preparo original. A repetibilidade entre preparos nao foi estabelecida.

## Teste e vermelho

- `tests/test_sparks_streaks.c` isola cada camada, usa seed 100007 e q25/33/45. Compara a imagem base com camada vazia, `align_y=false` e curva Y plana em 1. Conta pixels com soma da diferenca RGB >= 16 e exige pelo menos um em cada contraste; uma nova carga base deve repetir bit a bit.
- [measured, teste isolado] Mutante em `src/vfx_3d.c` ignorando `align_y`: `FAIL ... desligar align_y altera 0 pixels` nas duas camadas, exit 1, com o teste final. Mutante em `src/vfx_particles3d.c` fixando `cy=1`: `FAIL ... achatar escala Y altera 0 pixels` nas duas camadas, exit 1. Ambos revertidos; `git diff --quiet -- src/vfx_3d.c src/vfx_particles3d.c` exit 0.
- [measured, antes da revisao documental] Versao normal isolada: diferencas fortes em Sparks01, 48845/14356/34467 pixels (vazia/sem alinhamento/Y plana); Sparks02, 12535/3671/8105. Exit 0.

## Auditoria e portao

- Checker rodada 1 BLOCK: faltavam `--headless --import` e criacao previa das pastas no roteiro; o texto inferia estabilidade entre preparos sem evidencia; comentario do teste dizia seed importada em vez de 100007. Os tres pontos foram corrigidos. Rodada 2 APPROVE.
- [measured, antes das correcoes textuais do checker] `cmake --workflow --preset desktop`: 81/81; `cmake --workflow --preset web`: 1/1; `python tools/check_rules.py`: 0 violacoes, 0 excecoes. O portao final deve ser executado depois deste registro e das correcoes textuais, antes do commit.

## Alcance

- O teste detecta ausencia de rastros e perda de alinhamento/alongamento nas duas camadas. Nao estabelece paridade visual quantitativa com o Godot; esse oraculo continuou sem pre-condicao estatistica valida.
- Pendentes em outros lotes: Projectile sem referencia Godot, trail3d sem linearizacao, contraste das barras particles3d/trail3d no web, e ampliacoes de regex somente se os gatilhos ocorrerem.
