---
workstream_id: paridade-impactos-3d
active_lote: null
terminal_state: in_progress
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-12
claim_policy: claim
last_commit: e96962c
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="paridade-impactos-3d" active_lote="null" terminal_state="in_progress" target_agent="coordinator">
Lote 1 (Diagnóstico e Oráculo Tardio dos Impactos em 144 seeds) concluído e auditado:
Fixture projectile_impact_late.json e diagnóstico projectile_impact_late_diagnostic.md gerados.
Todas as 6 medições do Godot 4.7.2 em q20, q25 e q30 cumpriram SE <= 2.89% (teto 5%) e 0/144 máscaras vazias.
Dois mutantes mortos e comprovados. Portões desktop 86/86, web 1/1, check_rules 0 violações e git_check OK.
</handoff_baton>

## 1. Estado da Workstream Paridade dos Impactos 3D

- [x] [measured] **Lote 1: Diagnóstico e Oráculo Tardio 144 seeds**:
  - Triagem dos nós: isolados os 4 nós ativos no envelope tardio (`ImpactParticlesBright` e `Fire` no 01; `ImpactParticlesBright1` e `ImpactParticlesBright2` no 02; demais 13 nós extintos em q20+).
  - Fixture `projectile_impact_late.json`: 144 seeds ($100000k+7$), 6 medições em q20, q25 e q30 com $SE \le 2.89\%$ e 0 vazias.
  - Testes: 11 testes em `tests/test_projectile_impact_late.py`, mutantes de limiar e semente mortos.
  - Portão: desktop 86/86, web 1/1, check_rules 0 violações. Detalhes em `.ai/sessions/2026-11-12-03-lote-impactos-oraculo-tardio-144.md`.

## 2. Próximos Alvos

1. **Lote 2: Runtime C99 e Comparador Estrito para Envelope Tardio dos Impactos**:
   - Implementar medidor runtime C99 ou estender `medir_projectile_runtime.c` para q20, q25, q30.
   - Criar comparador estrito (razão em [0.85, 1.15]) validando o runtime contra `projectile_impact_late.json`.
2. **Lote 3: Calibração de física / colisão de partículas e prova de mutante morto**.

## 3. Portão e Regras

- Portão: `ctest --test-dir build/desktop --output-on-failure`, `ctest --test-dir build/web --output-on-failure` e `python tools/check_rules.py`.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocações dinâmicas no frame loop.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1`.

## 4. Verbatim Residue

<verbatim_residue>
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `python tests/test_projectile_impact_late.py`
- `tests/fixtures/godot_ref/projectile_impact_late.json`
- `tests/fixtures/godot_ref/projectile_impact_late_diagnostic.md`
- `94e6d89`
</verbatim_residue>
