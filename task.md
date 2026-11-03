---
workstream_id: fase-4-timeline-editores
terminal_state: completed
from_agent: claude-haiku-5-5
updated_at: 2026-11-03T04:30:00Z
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-4-timeline-editores" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): este bastão pertence à workstream `fase-4-timeline-editores` (encerrada). Sessões paralelas, revisões avulsas, subagentes ou perguntas rápidas NÃO devem reivindicar nem sobrescrever este arquivo sem confirmação explícita do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- **Terminal State:** `completed` (Fase 4 entregue, checker em APPROVE na rodada 2, portão verde, commit `e18d974`).
- **Entregue (Fases 2 a 4):**
  - [measured] Portão `cmake --workflow --preset desktop && cmake --workflow --preset web` com `exit 0` na Fase 4; ctest `100% tests passed out of 17`.
  - [measured] Navegador (preview `vfx-web`, Fase 4): efeito novo criado pela página com flipbook, partículas e flash; curva adicionada; salvo como arquivo com ordem canônica de chaves; arquivo de teste apagado depois.
  - [measured] Commits `220c9e4` (Fase 2), `69ab1f9` (Fase 3), `e18d974` (Fase 4) em `master`.
  - [reported] Checker: Fase 2 em 2 rodadas; Fase 3 em 3 rodadas; Fase 4 em 2 rodadas.
  - [reported] Roteamento de subagentes atualizado nos arquivos globais: maker em Haiku 5.5 e checker em Sonnet 5.5, ambos com `effort: high`.

## 2. Trabalho In-Flight & Métricas
- **Processos pendentes:** preview `vfx-web` (porta 8765) rodando.
- **Árvore de trabalho:** sem código pendente. Pendentes só os arquivos de memória (`task.md`, `PROJECT_MEMORY.md`, `.ai/`), que este `/compact` atualizou.
- **Métricas verificadas:** [measured] `100% tests passed out of 17` (Fase 4).

## 3. Próximos Passos & Instruções Condicionais
- [ ] **Condicional:** run apresentar o plano da Fase 5 (rastros e tela) when o usuário pedir para começar; esperar aprovação antes de codar (regra 5 de `PLANO_VFX.md`).
- [ ] **Condicional:** run escolher os três efeitos de referência (impacto, aura, projétil) e separar as spritesheets reais when o usuário enviar os efeitos; hoje o critério de pronto da Fase 5 depende disso.
- [ ] Validar a spritesheet no load de `vfx_load_json` (folha inexistente ou `width % frames != 0` hoje só aparece no desenho, sem erro em `vfx_last_error`).
- [ ] Achados LOW em aberto da Fase 4: `listarEfeitos()` dentro do `try` do PUT (pode restaurar `salvo` falso); `ligarControles()` antes do primeiro `abrir`; `rfile.read` sem timeout; teste de Content-Length aceita 400 ou 411 (deveria exigir 411).
- [ ] Achados LOW em aberto da Fase 3: protótipo de `vfx_shader_lacks_uniform` duplicado no `.h`; sem teste de GPU para anotação ruim mantendo o shader anterior.
- [ ] Achados LOW antigos da Fase 1: erro em campo da raiz cita linha 1; flash 1 px fora com largura ímpar; recargas concorrentes na página; `_vfx_play`/`_vfx_seek` exportados sem uso.
- [ ] Configurar remoto e enviar os commits quando o usuário indicar o destino (nenhum remoto configurado).
- [ ] Commitar os arquivos de memória pendentes quando o usuário pedir.

## 4. Acesso e Verificação
- **Comando de verificação:** `cmake --workflow --preset desktop && cmake --workflow --preset web`
- **Preview web:** `.claude/launch.json`, configuração `vfx-web` (`python server/serve.py --port 8765`). Após mudar `server/serve.py`, reinicie o preview (ver `.ai/gotchas/preview-reuses-stale-server.md`).
- **Editar código:** use Edit ou Write, não heredoc na Bash tool (ver `.ai/gotchas/bash-heredoc-corrompe-escapes.md`).
- **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- PATH: CMakeLists.txt, server/serve.py, src/vfx.c, src/vfx.h, src/vfx_json.c, src/vfx_particles.c, src/vfx_particles.h, src/vfx_params.c, src/vfx_shader.c, src/vfx_shader.h, src/main.c, web/app.js, web/painel.js, web/timeline.js, web/curva.js, web/gradiente.js, web/efeito.js, web/paradas.js, web/shell.html, shaders/onda_choque.fs, vfx/teste.json, tests/test_serve.py, tests/test_web.js, tests/test_editores.js, tests/test_pause.c, tests/parse_check.c
- VERSION / COMMIT: v0.1.0 / e18d974 (branch master; anteriores 69ab1f9, 6653fce, 220c9e4, 4880a32, d707b4a)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT: 100% tests passed out of 17; EXIT 0
- ERROR_LINE (Fase 4, Red, resolvido): FAIL serve_watcher test_put_limits_body_size: ConnectionAbortedError [WinError 10053] em getresponse() (RST ao fechar socket com corpo não lido)
- ERROR_LINE (Fase 4, Red, resolvido): FAIL erro de anotação malformada não some depois de corrigir: "s.fs: linha 1: anotação @range/@color inválida"
- ERROR_LINE (Fase 3, Red, resolvido): FAIL no start u_time e u_frame são 0: esperado (0,0,0), obtido (42,10,0)
- ERROR_LINE (Fase 2, Red, resolvido): CMake Error: Cannot find source file: src/vfx_particles.c
- NOTA: libraylib.web.a pré-compilado em C:/raylib é ES2/WebGL1; por isso o raylib é compilado da fonte com OPENGL_VERSION "ES 3.0".
- NOTA: subagente `maker` usa `claude-haiku-5-5` com `effort: high`; `checker` usa `claude-sonnet-5-5` com `effort: high` (arquivos globais em `~/.claude/agents/`).
</verbatim_residue>
