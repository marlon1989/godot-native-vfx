# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama arquitetural consolidado (`settled_first`) e marcos estáveis (Breakpoint 3 — atualizado apenas via `/compact`).
> O estado tático em voo e o `<verbatim_residue>` vivem em `task.md` (Breakpoint 4).

## 1. Estado Atual do Produto (v0.1.0)
- **Fase Vigente:** Fase 0 entregue (base web); próxima é a Fase 1 (flipbook e flash).
- **Stack:** C99 + raylib 6.2 da fonte em `C:/raylib/raylib` (desktop GL 3.3 com GCC 16.2 do w64devkit; web ES 3.0/WebGL2 com emsdk 6.0.12), CMake + Ninja, página HTML, servidor Python (stdlib).
- **Portão Oficial de Testes:** `cmake --workflow --preset desktop && cmake --workflow --preset web` (`exit 0`).

## 2. Histórico de Marcos Entregues
- **[2026-11-02] Marco 0:** Memória ai-memory v3.3 inicializada a partir do `PLANO_VFX.md`.
- **[2026-11-02] Marco 1 — Fase 0:** sprite desenhado no desktop (teste ctest) e na web (WebGL 2.0, preview `vfx-web` na porta 8765); `vfx.h` com a API e as structs de camada, sem implementação.
