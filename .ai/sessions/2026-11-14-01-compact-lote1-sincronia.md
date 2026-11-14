# Compactação 2026-11-14 — Lote 1, sincronia de camadas

---
consolidated_by: agent
model: gpt-6-1-sol-medium
terminal_state: completed
abstract: "Lote 1 fechado: schema 44641de, harness 90282db e JS 3D 1d682ac; quatro mutantes mortos, portão verde e auditorias APPROVE."
summary: "1A (44641de) cobre screen e as 7 chaves do schema; harness (90282db) tipa arrays unitários; 1B (1d682ac) sincroniza os 8 tipos C/JS e defaults 3D. Red/Green e 4 mutantes mortos/revertidos. Desktop 93/93 (172.95s), web 2/2 (1.55s), check_rules 0 violações, test_git_check 2 OK. Candidato 1 fechado; Candidato 2 mantido."
keep_tokens: "44641de, 90282db, 1d682ac, sincronia-camadas-lote-1, TYPE_COUNT, cJSON_ArrayForEach, TIPOS_DE_CAMADA, parseNoC, efeitoCom(todas), standard_feature_coder, gate_judge_auditor"
redaction_gate: clean [measured]
---

## Proveniência e estado final

[measured] Evidências colhidas nesta sessão sobre `44641de`, `90282db` e `1d682ac`; os workflows CMake não foram reexecutados após esta gravação de memória. Candidato 1 fechado; Candidato 2 permanece aberto em `task.md`.

## Lote 1A — 44641de

[measured] Rota: crítico Inline-First. `tests/test_set_param.c` incluiu `screen` em `TYPES[]`/`EFFECTS[]` (7 chaves), `cJSON_GetArraySize(schema) == TYPE_COUNT` e `has_type()` com `cJSON_ArrayForEach`.

| Alvo/execução histórica | Saída |
|---|---|
| set_param, Red isolado | FAIL (exit 1) |
| set_param, Green | Passed (0.68s) |
| Mutante em src/vfx_params.c: `0 && l->type == VFX_LAYER_SCREEN` | morto isoladamente (exit 1), revertido |
| Mutante em SCHEMA: chave extra `future:[]` | morto isoladamente (exit 1), revertido |
| cmake --workflow --preset desktop | 93/93 (331.28s) |
| cmake --workflow --preset web | 2/2 (5.97s) |
| python tools/check_rules.py | 0 violações |
| python tests/test_git_check.py | 2 OK |
| gate_judge_auditor (gpt-6.1-sol xhigh read-only) | APPROVE |

## Fix harness — 90282db

[measured] `tools/dispatch.ps1` tipou `[string[]]` (L194) e `[string[]]` (L224), corrigindo unboxing de array de 1 elemento no pwsh. Smoke `codex exec -Role standard_feature_coder`: OK (5.900 tokens). `python tools/check_rules.py`: 0 violações; `python tests/test_git_check.py`: 2 OK.

## Lote 1B — 1d682ac

[measured] Rota: js, GPT-6.1 Sol high via `dispatch.ps1`.

- `web/timeline.js:4`: `particles3d`, `trail3d` em `TIPOS_DE_CAMADA`.
- `web/efeito.js:42,47`: `camadaPadrao` particles3d `life:30 amount:8`; trail3d `life:60 length:100`.
- `tests/test_web.js:165-181`: `TIPOS_DE_CAMADA` cruzada contra os 8 tipos de `src/vfx_json.c`, `parseNoC` individual e `efeitoCom(todas)`.

| Alvo/execução histórica | Saída |
|---|---|
| js_test_web, Red isolado | Failed (0.73s, exit 1) |
| js_test_web, Green | Passed (0.74s) |
| Mutante A: sem trail3d em TIPOS_DE_CAMADA | Failed (0.47s, exit 1), revertido |
| Mutante B: particles3d sem life | Failed (0.62s, exit 1, layers[0].life ausente ou invalido), revertido |
| python tools/check_rules.py | 0 violações |
| python tests/test_git_check.py | 2 OK (0.364s) |
| cmake --workflow --preset desktop | 93/93 (172.95s), exit 0 |
| cmake --workflow --preset web | 2/2 (1.55s), exit 0 |
| gate_judge_auditor (gpt-6.1-sol xhigh read-only) | APPROVE |

## Verificação da compactação

Somente os cinco arquivos de memória solicitados foram gravados. Nenhum teste/portão de código reexecutado; sem commit/push. A varredura determinística usa Python regex com os padrões de credenciais de `compact.md` nos cinco arquivos de memória tocados.

[measured] Comando executado: `python -` (script Python via stdin; `re.compile` dos padrões de `compact.md`; normalização de invisíveis/escapes; varredura por linha; nenhuma ocorrência). Saída real, confirmada novamente após gravar este registro:

```text
files_scanned: 5
credential_matches: 0
exit_code: 0
```

<verbatim_residue>
- `44641de`
- `90282db`
- `tests/test_set_param.c`
- `src/vfx_params.c`
- `tools/dispatch.ps1`
- `web/timeline.js`
- `web/efeito.js`
- `tests/test_web.js`
- `src/vfx_json.c`
- `Failed (0.73s, exit 1)`
- `Failed (0.47s, exit 1)`
- `Failed (0.62s, exit 1, layers[0].life ausente ou invalido)`
- `codex exec -Role standard_feature_coder`
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
</verbatim_residue>
