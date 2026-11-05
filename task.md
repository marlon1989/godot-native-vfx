---
workstream_id: fase-6-demo-godot-3d
terminal_state: completed
from_agent: claude-opus-5-5
updated_at: 2026-11-04
consolidated_by: agent (claude-haiku-5-5, /compact)
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-6-demo-godot-3d" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): bastão da workstream `fase-6-demo-godot-3d`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- `completed`. Fase 6 (6A–6G), 6H, LOW A–D e T1–T4 entregues; detalhes em `.ai/sessions/2026-11-04-03-testes-e-roteamento.md` e `.ai/concepts/historico-e-decisoes.md`.
- Teste de deriva D1–D4 entregue em `6dc013c`; detalhes em `.ai/sessions/2026-11-04-04-exports-e-glob.md`.
- Espelho do shell, `git diff --check` e cópia web por glob (E1–E4) entregues em `414424e`.
- [measured] Portão: desktop 63/63, web exit 0 após `414424e`; `check_rules` 0 violações.
- Passos R1–R3 e V1 concluídos com sucesso; portão 100% verde nos workflows desktop e web.

## 2. Trabalho In-Flight & Métricas
- Nada em andamento. Memória enxugada (esta sessão): histórico e decisões movidos para o L2 (commit de memória logo após `414424e`).

## 3. Próximos Passos & Instruções Condicionais
Nenhuma instrução condicional ditada pelo usuário.
- [ ] Faíscas 3D finas demais (Godot: traços grossos): explica o q25 do AoE01 e o AoE02 amarelo.
- [ ] Projectile sem referência do Godot (falta driver que dispare contra a parede); trail3d sem linearização.
- [ ] Importador não segue `instance=` (medições colam câmera e glow da cena à mão).
- [ ] Conferir a barra da timeline cortada em `end`.
- [ ] LOWs: rastro do projétil corta em seco no quadro 90; shader de usuário sem `×8` sai escuro; erro de shader interno preso em `vfx_last_error`; protótipo duplicado em `src/vfx_shader.h`; `test_hdr_dissolve.c` sem checar `img.data`.
- [ ] Decidir se `start + life > 1e6` vira regra do parser.
- [ ] shortcut: `novo()`/`importarGodot()`/`irPara` não incrementam `geracao` (app.js).
- [ ] Remoto: configurar e enviar quando o usuário indicar o destino.
- [ ] Licença dos assets GAP_VFX_BeginnerCourse e GPUTrail não verificada.

## 4. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`.
- **Preview web:** `.claude/launch.json`, configuração `vfx-web`.
- **Testes de GPU:** `vfx_seek(0)` depois do load (`.ai/gotchas/load-json-mantem-frame.md`). **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- COMMIT: 2243fb5 (T1–T4), 81730d0 (check_rules), 39bcb42 (split de testes), 0164ac0 (roteamento), 6dc013c (exports e glob), 414424e (E1–E4)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT (após 414424e, medido): 100% tests passed out of 63; desktop exit 0; web exit 0
- RESULT (R1–R3 e V1): concluídos com sucesso; portão 100% verde.
</verbatim_residue>
