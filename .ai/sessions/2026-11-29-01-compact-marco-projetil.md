---
type: Session
session_id: 2026-11-29-01-compact-marco-projetil
title: Compact do Marco 3 — Fluxo de projétil 3D
date: 2026-11-29
route: memoria
role: memory_compactor
consolidated_by: agent
model: Gemini 4 Neon (Low)
from_agent: compact
workstream_id: marco-projetil
terminal_state: completed
last_commit: 349d2ad
commits: [349d2ad]
abstract: "Marco 3 (349d2ad): preset projétil 3D (96q), comparador duplo 12/8, travas em voo/disco, fix SHADER_TRAIL no Godot 4.7.2, RunMarcoProjetil.{gd,tscn} e portão 115/115 + 2/2."
summary: "Implementado e commitado em 349d2ad o Marco 3: botão Novo projétil 3D, preset linear 96q (clarão, núcleo local + rastro trail3d sob Mover a +6/s, impacto em x=4.8 em [48,96)), dois conjuntos de 3 tiras (impacto 12 / projétil 8), arquivo ativo e guardas pós-await. No Godot 4.7.2 Forward+, SHADER_TRAIL sem particle_trails/COLOR + billboard:true tornou o rastro visível em RunMarcoProjetil. Portão verde: desktop 115/115 (63.17s), web 2/2 (3.87s), check_rules 0, test_git_check 2/2."
keep_tokens: [349d2ad, web/marco_comparacao.js, web/marco_impacto.js, web/godot_export_shader.js, tools/godot_ref/RunMarcoProjetil.gd, tests/test_marco_projetil.js]
cites: [decisions/0007-exportador-godot-nativo-v2.md, gotchas/exportador-godot-invariantes-motor-real.md]
redaction_gate: clean [measured]
---

# Compact do Marco 3 — Fluxo de projétil 3D (`349d2ad`)

## 1. Entrega (`349d2ad`)

- **Preset e UI (`web/shell.html`, `web/marco_impacto.js`):** botão `Novo projétil 3D` (`#novoProjetil`) ao lado de `Novo impacto 3D`, indicador `#arquivoAtivoImpacto`, e `presetProjetil(id)` (`96` quadros a `60 Hz`, `color_space: "linear"`, `seed: 17`, câmera `[2.4, 2.6, 8]` → `[2.4, 0, 0]`, FOV `50°`, `motion.velocity: [6, 0, 0]`, clarão `[0, 12)` `Texture04.png`, núcleo `[0, 48)` `local_coords: true` sob `Mover`, rastro `trail3d` `[0, 48)` `length: 18` `billboard: true` `Beam01.png` com rampa até alpha `0`, impacto `[48, 96)` fixo em `[4.8, 0, 0]` `one_shot: true`).
- **Comparador duplo e travas (`web/marco_comparacao.js`, `web/abertura.js`, `web/app.js`, `web/fila.js`):** conjuntos separados de 3 tiras preservados ao alternar (`impacto` passo `12` / `projetil` passo `8`: `0..88`), exigindo duração/câmera/seed compatíveis; bloqueio de ações desde o início de `abrir()`, `novo()`, `aplicarTroca()`, durante `vivasEmVoo`, `salvandoEmVoo` e `gravacaoFalhou`; `salvar()` só atualiza `salvo` após `PUT` OK; confirmação contra `/vfx/<ARQUIVO>` em disco e guardas `geracao`/`documento`/`ARQUIVO`/`textoConfirmado`/`capturaPedidoPorSlot` pós-`await`, com `navegacao` separado para não cancelar recargas SSE (`tests/test_low_c.js`).
- **Godot 4.7.2 Forward+ (`web/godot_export_shader.js`, `tools/godot_ref/RunMarcoProjetil.{gd,tscn}`):** cena dedicada `60 Hz` instanciando nos quadros `4` e `112`, removendo após `96` quadros (inclusive modo interativo) e validando câmera/ambiente/`Impacto` em `x=4.8`. Corrigido `SHADER_TRAIL` (removidos `particle_trails` e `COLOR`, atualizados ADR `0007`, gotcha e `tests/test_godot_export_trail.js`) após diagnóstico real em Vulkan Forward+ AMD Radeon.

## 2. Verificação `[measured]`

- **Testes novos:** `tests/test_marco_projetil.js` (`17/17` no fechamento, após fase Red via Codex `gpt-6.2-sol high` antes da cota OpenAI expirar).
- **Auditoria `@checker`:** 1 turno Read-Only (`research` Pro) apontou 5 achados (`test_low_c.js` SSE, contrato `SHADER_TRAIL` vs ADR `0007`, guarda pós-`await` de edição/remoção, remoção no modo interativo em `RunMarcoProjetil.gd` e bloqueio/rollback em `app.js`/`fila.js`); todos corrigidos antes do portão final.
- **Navegador + Godot 4.7.2 Forward+:** fluxo completo em servidor isolado (`proj_v1`/`proj_v2`, download real `proj_v2.zip` `849.326` bytes via Playwright Chromium para `res://vfx/armas/projeteis/`, 0 erros no Godot e 7 capturas inspecionadas antes do ajuste final de guardas JS/GDScript).
- **Portão final após última edição (`exit 0`):** `cmake --workflow --preset desktop` (`115/115` em `63.17s`), `cmake --workflow --preset web` (`2/2` em `3.87s`), `python tools/check_rules.py` (`0 violações, 0 exceções usadas`), `python tests/test_git_check.py` (`2/2` em `0.830s`), `git diff --check` (`exit 0`).

<verbatim_residue>
- `349d2ad feat(vfx): add 3d projectile milestone workflow`
- `cmake --workflow --preset desktop` -> `100% tests passed out of 115` (`63.17 sec`)
- `cmake --workflow --preset web` -> `100% tests passed out of 2` (`3.87 sec`)
- `python tools/check_rules.py` -> `0 violações, 0 exceções usadas`
- `python tests/test_git_check.py` -> `Ran 2 tests in 0.830s OK`
</verbatim_residue>
