---
date: 2026-11-18
route: memoria
role: memory_compactor
consolidated_by: agent
model: gpt-6.2-sol (high)
from_agent: compact (Codex)
workstream_id: paridade-shockwave-randomness-v020
terminal_state: completed
last_commit: a2a781b
abstract: "Lote 1 fechado em a2a781b com randomness determinístico por ciclo e slot em particles3d e paridade de AoE01 ShockwaveRings em 24 seeds."
summary: "RED e mutante falharam. O teste restaurado passou. No q70, as áreas ficaram em 1.007 e 0.966 e o fluxo em 0.992. Portão 94/94 desktop e 2/2 web, checker APPROVE e smoke WebGL2 D3D11 sem erros."
keep_tokens: ["5ca7cec", "a2a781b", "phase_random", "0x45d9f3bu", "EmissionFrame", "VfxP3d.slot", "AoE01 ShockwaveRings", "RunRef.gd", "comparar_aoe.py", "capturar_tira"]
redaction_gate: clean [measured]
---

# Compact — Lote 1 de paridade de randomness em ShockwaveRings

## Proveniência

[measured, git] Checkout inicialmente limpo em `master`, com HEAD `a2a781b` sobre `5ca7cec`. `git show --numstat` confirmou `src/vfx_particles3d.c` (+46/-28), `src/vfx_particles3d.h` (+1), `tests/test_particles3d.c` (+21) e `.ai/tasks/lote-1-shockwave-randomness.md` (+31). As medições de testes, paridade, checker e smoke foram fornecidas pelo usuário.

## Lote 1 — Emissão determinística por ciclo e slot

[measured, git] A emissão de `particles3d` ignorava `randomness`. `phase_random(uint32_t)` usa `0x45d9f3bu` sobre `cycle * amount + i` para deslocar a fase antes de aplicar `explosiveness`. `EmissionFrame` guarda as idades de nascimento por slot e `VfxP3d.slot` permite substituir a partícula anterior quando o slot reinicia. O cálculo de fase permanece igual para `randomness == 0` e `explosiveness == 1`.

[measured, fornecido] O RED e o mutante com `randomness` desligado retornaram `exit 1` com as mesmas falhas. Após a restauração, o teste retornou `exit 0`.

```text
FAIL randomness: o quinto anel ainda nao nasceu no quadro 12
FAIL randomness: idades do Godot no quadro 15
FAIL randomness: idades do Godot no quadro 45
```

## Paridade com o Godot

[measured, fornecido] `AoE01 ShockwaveRings` contra Godot `4.7.2-stable` com `RunRef.gd`, em `640x360`, fundo `(24,24,32)` e 24 seeds (`100007..2400007`). As razões runtime/Godot ficaram na faixa `[0.85, 1.15]` definida na spec.

| Quadro | Área `thr=15` | Área `thr=30` | Fluxo | Limite de SE |
| --- | ---: | ---: | ---: | ---: |
| `q45` | `0.966` | `0.966` | `0.939` | `<= 1.46%` |
| `q55` | `1.071` | `1.060` | `1.101` | `<= 1.48%` |
| `q70` | `1.007` (antes `0.781`) | `0.966` (antes `0.170`) | `0.992` (antes `0.631`) | `<= 1.79%` |

[measured, fornecido] Antes do Lote 1, em `5ca7cec`, `comparar_aoe.py` (24 seeds, MF1 b/c/d) aprovou todos os itens mensuráveis. As razões ficaram em `0.984..1.012`, com diferença de `d` de `(2.90, 2.90, 2.23)`.

## Portão e smoke WebGL2

[measured, fornecido] Após a edição do Lote 1, `cmake --workflow --preset desktop` registrou `100% tests passed out of 94` (`351.68s`) e `cmake --workflow --preset web` registrou `100% tests passed out of 2` (`2.76s`). `python tools/check_rules.py` registrou `0 violações, 0 exceções usadas`. `python tests/test_git_check.py` registrou `Ran 2 tests in 0.738s` e `OK`. A revisão estática pelo `@checker` GPT-6.2 Astra (`xhigh`) retornou `APPROVE`.

[measured, fornecido] Após `a2a781b`, o smoke Playwright WebGL2 D3D11 em `http://127.0.0.1:8769/` rodou sem erros de console ou página e `capturar_tira` produziu `21120x360`.

## Handoff

Workstream `paridade-shockwave-randomness-v020` encerrado em 2026-11-18 com `active_lote: null`, `terminal_state: completed` e `last_commit: a2a781b`.

<verbatim_residue>
- `5ca7cec`
- `a2a781b`
- `cmake --workflow --preset desktop && cmake --workflow --preset web`
- `python tools/check_rules.py` e `python tests/test_git_check.py`
</verbatim_residue>
