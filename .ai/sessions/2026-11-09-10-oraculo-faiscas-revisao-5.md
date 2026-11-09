---
type: Session
title: "2026-11-09 — Oráculo das faíscas, revisão 5 (arquivada do commit)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Oráculo das faíscas revisão 5 em 5c6d170: 48 seeds, cauda q38; q25 0,944, q33 0,912, q38 0,964; cilindro no quadro 0 sem mudança no runtime."
summary: "Arquivada a partir da mensagem do commit, sem sessão própria na época. Revisão 4 com 24 seeds não cobria a cauda (SE do Godot em q38 passava de 5%). Revisão 5: 48 seeds, parâmetros gravados antes da captura, mesma tolerância 0,15, limiar 60 e pré-condição SE <= 5%. Godot 4.7.2: SE q25 1,99%, q33 2,80%, q38 3,71%. Nosso lado: q25 0,944, q33 0,912, q38 0,964. Cilindro no quadro 0: o quadro 0 do Godot é o nosso quadro 1; sem mudança no runtime. checker APPROVE rodada 1."
keep_tokens: "5c6d170, revisão 5, 48 seeds, q25 0,944, q33 0,912, q38 0,964, SE 3,71%, tolerância 0,15, quadro 0 do Cylinder, LEIAME, checker APPROVE rodada 1"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-09-lote-aoe-f1-nascimento-3d.md]
cited_by: []
---

# Sessão 2026-11-09 — Oráculo das faíscas, revisão 5 (arquivada do commit `5c6d170`)

## Estado registrado
- Commit `5c6d170`: oráculo das faíscas revisão 5.
- Motivo: com 24 seeds a cauda (q35+) não era coberta; o SE do Godot em q38 passava de 5%.
- Parâmetros gravados no script antes da captura: seeds `100000k+7`, k = 1..48; quadros 25, 33 e 38; tolerância 0,15; limiar 60; pré-condição SE <= 5%.
- Godot 4.7.2 (48 seeds): SE q25 1,99%, q33 2,80%, q38 3,71%; as 24 primeiras reproduzem a revisão 4.
- Nosso lado: q25 0,944, q33 0,912, q38 0,964. Mutante sem a regra F1b: q38 1,350, vermelho.
- Cilindro no quadro 0: sem mudança no runtime. O quadro 0 do filme do Godot é o nosso quadro 1 (MAD 0,23); imitar desalinharia os quadros 3+ e o T4. Registrado no LEIAME.
- Checker: APPROVE rodada 1 (LOWs de texto aplicados).
- Portão reportado: desktop 77/77 exit 0, web 1/1 exit 0, check_rules 0 violações.
- [not verified nesta arquivação] Números vêm da mensagem do commit; não re-medidos aqui.
