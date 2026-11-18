---
date: 2026-11-18
route: memoria
role: memory_compactor
consolidated_by: agent
model: gemini-4-hydrogen (high)
from_agent: compact (Antigravity)
workstream_id: auditoria-oraculo-demo-v020
terminal_state: completed
last_commit: c9a8e69
abstract: "Auditorias 24 seeds de VFX_Sparks (47/1 FALHA de borda) e AoE01 (33/33 aprovadas), triagem Impact/Muzzle e 2 gotchas de seed registrados."
summary: "VFX_Sparks ALL teve 0 falhas em 24 seeds; AoE01 ALL fechou 33/33 (0 falhas); triagem de Projectile02_Impact isolou colisao de seed identica em RunProjectile.gd (RunProj2Seed b15 0.880..0.969). Registrados 2 gotchas de seed e plano de fatiamento 500L."
keep_tokens: ["940b5f3", "895e7d2", "cab4199", "c9a8e69", "VFX_Sparks", "AoE01", "vfx_Projectile02_Impact", "RunSparksAll.gd", "RunRef.gd", "RunProjectile.gd", "seed-identica-irmao-godot-oraculo", "ablacao-remover-layers-desloca-seed"]
redaction_gate: clean [measured]
---

# Compact — Auditoria Oráculo (`VFX_Sparks`, `AoE01`, `Impact`/`Muzzle`) e Gotchas

## Proveniência

[measured, git] Ciclo executado sobre `940b5f3` em `master`, gerando três commits documentais sem alterações em `src/`, `web/` ou `tests/` (`test_git_check.py`: `2/2 OK` após `c9a8e69`):

| Commit | Conteúdo | Diff |
| --- | --- | --- |
| `895e7d2` | Spec 24 seeds `VFX_Sparks` ([spec](../tasks/medicao-vfx-sparks-24seeds.md)) | `1 file, +24` |
| `cab4199` | Spec 24 seeds `AoE01` ([spec](../tasks/medicao-aoe01-24seeds.md)) | `1 file, +23` |
| `c9a8e69` | Gotchas de seed + triagem `Impact`/`Muzzle` + `.ai/index.md` | `4 files, +44` |

## Auditorias 24 Seeds (`100007..2400007`) contra Godot `4.7.2-stable`

- **`VFX_Sparks` (`RunSparksAll.gd`, `q0, q3, q15, q30, q36, q40`):** `aprovado=47, falha=1, nao_mensuravel=24` (`b60`/`b15` esparsos com `SE > 5%`). `ALL` (`640×360`) e `VFX_Sparks01` (`y>=195`) fecharam com **`0` falhas** (`ALL flux_b 0.959..1.056`, `SE <= 3.55%`; `b15 q30..q40 0.945..0.951`; `rgb20 d <= 4.00`, chegando a `0.38..0.58` em `q30..q40`). Única falha: `VFX_Sparks02 (y<195) q15 rgb20 d=(3.23, 7.18, 7.83)`, por corte na fronteira `y=180..195` (`y<180` fecha em `d=(0.80, 0.43, 0.02)`). Não exigiu Lote 5.
- **`AoE01 ALL` (`RunRef.gd`, `q15, q25, q30, q35, q45, q55, q70, q90`):** **`aprovado=33, falha=0, nao_mensuravel=15`** (`exit 0`). Todas as razões mensuráveis ficaram em **`0.938..1.097`** (`q35`: `b15=1.016`, `b60=1.033`, `flux_b=1.032`, `SE <= 2.31%`), com `rgb20 d <= 4.03` (`q90 d=(0.06, 0.34, 0.28)`). Não exigiu Lote 5.

## Triagem `Impact`/`Muzzle`, Gotchas e Reflexão

- **Triagem `3` seeds (`q2..q45`, `RunProjectile.gd`):** `vfx_Projectile01_Impact` (`b15 0.891..1.071`, `rgb20 d<=3.7`), `vfx_Projectile01_Muzzle` (`b15 0.915..1.115`, `d5 q18=0.979`) e `vfx_Projectile02_Muzzle` (`b15 0.956..1.038`, `d5 q18=0.994`). Em `vfx_Projectile02_Impact`, o falso alarme (`q2 b60=5.171`, `d=(0.8,8.0,22.0)`, `q18 b15=2.009`, `d=(79.4,1.8,0.0)`) veio de `RunProjectile.gd` dar a mesma `seed` a irmãos idênticos (`ImpactParticlesBright1/2`); com `seed + idx * 1009` por filho, convergiu para `b15 0.880..0.969`, `fb 0.943..1.000` e `q2..q10 d<=2.7` ([triagem](../tasks/triagem-projectile-impact-muzzle.md)).
- **Armadilhas registradas:** [seed-identica-irmao-godot-oraculo.md](../gotchas/seed-identica-irmao-godot-oraculo.md) e [ablacao-remover-layers-desloca-seed.md](../gotchas/ablacao-remover-layers-desloca-seed.md).
- **Pressão do teto de `500L` (Reflexão Lotes 1–4):** `src/vfx_json3d.c` (`498L`), `tests/test_vfx_json3d.c` (`500L`) e `web/godot_import.js` (`494L`) operam no limite; fatiar `trail3d` para `vfx_json_trail.c` / `test_vfx_json_trail.c` apenas se um próximo lote tocar `trail3d`.

## Handoff

Workstream `auditoria-oraculo-demo-v020` encerrado em 2026-11-18 com `active_lote: null`, `terminal_state: completed` e `last_commit: c9a8e69`.

<verbatim_residue>
- `a232bc5`
- `c9a8e69`
- `python tests/test_git_check.py`
</verbatim_residue>
