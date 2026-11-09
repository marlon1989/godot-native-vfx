---
type: Session
title: "2026-11-09 — Lote I1: importador segue instance= de .tscn (arquivada do commit)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote I1 em 7c0076f: importador segue instance= de .tscn; VFX_AoE importa AoE01 e AoE02 (24 camadas); fixture 6g regravada."
summary: "Arquivada a partir da mensagem do commit, sem sessão própria na época. Nó de cena com instance=ExtResource de um .tscn traz as camadas do prefab com prefixo '<Nó>/' e o transform composto por fora. Instância com visible = false e PackedScene que não é .tscn ficam de fora. VFX_AoE importa AoE01 e AoE02 (24 camadas). Testes com oráculo à mão. checker APPROVE rodada 2."
keep_tokens: "7c0076f, I1, instance=, ExtResource, VFX_AoE, AoE01, AoE02, 24 camadas, fixture 6g regravada, checker APPROVE rodada 2"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-05-lote-a2-fechado.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote I1 (arquivada do commit `7c0076f`)

## Estado registrado
- Commit `7c0076f` (importador): segue `instance=` de `.tscn` nas cenas.
- Nó com `instance=ExtResource(...)` de um `.tscn`: camadas do prefab com prefixo `<Nó>/` e transform da instância composto por fora.
- Fora do import: instância com `visible = false` e `PackedScene` que não é `.tscn`.
- `VFX_AoE` importa AoE01 e AoE02 (24 camadas); fixture `6g` regravada.
- Testes I1 com oráculo à mão. Checker: APPROVE rodada 2.
- [not verified nesta arquivação] Só a mensagem do commit foi lida; testes não re-rodados aqui.
