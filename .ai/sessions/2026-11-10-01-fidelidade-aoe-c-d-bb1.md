---
consolidated_by: agent
model: claude-haiku-5-5
date: 2026-11-10
workstream: costuras-maquinas-estado
abstract: "Medição c/d do AoE contra o Godot (capturas refeitas); causa do ImpactFlare achada; BB1 aprovado e descartado (muda Projectile sem referência); commit 739026b."
summary: "Sessão 2026-11-10: a captura antiga do Godot de AoE01 inteiro era cinza (77,77,77); d remedido (diferença (10,11,11) FALHA) e diagnosticado como halo/faísca, não cor no núcleo. Hipótese do alcance do glow refutada (ShockwaveGround e Cylinder 0,97–1,01). ImpactFlare: draw_facing passa o up do mundo ao billboard particles, achatando a quad no mergulho; experimento com o up da câmera deu q31–q41 0,93–1,00. Lote BB1 aprovado, implementado (maker Fable 5.2 medium), portão desktop exit 8 por baseline6g (seis tiras) e descartado pelo usuário (opção 2); código revertido, portão desktop 79/79. ImpactParticles sem causa. Memória comitada em 739026b."
keep_tokens: "739026b, 4fe5a3e, ImpactFlare, ImpactParticles, draw_facing, BB1, baseline6g, Projectile01, Projectile02, d q45 (81,116,153) vs (91,127,164), diferença (10,11,11), 9.171 px em +20, 79/79"
redaction_gate: clean [measured] (gitleaks ausente; grep -nE sobre task.md, PROJECT_MEMORY.md e este snapshot: sem ocorrências)
---

# Sessão 2026-11-10 — fidelidade AoE × Godot: c e d, BB1 descartado

## Medido
- Captura do Godot de AoE01 inteiro (MF1) era inválida: 50 quadros em (77,77,77). Recapturado: 4 camadas × 24 seeds, 0 falhas de captura, `comparar_aoe.py` exit 1.
- c: ImpactFlare q40 0,834 FALHA; ImpactParticles q40 0,825 FALHA; demais aprovados. b Cylinder aprovado.
- d: q45 seed 1, cor nossa (91,127,164), Godot (81,116,153), diferença (10,11,11) FALHA. Com máscara comum no núcleo, diferença dentro de 6.
- Glow: ShockwaveGround e Cylinder com razão de contagem 0,97–1,01 em todos os limiares; hipótese do alcance do glow refutada.
- ImpactFlare: achatamento vertical por `draw_facing` (`src/vfx_3d.c`) com up do mundo; experimento com o up da câmera (revertido): q31 0,980; q33 0,998; q35 1,001; q36 0,993; q38 0,989; q40 0,972; q41 0,931.
- ImpactParticles: causa não achada; luz total 0,85–0,92 do Godot.

## Decisões
- Lote BB1 aprovado pelo usuário, maker e checker-critical em Fable 5.2 medium (trocado pelo usuário no chat).
- Maker: teste vermelho antes da correção; billboard `particles` corrigido, `enabled`/`fixed_y` mantidos. Portão desktop exit 8: só `baseline6g` (seis tiras). Web exit 0, check_rules 0.
- Usuário escolheu descartar (opção 2): código revertido (`src/vfx_3d.c`, `tests/test_draw3d.c`). Portão desktop após reversão: 79/79 exit 0.
- Motivo do descarte: a correção altera Projectile01/02 também, sem referência do Godot.

## Não feito
- Causa do ImpactFlare e do ImpactParticles; d sem lote. Nenhuma baseline regravada.
- Checker-critical do BB1 não rodou (lote descartado antes).
