---
workstream_id: fase-0-base-web
terminal_state: completed
from_agent: claude-opus-5-5
updated_at: 2026-11-02T21:00:00Z
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-0-base-web" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): este bastão pertence à workstream `fase-0-base-web`. Sessões paralelas, revisões avulsas, subagentes ou perguntas rápidas NÃO devem reivindicar nem sobrescrever este arquivo sem confirmação explícita do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- **Terminal State:** `completed` (Fase 0 entregue, portão verde).
- **Entregue:**
  - [measured] Teste `sprite_desenhado` (desktop): Red com `(0,0,0)` no centro e no canto, Green após `stage_draw`.
  - [measured] Build web: `index.html/js/wasm/data` em `build/web`; no navegador, canvas 640×360, `WebGL 2.0 (OpenGL ES 3.0 Chromium)`, sprite laranja centralizado, console sem erros.
  - [measured] Portão completo `exit 0`, também sem o w64devkit no PATH.
  - [reported] `vfx.h` com a API do plano e as structs de camada; só dados, nenhuma função implementada.
  - [inferred] O executável desktop `vfx.exe` não foi aberto em janela visível; o desenho desktop é coberto pelo teste (janela oculta + RenderTexture).

## 2. Trabalho In-Flight & Métricas
- **Processos pendentes:** servidor `vfx-web` (porta 8765) pode estar rodando no preview.
- **Métricas verificadas:** [measured] `100% tests passed out of 1`.

## 3. Próximos Passos & Instruções Condicionais
- [ ] **Condicional:** run apresentar o plano da Fase 1 when o usuário pedir para começar; esperar aprovação antes de codar.
- [ ] Escolher três efeitos de referência (impacto, aura, projétil) e separar uma spritesheet para o primeiro flipbook (substitui `sprites/teste.png`).
- [ ] Primeiro commit do repositório (branch `master` ainda sem commits) quando o usuário pedir.

## 4. Acesso e Verificação
- **Comando de verificação:** `cmake --workflow --preset desktop && cmake --workflow --preset web`
- **Preview web:** `.claude/launch.json`, configuração `vfx-web` (`python server/serve.py --port 8765`).
- **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- PATH: CMakeLists.txt, CMakePresets.json, src/stage.c, src/stage.h, src/main.c, src/vfx.h, tests/test_sprite.c, web/shell.html, server/serve.py, sprites/teste.png, .claude/launch.json, .gitignore
- VERSION / COMMIT: v0.1.0 (repositório git sem commits)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- ERROR_LINE (Red, resolvido): FAIL centro: esperado (255,140,0), obtido (0,0,0)
- NOTA: libraylib.web.a pré-compilado em C:/raylib é ES2/WebGL1; por isso o raylib é compilado da fonte com OPENGL_VERSION "ES 3.0".
</verbatim_residue>
