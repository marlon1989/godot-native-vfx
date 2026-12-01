---
type: Session
session_id: 2026-12-01-01-compact-ux-pre-piloto-impacto
title: Compact das correções de UX pré-Piloto Impacto 3D (Marco 2)
date: 2026-12-01
route: memoria
role: memory_compactor
consolidated_by: agent
model: Gemini 4 Hydrogen (High)
from_agent: compact
workstream_id: ux-pre-piloto-impacto-3d
terminal_state: completed
last_commit: 01180d0
commits: [01180d0]
abstract: "Correções de UX pré-Marco 2 (em working tree sobre 01180d0): auto-abertura em Criar variante, renomeação do topo, CSS escopado do comparador, edição escalar sem remount em numero3d/frames, docs/designs/ux-pre-piloto-impacto-3d.md e portão 115/115 + 2/2."
summary: "Dry-run cego de UX pré-Marco 2 identificou 5 atritos; planejamento via /egm-brainstorm e /egm-draft (docs/designs/ux-pre-piloto-impacto-3d.md) e implementação sobre 01180d0 (dispatch.ps1/Codex em cota até 2026-12-04 -> inline + 1 turno @checker + fix de especificidade CSS). Portão pós-última edição verde: desktop 115/115, web 2/2, test_exports 11/11, check_rules 0, test_git_check 2/2, git diff --check 0. Pendente commit e atualização de bfd7b64 em docs/piloto-impacto.md."
keep_tokens: [01180d0, web/shell.html, web/marco_comparacao.js, web/abertura.js, web/marco_impacto.js, web/app.js, web/painel3d.js, web/painel.js, docs/piloto-impacto.md, docs/designs/ux-pre-piloto-impacto-3d.md]
cites: [gotchas/remontagem-painel-blur-no-tab-e-clique.md, _rules/model-routing.md]
redaction_gate: clean [measured]
---

# Compact das correções de UX pré-Piloto Impacto 3D (sobre `01180d0`)

## 1. Contexto & Planejamento (`01180d0` + working tree)

- **Dry-run cego de UX (pré-Marco 2):** subagente `browser` (`Blind VFX Artist UX Tester`) em servidor isolado (`http://127.0.0.1:56724/`, encerrado após coleta) apontou 5 atritos: `Criar variante` mantinha o efeito anterior ativo e preservava `#varianteCriada` após troca; ambiguidade entre topo (`Capturar tira` / `Exportar Godot`) e comparador; baixo contraste em `#compararImpacto > summary` (`#111` sobre `#222`); input `#destinoImpacto` estreito; reconstrução do DOM (`#campos`) ao clicar entre inputs numéricos.
- **Design formal:** `/egm-brainstorm` (`concepts_brief.md` no diretório de artefatos, 5 lentes Goldfish em `flash`) → `/egm-draft` (`docs/designs/ux-pre-piloto-impacto-3d.md`), preservando `duration`/`start`/`end` em `editar()` para manter a `#timeline` e os 3 testes existentes em `tests/test_ui_navegacao.js`.

## 2. Entrega em Working Tree (sobre `01180d0`)

- **Auto-abertura e ciclo de `#varianteCriada` (`web/marco_comparacao.js`, `web/abertura.js`, `web/marco_impacto.js`):**
  - `varianteEmVoo` adicionado a `acoesBloqueadas()`; `criarVarianteImpacto()` drena `fecharEdicaoViva()` e `filaDeEdicoes`, grava `PUT /vfx/<nome>.json` (`gravarVariante`), chama `listarEfeitos()` → `await abrir(arquivo)` (com `sincronizarSeletorEfeitos()` em `executarAbertura()`), e exibe `"Variante salva: " + nome` vinculado a `varianteSalva = { arquivo, nome }` apenas se `ARQUIVO === arquivo`.
  - `atualizarMarcoImpacto()` limpa `#varianteCriada` sempre que `ARQUIVO !== varianteSalva.arquivo`.
- **Rótulos e CSS escopado (`web/shell.html`):**
  - `#capturar` → `"Tira rápida"` e `#exportar` → `"Exportar cena"`.
  - Seletores específicos `#painel #compararImpacto > summary { color: #eee; background: #333; }` e `#painel #compararImpacto label { grid-template-columns: 1fr; }` + `#destinoImpacto { width: 100%; }`, mantendo `#painel details > summary { color: #111; }` e `.particles3d`/`.trail3d` intactos.
- **Edição sem reconstrução de DOM (`web/app.js`, `web/painel3d.js`, `web/painel.js`):**
  - `editarSemRemontar()` (`mudar(..., false, true)`) aplicado a `numero3d` e campos `frames` (`flipbook`/`flash`), atualizando `efeitoDoPainel = efeito` no ramo `!completo` de `aplicar()` e preservando `restaurarPainel()` completo em rollback.
- **Documentação e Testes (`docs/piloto-impacto.md`, `tests/`):**
  - Roteiro (`L22-24`) atualizado removendo reabertura manual após `Criar variante`; referências `bfd7b64` em `L3` e `L14` aguardam o hash do commit.
  - Novos testes em `tests/test_marco_projetil.js`, `tests/test_ui_3d.js` e `tests/test_exports.py`.

## 3. Verificação `[measured]`

- **Esteira e auditoria:** `tools/dispatch.ps1` (`gpt-6.2-sol`) falhou por cota OpenAI até `2026-12-04`; lote executado inline e auditado em 1 turno Read-Only por `research` (`flash`), que emitiu `BLOCK` por especificidade CSS em `web/shell.html` (corrigido inline para `#painel #compararImpacto > summary` e `#painel #compararImpacto label`).
- **Portão final pós-última edição (`exit 0`):**
  - `cmake --workflow --preset desktop` → `100% tests passed out of 115` (`20.44 sec`)
  - `cmake --workflow --preset web` → `100% tests passed out of 2` (`1.74 sec`)
  - `python tests/test_exports.py` → `Ran 11 tests in 0.064s OK`
  - `python tools/check_rules.py` → `0 violações, 0 exceções usadas`
  - `python tests/test_git_check.py` → `Ran 2 tests in 0.361s OK`
  - `git diff --check` → `exit 0`

<verbatim_residue>
- `01180d0 docs(routing): add anti-burn rules for EGM and high-effort drift`
- Modified: `web/shell.html`, `web/marco_comparacao.js`, `web/abertura.js`, `web/marco_impacto.js`, `web/app.js`, `web/painel3d.js`, `web/painel.js`, `docs/piloto-impacto.md`, `tests/test_marco_projetil.js`, `tests/test_ui_3d.js`, `tests/test_exports.py`
- Added: `docs/designs/ux-pre-piloto-impacto-3d.md`
- `cmake --workflow --preset desktop` -> `100% tests passed out of 115` (`20.44 sec`)
- `cmake --workflow --preset web` -> `100% tests passed out of 2` (`1.74 sec`)
- `python tests/test_exports.py` -> `Ran 11 tests in 0.064s OK`
- `python tools/check_rules.py` -> `0 violações, 0 exceções usadas`
- `python tests/test_git_check.py` -> `Ran 2 tests in 0.361s OK`
</verbatim_residue>
