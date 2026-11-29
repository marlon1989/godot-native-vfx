---
type: Session
title: Compact do primeiro marco de impacto
consolidated_by: agent
route: memory_compactor
date: 2026-11-27
commits: [bfd7b64]
workstream_id: marco-impacto
terminal_state: completed
abstract: "Primeiro marco de impacto (bfd7b64): preset, variantes, comparação e ZIP para Godot. Portão 114/114 desktop e 2/2 web."
summary: "O fluxo aprovado de impacto 3D foi entregue do preset à instanciação em Godot 4.7.2. Inclui variantes com gravação exclusiva, comparação de até três tiras e ZIP com cena e assets. Evidência reportada: desktop 114/114, web 2/2, check_rules 0, test_git_check 2/2, diff limpo e validação no navegador e no Godot. A cronometragem automatizada mede o fluxo técnico. A produtividade artística segue sem avaliação."
keep_tokens: [bfd7b64, marco_impacto.js, RunMarcoImpacto.tscn, "If-None-Match", "res://"]
---

# Primeiro marco de impacto

## Plano aprovado

- Percorrer o fluxo de criação de um impacto 3D no editor web, salvar variantes e compará-las sob as mesmas condições.
- Exportar a variante escolhida com seus recursos para uma pasta do jogo e validar a instanciação em uma cena hospedeira no Godot 4.7.2.
- Cronometrar o percurso automatizado como medição técnica. A produtividade de artistas exige avaliação com artistas.

## Entrega (`bfd7b64`)

- Preset linear de 60 quadros com clarão e faíscas. As variantes são salvas por criação exclusiva com `If-None-Match: *` e o servidor responde `412` em caso de colisão de nome.
- Comparador de até três tiras de 12 amostras, com duração, câmera e seed em comum e indicação de captura desatualizada.
- Exportação para jogo em ZIP com `.tscn` e assets resolvidos sob o destino `res://` informado. Câmera, ambiente e chão ficam a cargo do jogo. `RunMarcoImpacto.tscn` exercita a instanciação e a liberação do impacto em uma cena com câmera e ambiente próprios.

## Verificação reportada

| Verificação | Resultado |
|---|---|
| CMake desktop | 114/114 |
| CMake web | 2/2 |
| `check_rules` | 0 violações |
| `test_git_check` | 2/2 |
| `git diff --check` | Limpo |
| Navegador | Fluxo de impacto validado |
| Godot 4.7.2 | Integração na cena hospedeira validada |

A evidência acima foi reportada no fechamento da implementação. A cronometragem automatizada se limita ao fluxo técnico. A produtividade de artistas segue sem avaliação.

<verbatim_residue>
- `bfd7b64 feat(vfx): add impact milestone workflow`
- `cmake --workflow --preset desktop` | `cmake --workflow --preset web`
- `python tools/check_rules.py` | `python tests/test_git_check.py` | `git diff --check`
</verbatim_residue>
