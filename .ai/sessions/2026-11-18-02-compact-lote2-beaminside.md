---
date: 2026-11-18
route: memoria
role: memory_compactor
consolidated_by: agent
model: gpt-6.2-sol (high)
from_agent: compact (Codex)
workstream_id: paridade-projectile-beaminside-v020
terminal_state: completed
last_commit: c5fbe1c
abstract: "Lote 2 fechado em c5fbe1c com gravidade zero em BeamInside sem process_material e acompanhamento do projétil confirmado contra Godot 4.7.2-stable."
summary: "AoE02 aprovado em 24 seeds antes do Lote 2. O importador zerou a gravidade de BeamInside sem process_material. Testes focados 28/28, mutante exit 1 e 0 de 9 fixtures divergentes. Portões 94/94 desktop e 2/2 web, checker APPROVE. A perda de use_hdr em trail3d ficou como candidato opcional."
keep_tokens: ["def7371", "c5fbe1c", "BeamInside", "ParticleProcessMaterial", "movimento(pm, r, hasPm)", "AoE02", "RunRef.gd", "RunProjFly.gd", "VFX_PARSE_CHECK", "trail3d", "TrailBright", "use_hdr", "color_ramp"]
redaction_gate: clean [measured]
---

# Compact — Lote 2 de paridade de BeamInside sem process_material

## Proveniência

[measured, git] Checkout inicialmente limpo em `master`, com HEAD `c5fbe1c` sobre `def7371`. `git show --numstat` registrou `web/godot_import.js` (+3/-3), `tests/test_godot_import.js` (+13/-1), `tests/test_godot_arquivos.js` (+7) e `.ai/tasks/lote-2-beaminside-sem-process-material.md` (+31). As medições de paridade, testes e revisão foram fornecidas pelo usuário.

## Aferição em def7371

[measured, fornecido] `AoE02` aprovado contra Godot `4.7.2-stable` com `RunRef.gd`, em `640x360`, de `q40` a `q90`, em 24 seeds (`100007..2400007`). Nenhum defeito aberto em `AoE02`.

| Recorte | Resultado na janela |
| --- | --- |
| `AoE02 / ALL` | `b15 0.963..1.055`, `b60 0.904..1.018`, `flux_b 0.984..1.022`, `rgb20 d <= 1.89`, `SE <= 3.67%` |
| `AoE02 / Fire` | `0.938..1.008`, `SE <= 3.42%` |
| `AoE02 / Smoke` | `0.938..1.026` nas métricas mensuráveis com `SE <= 5%`, `flux_d 0.968..1.026` |

[measured, fornecido] `RunProjFly.gd` isolou dois defeitos nas cenas compostas `vfx_Projectile01.tscn` e `vfx_Projectile02.tscn`. `BeamInside` caía com gravidade `-9.8` quando `process_material` estava ausente. `trail3d` (`TrailBright`) perdia `use_hdr = true` de `color_ramp` com valores `(6,3,1)` e `(7,7,7)->(0.8,3.4,7)`.

## Lote 2 — Gravidade de BeamInside

[measured, fornecido] `movimento(pm, r, hasPm)` aplica `[0, 0, 0]` quando `!p.process_material` e mantém `[0, -9.8, 0]` com `ParticleProcessMaterial` vazio. `node --test tests/test_godot_import.js tests/test_godot_arquivos.js` com `VFX_PARSE_CHECK` passou `28/28` e `node tools/regen_fixtures.js` reportou `0 de 9 fixtures diferem`. O mutante com a correção revertida em `web/godot_import.js` falhou nas três novas asserções (`Mutant exit code: 1`). A especificação está em [lote-2-beaminside-sem-process-material.md](../tasks/lote-2-beaminside-sem-process-material.md).

## Aferição após a correção

[measured, fornecido] `p1_BeamInside` acompanhou o projétil no seed `100007` contra Godot `4.7.2-stable`.

| Quadro | `cy` do runtime | `cy` do Godot |
| --- | ---: | ---: |
| `q3` | `204.2` | `206.6` |
| `q25` | `164.4` | `167.2` |
| `q45` | `138.9` (antes `178.5`) | `141.9` |

[measured, fornecido] O `rgb20` de `vfx_Projectile01` caiu para `(0.41, 3.50, 5.12)` em `q25` e `(1.72, 1.45, 5.64)` em `q35`.

## Portões finais

[measured, fornecido]

| Comando ou revisão | Resultado |
| --- | --- |
| `cmake --workflow --preset desktop` | `100% tests passed out of 94` (`177.85s`) |
| `cmake --workflow --preset web` | `100% tests passed out of 2` (`1.56s`) |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas` |
| `python tests/test_git_check.py` | `Ran 2 tests in 0.480s`, `OK` |
| `@checker` GPT-6.2 Astra (`xhigh`, `-s read-only`) | `APPROVE` |

## Handoff

Workstream `paridade-projectile-beaminside-v020` encerrado em 2026-11-18 com `active_lote: null`, `terminal_state: completed` e `last_commit: c5fbe1c`.

Próximo candidato opcional — Lote B, preservar `use_hdr = true` no `color_ramp` de `trail3d` (`TrailBright`).

<verbatim_residue>
- `def7371`
- `c5fbe1c`
- `node --test tests/test_godot_import.js tests/test_godot_arquivos.js`
- `node tools/regen_fixtures.js`
- `cmake --workflow --preset desktop && cmake --workflow --preset web`
- `python tools/check_rules.py` e `python tests/test_git_check.py`
</verbatim_residue>
