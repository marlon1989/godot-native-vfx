---
date: 2026-11-18
route: memoria
role: memory_compactor
consolidated_by: agent
from_agent: compact (Codex)
workstream_id: paridade-trail3d-priority-v020
terminal_state: completed
last_commit: a232bc5
abstract: "Lote 4 fechado em a232bc5 com trail3d e particles3d na mesma fila de desenho por priority."
summary: "No oráculo dos projéteis compostos com 24 seeds, os resultados passaram de 46 aprovados e 13 falhas para 51 aprovados e 8 falhas, com 13 não mensuráveis em ambas as aferições. Mutante de priority falhou com exit 1 e a restauração passou com exit 0. Desktop 94/94, web 2/2, checker APPROVE."
keep_tokens: ["fa151a0", "a232bc5", "trail3d", "particles3d", "priority", "render_priority", "key_of", "order_of", "test_prioridade_mista", "RunProjFly.gd"]
redaction_gate: clean [measured]
---

# Compact — Lote 4 de ordem de desenho em trail3d

## Proveniência

[measured, git] Checkout inicialmente limpo em `master`, com HEAD `a232bc5` sobre `fa151a0` (`fix(vfx_3d): ordenar trail3d junto com particles3d por priority (Lote 4)`). `git show --shortstat` registrou `10 files changed, 148 insertions(+), 39 deletions(-)`. Os valores por arquivo vêm de `git show --numstat`.

| Arquivo | Inserções | Exclusões |
| --- | ---: | ---: |
| `.ai/tasks/lote-4-trail3d-priority-draw-order.md` | 38 | 0 |
| `.ai/tasks/medicao-projeteis-compostos-24seeds.md` | 27 | 0 |
| `src/vfx.h` | 1 | 0 |
| `src/vfx_3d.c` | 19 | 31 |
| `src/vfx_json3d.c` | 1 | 1 |
| `tests/test_draw3d.c` | 35 | 1 |
| `tests/test_godot_arquivos.js` | 6 | 1 |
| `tests/test_godot_import.js` | 14 | 0 |
| `tests/test_vfx_json3d.c` | 5 | 5 |
| `web/godot_import.js` | 2 | 0 |

## Diagnóstico e correção

[measured, fornecido] Em `vfx_Projectile01.tscn` e `vfx_Projectile02.tscn`, `TrailBright` e `TrailDark` têm `render_priority=0` e ficam atrás de `CapsuleDark(1)`, `BeamInside(1)`, `CapsuleBright(2)` e `CapsuleSmall(3)`. Na base `fa151a0`, `vfx_3d.c` chamava `draw_trails` após todas as `particles3d`. Com `BLEND_ALPHA`, as trilhas apagavam parte da cabeça HDR antes de `vfx_glow_apply`.

[measured, fornecido] `camadaTrilha` em `web/godot_import.js` importa `priority` de `material_override` ou `draw_pass_1.material`, com padrão `0`. `VfxTrail3d` em `src/vfx.h` recebeu `int priority`, com `sizeof(VfxEffect) = 216880` B preservado. `parse_trail3d` em `src/vfx_json3d.c` (498 linhas) aceita `"priority"` em `[-128, 127]`. `src/vfx_3d.c` (394 linhas) unifica `key_of` e `order_of` para `particles3d` e `trail3d` pela chave `(priority, dist2, layer)` e remove `has_trail` e `draw_trails`. [Especificação do Lote 4](../tasks/lote-4-trail3d-priority-draw-order.md)

## RED e prova de mutante

[measured, fornecido] O RED falhou no importador com `priority` indefinida, no parser com `-2` perdido e `300` aceito, e na GPU em `test_prioridade_mista`. O mutante isolado que zerava a prioridade de `trail3d` em `key_of` falhou em `test_draw3d.exe` (`exit 1`). Após restaurar o arquivo e aplicar `touch`, o teste passou (`exit 0`).

## Oráculo de 24 seeds

[measured, fornecido] Godot `4.7.2-stable`, `RunProjFly.gd`, `640×360`, seeds `100007..2400007`. Na base `fa151a0`, o oráculo marcou `aprovado=46, falha=13, nao_mensuravel=13`. Após o Lote 4, marcou `aprovado=51, falha=8, nao_mensuravel=13`. [Protocolo de medição](../tasks/medicao-projeteis-compostos-24seeds.md)

| Recorte | `b15` antes → depois | `rgb20 d` antes → depois |
| --- | --- | --- |
| `vfx_Projectile01 q25` | `0.875 → 0.990` | `(6.94, 5.49, 1.24) → (0.08, 0.62, 0.50)` |
| `vfx_Projectile01 q45` | `0.831 → 0.966` | `(15.91, 13.55, 5.06) → (0.06, 1.20, 0.54)` |
| `vfx_Projectile02 q25` | `0.849 → 1.106` (aprovado) | Pós-Lote 4 `(1.36, 6.17, 6.52)` |
| `vfx_Projectile02 q45` | `0.822 → 1.018` (aprovado) | `(7.63, 9.04, 9.02) → (0.50, 4.81, 5.66)` (aprovado) |

Os canais G e B de `vfx_Projectile02 q25 rgb20` ainda ficaram acima do limite de 6. Os residuais esperados de `Muzzle` e do limiar `d5` foram `vfx_Projectile01 q3 b60=1.209, flux_b=1.216`, `q35 d5=0.188`, `vfx_Projectile02 q15 d5=1.169, flux_d=1.185` e `q35 d5=0.525, flux_d=0.821`.

## Portões finais

[measured, fornecido] Resultados sobre a edição do Lote 4.

| Comando ou revisão | Resultado |
| --- | --- |
| `cmake --workflow --preset desktop` | `94/94` (`152.20s`) |
| `cmake --workflow --preset web` | `2/2` (`1.44s`) |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas` |
| `python tests/test_git_check.py` | `2/2 OK` (`0.336s`) |
| `node tools/regen_fixtures.js` | `0 de 9 fixtures diferem` |
| `@checker` GPT-6.2 Astra (`xhigh`) | `APPROVE` |

## Handoff

Workstream `paridade-trail3d-priority-v020` encerrado em 2026-11-18 com `active_lote: null`, `terminal_state: completed` e `last_commit: a232bc5`.

<verbatim_residue>
- `fa151a0`
- `a232bc5`
- `test_draw3d.exe`
- `cmake --workflow --preset desktop && cmake --workflow --preset web`
- `python tools/check_rules.py` e `python tests/test_git_check.py`
- `node tools/regen_fixtures.js`
</verbatim_residue>
