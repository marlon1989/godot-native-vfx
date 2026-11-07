---
type: Gotcha
title: "vfx_load_json mantém o frame atual"
abstract: "vfx_load_json não volta ao frame 0; testes de GPU que dependem do tempo precisam de vfx_seek(0) depois do load."
evidence_count: 3
supporting_sessions: [2026-11-03-02, 2026-11-04-01, 2026-11-07-01]
valid_from: 2026-11-03T18:00:00Z
cites: []
cited_by: []
---

# vfx_load_json mantém o frame atual

**Sintoma:** um teste novo em `tests/test_shader.c` esperava `aberracao.fs` com força cheia no quadro 0, mas viu deslocamento de poucos pixels. O teste anterior (`test_start`) tinha deixado o runtime no frame 22, e `u_time` = 22/60 quase zerava o `fade`.

**Causa:** `vfx_load_json` recarrega o efeito sem mexer no frame. É o comportamento certo para o editor (a recarga ao vivo não pula para o início).

**Como aplicar:** em teste que depende do frame, chame `vfx_seek(0)` (ou o frame desejado) logo depois de `vfx_load_json`.
