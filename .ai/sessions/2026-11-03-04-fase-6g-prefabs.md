---
abstract: "Fase 6G: prefabs compostos (muzzle e impacto no projétil), commit 4dc6449, checker APPROVE rodada 1."
summary: "Contrato 6G emitido pelo checker antes do código; maker implementou em TDD com baseline T-07 gravado antes; checker auditou (APPROVE, 3 ressalvas corrigidas). Portão desktop 38/38, web exit 0 (reportado). Browser: 9 efeitos carregam e geram tira sem erro. Pendente: conferir barra da timeline visualmente."
keep_tokens: 900
consolidated_by: agent
model: claude-haiku-5-5
---

# Sessão 04: Fase 6G (prefabs compostos)

## Decisões
- Projétil compõe muzzle (quadro 0, segue) e impacto (quadro 90, parado, virado para a parede); projétil termina em 90.
- Tempo de voo fixo de 90 quadros (`shortcut:`, sem colisão física).
- Camadas ganham `end` (ausente = nunca) e `follow` (padrão true).
- `VFX_MAX_LAYERS` 16→32; custo medido de ~2,4 MB a mais de `.bss` [reported].

## Verificação
- [reported] Portão desktop 38/38, web exit 0 (maker e checker).
- [measured] Browser: os 8 prefabs e `VFX_Sparks` importam, carregam e geram tira sem erro; Projectile01 23 camadas, Projectile02 24, duração 300.
- Não verificado: barra da timeline cortada em 90, visualmente.

## Commit
- `4dc6449` Fase 6G: prefabs compostos (projétil, muzzle e impacto).
