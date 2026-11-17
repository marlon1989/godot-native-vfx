# AGENTS.md — Workspace Contract (Codex CLI / Gemini Antigravity)

- **Stack & Invariants:** C99 + raylib + WebGL2/WASM + JS + Python; `vfx.c` é único (desktop/web), saída determinística por seed, texto no git é a verdade.
- **Progressive Disclosure:** em workers headless (Codex CLI), leia apenas os arquivos `.ai/_rules/*` e módulos estritamente necessários ao escopo (não edite `task.md` nem `PROJECT_MEMORY.md` fora da rota `memoria` / `memory_compactor`). Em sessões interativas, siga a ordem de cache de `CLAUDE.md`.
- **Constraints:** `tools/check_rules.py` ($\le 30$L/função, $\le 500$L/arquivo, $\le 4$ params), zero skips silenciosos, sem *over-testing* fora do escopo pedido.
- **Done when:** portão verde (`cmake --workflow --preset desktop && cmake --workflow --preset web`, `check_rules.py`, `test_git_check.py`) com evidência objetiva.
