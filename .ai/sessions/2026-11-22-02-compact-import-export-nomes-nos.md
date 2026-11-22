---
type: Session
session_id: 2026-11-22-02-compact-import-export-nomes-nos
date: 2026-11-22
route: memoria
role: memory_compactor
consolidated_by: agent
model: Gemini 4 Neon (Medium)
from_agent: compact (Gemini)
workstream_id: exportador-godot-v1-shaders-zip
terminal_state: completed
last_commit: 204508a
abstract: "Consolidação de 204508a: qualificação pai/nome em camadas duplicadas na cena raiz (web/godot_import.js) e sanitização nomeNoGodot com colisão fail-loud (web/godot_export.js); ctest -R godot 12/12, test_godot_export 9/9."
summary: "Commit 204508a consolidado após detecção de newer_unended_session: web/godot_import.js qualifica nomes de camadas duplicadas na cena raiz via caminhoNo/qualificarDuplicados/coletarCamadas; web/godot_export.js sanitiza nomes de nó Godot ([:/@.\"%]+ -> _) mantendo colisão fail-loud; fixture import_Scenes_VFX_Sparks.json atualizada. Verificação: ctest -R godot 12/12 (7.41s), test_godot_export.js 9/9, check_rules 0, test_git_check 2/2 OK."
keep_tokens:
  - 204508a
  - web/godot_import.js
  - web/godot_export.js
  - tests/fixtures/6g/import_Scenes_VFX_Sparks.json
  - tests/test_godot_arquivos.js
  - tests/test_godot_export.js
cites:
  - _rules/coding-standards.md
  - _rules/test-policy.md
  - decisions/0006-editor-web-importador-godot-servidor-shaders.md
cited_by: []
redaction_gate: clean [measured]
---

# Sessão 2026-11-22 (02): Qualificação de Camadas Duplicadas e Sanitização de Nomes de Nó (`204508a`)

## 1. Resumo Executivo (Milestone Supersession Applied)

- **Origem:** Consolidação do commit `204508a` (*"feat(import,export): qualificar camadas duplicadas na cena raiz e sanitizar nomes de nó Godot"*, 2026-11-22 13:32), detectado como `newer_unended_session` sobre o bastão `4291077`.
- **Importador (`web/godot_import.js`):** Adicionadas `caminhoNo`, `qualificarDuplicados` e `coletarCamadas`; na cena raiz (`r.pilha.length === 0`), camadas com nome duplicado passam a receber o caminho completo `pai/nome` (atualizada a fixture `tests/fixtures/6g/import_Scenes_VFX_Sparks.json` e `tests/test_godot_arquivos.js`).
- **Exportador (`web/godot_export.js`):** Adicionada `nomeNoGodot(bruto)` substituindo `[:/@."%]+` por `_` em `validarCamada`, permitindo exportação direta de efeitos qualificados como `VFX_Sparks` e falhando alto em colisão pós-sanitização (`tests/test_godot_export.js` 9/9).

## 2. Verificação (`204508a`)

- `ctest --test-dir build/desktop -R "godot" --output-on-failure`: `12/12` passed (`7.41s`) `[measured]`
- `node tests/test_godot_export.js`: `9/9` passed (`52.69ms`) `[measured]`
- `python tools/check_rules.py --explain`: `0 violações, 0 exceções usadas` `[measured]`
- `python tests/test_git_check.py`: `Ran 2 tests in 0.359s OK` `[measured]`
