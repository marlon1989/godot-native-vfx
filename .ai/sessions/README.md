# `.ai/sessions/` — Arquivo Histórico de Sessões (Episodic Tier)

> **REGRA DE OURO:** NUNCA carregue `.ai/sessions/` na íntegra em uma sessão normal.
> Esta pasta só é lida pelo comando `/reflect` (executado pelo **Claude Opus 5.5**) ou sob demanda via `reload context` / retomada de `newer_unended_session` (`#1512`, `#1803`).
> Sessões > 30 dias passam por **Tier-Down Extrativo A2**: preservam `abstract:` (L0 ≤ 256B), `summary:` (L1 ≤ 500B) e `keep_tokens` / `<verbatim_residue>`, e podam a narrativa longa (`compacted: true` é terminal e imune a evicção acidental — `#1632`).

## Sessões recentes

- Correções de UX pré-Piloto Impacto 3D (sobre `01180d0`, em working tree): auto-abertura em `Criar variante`, renomeação `"Tira rápida"`/`"Exportar cena"`, CSS escopado no comparador, `editarSemRemontar()` em `numero3d`/`frames` e portão `115/115` + `2/2` em 2026-12-01. [Compact UX pré-Piloto Impacto 3D](2026-12-01-01-compact-ux-pre-piloto-impacto.md)

- Marco 3 — Fluxo de projétil 3D (`349d2ad`), com preset 96q, comparador duplo 12/8, fix `SHADER_TRAIL` no Godot 4.7.2, `RunMarcoProjetil.{gd,tscn}` e portão `115/115` + `2/2` em 2026-11-29. [Compact do Marco 3 — Fluxo de projétil 3D](2026-11-29-01-compact-marco-projetil.md)

- Primeiro marco de impacto (`bfd7b64`), com preset, variantes, comparação e ZIP para jogo, validado no navegador e no Godot 4.7.2 em 2026-11-27. [Compact do primeiro marco de impacto](2026-11-27-01-compact-marco-impacto.md)

- Otimização do portão CMake/CTest (`70b8278`..`a80b9a9`, `~150,9s` → `26,51s`, `111/111` + `2/2`, `checker-lote2` `APPROVE`) em 2026-11-22. [Compact Otimização do Portão](2026-11-22-04-compact-otimizacao-portao-testes.md)

- Quitação total das `16` dívidas abertas (`DESC-003`, `009..012`, `016..019`, `021..027` -> `27/27` fechadas em `1c2cdff`..`4ba9346`), auditoria `Gemini 4 Neon High`, portão `105/105` (`90,18s`) + `2/2` (`2,59s`) e sincronia pós-`/reflect` (`bc286ed`) em 2026-11-21. [Compact Dívidas Zeradas 27/27](2026-11-21-04-compact-dividas-zeradas-27-27.md)

- Quitação total das `16` dívidas restantes (`DESC-003`, `009..012`, `016..019`, `021..027` — **`27/27` resolvidas**), com portão completo `105/105` desktop (`181.86s`), `2/2` web (`7.30s`), `check_rules: 0` e `test_git_check: 2/2 OK` em 2026-11-21. [Compact Quitação Total DESC-001..027](2026-11-21-04-compact-todas-dividas-quitadas.md)

- Consolidação de `65fcc8f` (`DESC-013` eixo dinâmico + zoom em `web/curva.js`, `DESC-014` resolução `.import` em `web/godot_import.js`/`web/app.js`; `check_rules: 0`, `test_git_check: 2/2`, `test_gestos: 17/17`, `test_godot_import: 16/16`) em 2026-11-21. [Compact DESC-013 e DESC-014](2026-11-21-03-compact-desc013-014.md)

- Preset `-O2` + VFS `comparar_aoe` (`1bfdea1`, `40a3ec5`), LRU shaders `DESC-004` (`ad6aaef`), 3º e 4º lotes `/delete-comment` zerando `.vfx-comment-baseline.json` em `{}` (`c913171`, `3738692`), rastro 3D `scroll`/`dewiggle` `DESC-008` (`1d06934`) e importador Godot `DESC-015`/`020` (`facce23`, `104/104` desktop `80,38s` + `2/2` web `2,80s`) em 2026-11-21. [Compact Catraca Zerada e DESC-004/008/015/020](2026-11-21-02-compact-catraca-zerada-desc004-008-015-020.md)

- Port curl noise 4D + `strength` (`DESC-006`/`007` em `20f682f`), captura de tira `O(N)` com `VfxTarget` explícito (`DESC-002` em `99f0730`) e 2º lote `/delete-comment` em `22` arquivos 2D/playback (`02bc5c5`, `-186L`, `102/102` desktop `213,99s` + `2/2` web `3,33s`) em 2026-11-21. [Compact Curl Noise, Tira O(N) e Testes 2D](2026-11-21-01-compact-desc006-007-002-tests-2d.md)

- Auditoria de comentários de produção (`-747L`), ADRs `0004..0006`, catraca `no-comments`, skill `/delete-comment`, 1º lote `tests/` (`-267L`) e quitação `DESC-001`/`DESC-005` (`d1f12e1`, `102/102` desktop + `2/2` web) em 2026-11-20. [Compact Auditoria Comentários](2026-11-20-01-compact-comment-audit-ratchet.md)

- Higiene do TokenSave / remoção de `graphify-out` (`0374187`) e Lote 1 de desacoplamento DAG 3D (`d83edae`, `vfx_tex3d.{h,c}`, fim de `linear_mode` global, `100/100` desktop + `2/2` web) em 2026-11-19. [Compact TokenSave e DAG 3D](2026-11-19-01-compact-tokensave-dag3d.md)

- Fatiamento 500L (Lotes 1–3, 6 arquivos `<= 412L`, `5851cd3`, `99/99` desktop + `2/2` web) e integração `Gemini 4 Neon` (`AA v2.2.0`, gatilho `high` C/shaders, `9a2b0d0`) em 2026-11-18. [Compact Fatiamento 500L e Neon](2026-11-18-07-compact-fatiamento-500l-e-neon.md)

- QA Edge, blindagem DOM/GLFW (`07f1cb4`), Lotes 1–3 do inspetor 3D/2D + `(x, y)`/`blend` (`84a32c7`..`29e3e54`), reconstrução de `fogos_artificio` e polimentos UX (`4bdd679`) em 2026-11-18. [Compact QA Edge e Lotes 1–3](2026-11-18-06-compact-qa-edge-ui-lotes-1-3.md)

- Auditoria 24 seeds (`VFX_Sparks`, `AoE01`), triagem `Impact`/`Muzzle` e 2 gotchas de seed concluídos em `c9a8e69` em 2026-11-18. [Compact Auditoria Oráculo](2026-11-18-05-compact-oraculo-sparks-aoe01-gotchas.md)

- Lote 4 de `paridade-trail3d-priority-v020` concluído em `a232bc5` em 2026-11-18. [Compact do Lote 4](2026-11-18-04-compact-lote4-trail3d-priority.md)

- Lote 3 de `paridade-trail3d-hdr-v020` concluído em `68d6cfe` em 2026-11-18. [Compact do Lote 3](2026-11-18-03-compact-lote3-trail3d-hdr.md)
- Lote 2 de `paridade-projectile-beaminside-v020` concluído em `c5fbe1c` em 2026-11-18. [Compact do Lote 2](2026-11-18-02-compact-lote2-beaminside.md)
- Lote 1 de `paridade-shockwave-randomness-v020` concluído em `a2a781b` em 2026-11-18. [Compact do Lote 1](2026-11-18-01-compact-lote1-shockwave-randomness.md)
- DT-1–DT-4 concluídas em `fd1c93a` em 2026-11-17. [Compact Dívidas Técnicas](2026-11-17-04-compact-dividas-tecnicas.md)
- `R-H3-02` (`ad34a6d`), esteira `67e6dc9` e calibração AA (`1dcecde`) em 2026-11-17. [Compact Lote 3 e AA](2026-11-17-03-compact-lote3-e-calibracao-62.md)
- `C-H1-03` (`05800ee`) e `R-H1-04` (`2a5d1fb`) em 2026-11-17. [Compact v0.2.0 HDR](2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md)
- Esteira Codex+Gemini (`f9215a6`) e dispatch (`073f9dc`) em 2026-11-17. [Compact Esteira](2026-11-17-01-compact-esteira-codex-gemini.md)
