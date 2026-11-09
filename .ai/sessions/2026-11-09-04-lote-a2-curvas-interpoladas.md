---
type: Session
title: "2026-11-09 — Lote A2: curvas e rampa 3D interpoladas"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote A2 em 4fee098: curvas e rampa 3D interpoladas com meio texel; GroundMarkBright ímpares 31–39 de 0,05 a 0,40 (q37 fora de 0,3); portão vermelho por baseline_srgb pendente."
summary: "look() em src/vfx_particles3d.c interpola escala, rampa e alfa entre as amostras vizinhas e aplica o meio texel da textura de 256 do Godot. Física, 2D, trails e gradient_color seguem na amostra mais próxima. MAD ímpares 31–39 contra o Godot: antes 3,65 a 0,15, depois 0,05 a 0,40. Testes RED antes da correção. Portão desktop 76/77: test_baseline6g falha, baseline_srgb não regravada e sem aprovação. Web não rodado."
keep_tokens: "4fee098, A2, look(), curve_lerp, meio texel, VFX_CURVE_SAMPLES 64, 256 amostras, MAD 0,40 q37, baseline6g, baseline_srgb, T-07, 76/77, check_rules 0 violações"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/concepts/historico-e-decisoes.md, .ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote A2: curvas e rampa interpoladas

## Mudança (`4fee098`)
- `src/vfx_particles3d.c`: `look()` lê curva e rampa por interpolação linear entre as amostras vizinhas (`curve_lerp`, `mix`). O índice fracionário vem de `(t · 256 − 0,5) / 255 · 63`, o meio texel da textura de 256 do Godot.
- [inferred] A origem do meio texel é a leitura de textura do Godot; a melhora medida é [measured], a explicação não foi confirmada no código do Godot.
- Física (`accelerate`, `damp`), partículas 2D, trails e `gradient_color` seguem na amostra mais próxima (`vfx_curve_index`). Pulados de propósito.
- Testes: `test_curvas_e_cor` (age 32 → escala 1,0 e alfa 0,5), novo `test_rampa_interpolada` (127,5/255), `test_nascimento3d` F1a recalculado para a interpolação. Os três estavam vermelhos antes da correção.

## Medição (GroundMarkBright, seed 1, MAD contra o Godot no mesmo quadro)
- [measured] Antes: q31 3,65; q32 0,11; q33 1,50; q34 0,43; q35 0,64; q36 0,63; q37 0,21; q38 0,08; q39 0,15.
- [measured] Depois: q31 0,08; q32 0,11; q33 0,05; q34 0,10; q35 0,10; q36 0,39; q37 0,40; q38 0,14; q39 0,12.
- Critério fixado antes: ímpares 31–39 ≤ 0,3. q37 falha. Sem o meio texel, q37 chegava a 0,29 e q31 a 0,81.
- [measured] Diagnóstico com 256 amostras (descartado, quebra 14 testes): todos os quadros ≤ 0,15. Sugere que as 64 amostras achatam o pico. Não commitado.

## Portão
- [measured] `ctest` desktop: 76/77. Só `baseline6g` falha (T-07: tamanho e bytes da tira diferentes da `baseline_srgb`).
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas.
- Web: não rodado.
- Regravar `baseline_srgb` precisa de aprovação do usuário. Não foi dada.

## Pendente
- Decidir: regravar a `baseline_srgb` com aprovação, ou reverter o A2.
- Se o A2 seguir: decidir o tamanho da tabela (64 ou mais amostras) para tirar o q37 do critério.
- Fidelidade, subitens b (cilindro 27–29), c (halo e lâminas) e d (cor do quadro 45).
