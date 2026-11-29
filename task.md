---
workstream_id: marco-projetil
active_lote: null
terminal_state: completed
from_agent: compact
to_agent: coordinator
updated_at: 2026-11-29
claim_policy: offer_not_claim
last_commit: 349d2ad
---

# Bastão da Sessão (`task.md` — Breakpoint 4)

<handoff_baton workstream="marco-projetil" active_lote="null" terminal_state="completed" target_agent="coordinator">
Marco 3 (Fluxo de projétil 3D) concluído e commitado em `349d2ad` com portão completo verde (`115/115` desktop + `2/2` web). Coleta do Marco 2 (`docs/piloto-impacto.md`) segue pendente.
</handoff_baton>

## 1. Estado terminal

- [x] **Marco 3 — Fluxo de projétil 3D (`349d2ad`) `[measured]`:** preset 96q, comparador duplo 12/8, travas em voo/disco, fix `SHADER_TRAIL` no Godot 4.7.2 Forward+, `RunMarcoProjetil.{gd,tscn}`, `115/115` + `2/2` — [sessão](.ai/sessions/2026-11-29-01-compact-marco-projetil.md).
- [ ] **Pendência anterior:** coleta com artistas do Marco 2 (`docs/piloto-impacto.md`, referência `bfd7b64`).

## 2. Próximos Passos & Instruções Condicionais

- **Usuário (2026-11-18):** *"Para subir o neon pro high, em tarefas em c e shaders."*
- Aguardando definição do próximo marco pelo usuário.

<verbatim_residue>
- `349d2ad feat(vfx): add 3d projectile milestone workflow`
- `cmake --workflow --preset desktop` | `cmake --workflow --preset web`
- `python tools/check_rules.py` | `python tests/test_git_check.py` | `git diff --check`
</verbatim_residue>
