---
date: 2026-11-18
route: memoria
role: memory_compactor
consolidated_by: agent
model: gemini-4-hydrogen (high)
from_agent: compact (Gemini)
workstream_id: qa-edge-ui-e-paridade-editor-v020
terminal_state: completed
last_commit: 4bdd679
abstract: "QA ao vivo no Edge + reconstrucao de fogos_artificio geraram 3 lotes fechados (84a32c7..4bdd679): UI #erro/#tira/Tab/blur, UX 2D/gradiente HDR/cache e inspetor 3D completo + (x,y)/blend 2D."
summary: "Lote 1 (84a32c7) blindou #erro, limpeza de #tira e foco; Lote 2 (6d2c1ab) adicionou faixas cruzando min/max, rampa HDR, historico e duplicacao; 07f1cb4 isolou GLFW do window keydown e adiou remontagem em Tab/clique; Lote 3 (29e3e54) entregou (x,y)/blend 2D (sizeof=216880B) e web/painel3d.js com 7 mutantes mortos e VERDICT APPROVE; 4bdd679 poliu painel 380px, scroll da tira e atalhos +X/+Y/-Z. Portao 97/97 desktop + 2/2 web + check_rules 0."
keep_tokens: ["84a32c7", "6d2c1ab", "07f1cb4", "29e3e54", "4bdd679", "painel3d.js", "faixa.js", "vfx_json_layer.c", "isolarTeclasDoCanvas", "emscripten-glfw-window-keydown-ui", "remontagem-painel-blur-no-tab-e-clique", "fogos_artificio"]
redaction_gate: clean [measured]
---

# Compact — QA Edge, Blindagem DOM/GLFW e Lotes 1–3 do Inspetor (`84a32c7`..`4bdd679`)

## Proveniência

[measured, git] Workstream `qa-edge-ui-e-paridade-editor-v020` executado em `master` a partir de `50479a0`:

| Commit | Lote / Escopo | Evidência de Portão |
| --- | --- | --- |
| `84a32c7` | Lote 1 ([spec](../tasks/lote-1-ui-erro-tira-foco.md)) — `#erro` não-bloqueante (`#erroTexto` + `#fecharErro`), limpar `#tira`, `.topo-fixo`, preservar foco | `95/95` desktop, `2/2` web, `0` violações, mutantes `slider`/`import_ordem` `rc=1` |
| `6d2c1ab` | Lote 2 ([spec](../tasks/lote-2-ux-camadas-gradiente-reimport.md)) — `web/faixa.js`, nome/start, alfa gradiente, botões histórico, `⎘`, cache shader, colisão reimport | `96/96` desktop, `2/2` web, `0` violações, 4 mutantes `rc=1` |
| `07f1cb4` | Blindagem Edge real — `isolarTeclasDoCanvas` (`GLFW.onKeydown` bloqueava `Tab`/`Backspace`) + adiamento `cliqueAtivo`/`tabAtivo` em `remontarPainel` | `96/96` desktop (`161.24s`), `2/2` web (`1.55s`), `0` violações, 3 mutantes `rc=1`, E2E Edge verde |
| `29e3e54` | Lote 3 ([spec](../tasks/lote-3-inspetor-3d-e-emissor-2d.md)) — `x`/`y` (`flipbook`/`particles`/`trail`) e `blend` (`particles`) na `union` (`sizeof=216880B` `<=217100`); `web/painel3d.js`, HDR homogêneo em `gradiente.js`, `/sprites` recursivo | `97/97` desktop (`156.40s`), `2/2` web (`1.44s`), `0` violações, 5 mutantes C + 2 mutantes UI mortos, Read-Only `VERDICT: APPROVE` |
| `4bdd679` | Polimentos UX pós-reconstrução `fogos_artificio` — painel `380px`/`145px`, `scrollTop=0` em `#capturar`, atalhos cardinais `+X/-X/+Y/-Y/+Z/-Z` em `painel3d.js` | **`97/97` desktop (`162.32s`), `2/2` web (`1.46s`), `check_rules: 0`, `test_git_check: 2/2 OK`**, mutantes `mutant_scroll_tira` e `mutant_atalho_dir` `rc=1` |

## Reconstrução de `fogos_artificio` e Validação Edge

- Montado no Microsoft Edge exclusivamente via controles da UI (6 camadas: `trail` subindo de `(0, 145)`, `flash`, `screen`, 2x `particles` aditivo em `(0, -15)` e `(110, -55)` duplicado por `⎘`, e `particles3d` HDR `[4.5, 2.6, 0.9, 1]` com `demo/Textures/Circle02.png` + `+Y`), com `0` erros de console/página/HTTP e `parse_check.exe` `exit 0` (JSON guardado fora do corpus rastreado, no diretório de scratch da conversa, para manter os fixtures de `vfx/` intactos).
- Gotchas novos registrados em [emscripten-glfw-window-keydown-ui.md](../gotchas/emscripten-glfw-window-keydown-ui.md) e [remontagem-painel-blur-no-tab-e-clique.md](../gotchas/remontagem-painel-blur-no-tab-e-clique.md).
- Pressão `<= 500L` atualizada após Lote 3: `web/painel.js` em `491L`, `web/app.js` em `479L`, `src/vfx_json.c` em `488L`, `src/vfx_json3d.c` em `498L`, `tests/test_vfx_json3d.c` em `500L`, `web/godot_import.js` em `494L`.

## Handoff

Workstream `qa-edge-ui-e-paridade-editor-v020` encerrado em 2026-11-18 com `active_lote: null`, `terminal_state: completed` e `last_commit: 4bdd679`.

<verbatim_residue>
- `29e3e54` feat(vfx,web): inspetor 3D completo, rampas HDR, posicao (x,y) e blend 2D (Lote 3)
- `4bdd679` fix(web): alargar painel 3D, rolar para #tira e adicionar atalhos de direcao
- `cmake --workflow --preset desktop && cmake --workflow --preset web`
- `python tools/check_rules.py` e `python tests/test_git_check.py`
</verbatim_residue>
