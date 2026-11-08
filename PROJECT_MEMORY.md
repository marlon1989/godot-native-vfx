# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama arquitetural consolidado (`settled_first`) e marcos estáveis (Breakpoint 3 — atualizado apenas via `/compact`).
> O estado tático em voo e o `<verbatim_residue>` vivem em `task.md` (Breakpoint 4). Commits, portões por marco, histórico e todas as decisões técnicas estão em `.ai/concepts/historico-e-decisoes.md` (L2).

## 1. Estado Atual do Produto (v0.1.0)
- **Fase Vigente:** Fases 0–5 e Fase 6 (6A–6G, demo do Godot em 3D) entregues; 6H (fidelidade de cor ao Godot 4.7.2, H1–H3), lotes LOW A–D e plano de testes T1–T4 concluídos. Não há 6H no `PLANO_VFX.md`.
- **Stack:** C99 + raylib 6.2 (desktop GL 3.3 com GCC 16.2 do w64devkit; web WebGL2 com emsdk 6.0.12), cJSON vendorizado, CMake + Ninja, página HTML com módulos JS globais (`web/*.js`), servidor Python stdlib (SSE, `PUT /vfx/<nome>.json`).
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; [measured] desktop 65/65 exit 0 e web 1/1 (`wasm_paridade`) exit 0 após `5c735ce` (rodado pelo orquestrador); [reported] o mesmo após `bafc0b2` e `c9516d1` (rodado pelo maker e pelo checker); [reported] desktop 68/68 e web 1/1 após `e466dda` (maker e checker); [measured] desktop 68/68 e web 1/1 exit 0 após `3b3db03` e após `5f62f8c` (orquestrador); [measured] desktop 69/69 e web 1/1 exit 0 após `f461840` (orquestrador). Regras de código: `python tools/check_rules.py` (0 violações).
- **Repositório:** branch `master` (a `gemini` foi mesclada por fast-forward e apagada em 2026-11-07), sem remoto. Último commit de código `f13c66f` (Lote S1, só `tests/test_strip.c`); antes `05799d2` (Lote G0e, MA → `web/abertura.js`); antes `db020f9` (Lote K, teto do tint linear 65504); antes `01b19c4` (Lote J, A1/A2 da fila), `f07fbe4` (Lote G0d, MF → `web/fila.js`), `ef22da0` (Lote G0c, MH → `web/historico.js`), `0236cda` (testes MH: abrir em voo e relógio falso). Antes, `8120cb2` (Lote G0b: máquina MV extraída para `web/edicao_viva.js`, 2026-11-07; antes, `f461840` (Lote G0: máquina `geracaoShaders` extraída para `web/carga_shaders.js`), `5f62f8c` (Lote I: restauro que dá certo remonta o painel uma vez só), `3b3db03` (Lote H: restauro que falha remonta o painel), `e466dda` (Lote G: painel defasado e viva contra `efeitoDoPainel`), `0661834` (Lote F/M9: aviso de alvo float degradado em `vfx_last_error`), `fde538d` (viva em voo da fila), `e7bd579` (adicionar), `a6d976a` (LOWs do Lote D), `081015e` (Lote D/M2, fila em `mudar()`), `5c735ce` Lote C/M4, `c9516d1` Lote B/M1, `bafc0b2`, `437df5a` Lote A, faíscas 3D, e `ad0fb3e`, lotes LOW A–E).

## 2. Histórico de Marcos Entregues
- Fases 0–5 (2026-11-02/03), Fase 6A–6G (2026-11-03), LOW A–D e 6H (2026-11-04), T1–T4 e regras (2026-11-04). Detalhes, rodadas do checker e commits em `.ai/concepts/historico-e-decisoes.md` e em `.ai/sessions/`.

## 3. Decisões Consolidadas (resumo; lista completa no L2)
- **Determinismo:** simulação re-executada do frame 0 em play, seek, loop, load e set_param; tempo do shader vem de `elapsed`, nunca do relógio.
- **Parser não tolera valores fora de faixa** (conversão float→int fora de faixa é UB em C); `start` fracionário recusado, o importador arredonda.
- **Cor:** modo linear só por efeito (`color_space: "linear"`); cor da partícula com dupla conversão sRGB→linear como no Godot; HDR 3D dividido por 8 no vértice (decisão do usuário); glow segue o Godot 4.7.2.
- **Oráculo de partícula (2026-11-07):** seeds do Godot espaçadas, porque `hash(NUMBER+1+RANDOM_SEED)` torna seeds vizinhas correlacionadas; área com limiar 60, média de 24 seeds, tolerância 15%; textura 3D de partícula com mipmap trilinear em TEX_PLAIN, rastros bilineares. Detalhes em `tests/fixtures/godot_ref/LEIAME.txt`.
- **Referência = Godot real, sem cenário:** oráculo medido em `tests/fixtures/godot_ref/aoe.json`, tolerâncias fixadas antes de medir; nunca regenerar para um teste passar.
- **Testes:** sem skip silencioso (Node obrigatório, 77 só com `VFX_ALLOW_GL_SKIP`); fixtures em LF; `.vfx-check-waivers` só pelo usuário.
- **Roteamento:** `.ai/_rules/model-routing.md`; o `/model` da conversa não muda subagentes.
- **Costuras são onde o checker mais bloqueia:** Windows (sockets, NTFS, `long` de 32 bits), estado global e memória do wasm.
- **Gestos de canvas (curva, gradiente):** `pointercancel` desfaz o arrasto (restaura o estado de antes do `pointerdown`, inclusive `ed.sel` no gradiente) sem chamar `aoMudar`.
- **Painel defasado (Lote G):** `efeitoDoPainel` é o efeito que o painel e a timeline mostram (gravado no `aplicar(true)`); enquanto `efeito !== efeitoDoPainel` (abrir/irPara em voo) `mudar`, `ajustar` e `enviarUniform` ignoram a edição, e a viva fecha comparando com ele; restauro que falha ressincroniza.
- **Extração de máquinas de `app.js` (G0, 2026-11-07):** uma máquina por lote; testes de caracterização verdes antes, intocados depois (hash conferido); harnesses `vm` com lista fixa só ganham o arquivo novo na lista. Inventário no `task.md`.
- **Extração MV (G0b, 2026-11-07):** `pendente`, `fechamento`, `antesDaEdicaoViva`, `fecharEdicaoViva` em `web/edicao_viva.js`, script clássico com `var` (globais); carregado antes de `app.js`. Só movimento; C1 de caracterização escrito antes.
- **Restauro que falha (Lote H):** `mudarAgora` e `irPara` chamam `remontarPainel()` quando o `aplicar(true)` de restauro falha; o painel nunca fica com closures sobre um objeto que já saiu de `efeito` (o runtime segue com o conteúdo de antes).

- **Extração MH e MF (G0c/G0d, 2026-11-07):** `historico` e `andarAgora` em `web/historico.js`; `filaDeEdicoes`, `vivasEmVoo`, `mudar`, `mudarAgora`, `guardarViva` e `fecharNaFila` em `web/fila.js`. Só movimento; scripts clássicos com `var` globais, carregados nesta ordem: `edicao_viva.js`, `historico.js`, `fila.js`, `app.js`. Testes que caracterizam o comportamento vêm antes da extração.
- **Teto do tint (Lote K, 2026-11-08):** `VFX_TINT_MAX` do shader padrão linear com `vertex_srgb` é 65504 (máximo do half float), não 1024; o Godot não limita e o teto antigo achatava a razão R/G das faíscas. AoE02 com a cor média das faíscas a ±5 do Godot. O acúmulo aditivo pode dar Inf; encode e glow o absorvem. [measured] portão desktop e web exit 0 após `db020f9`. Ver `.ai/sessions/2026-11-08-01-lote-k-teto-tint.md`.
- **Extração MA (G0e, 2026-11-08):** `geracao`, `emAbertura` e `abrir` em `web/abertura.js`, só movimento; `irPara`, `novo` e `andarAgora` ficam em `app.js`. C1 de caracterização (`tests/test_abertura.js`, 8 casos) verde no HEAD antes do movimento e com o mesmo hash depois. [measured] portão desktop e web exit 0 e check_rules 0 violações após `05799d2`. Achado fora de escopo: `abrir()` superada ainda chama `vfx_load_json` com o efeito mais novo (backlog de G4/G5).
- **Teste strip (Lote S1, 2026-11-08):** `test_strip` imprime relatório quando a tira diverge (`f13c66f`, só teste; asserção de bytes intacta). [measured] 0 falhas em cerca de 410 rodadas; a causa segue em aberto, com hipótese de GPU ou driver (não medida). Correção (S2) só com evidência do relatório. Ver `.ai/sessions/2026-11-08-03-lote-s1-strip.md`.
- **Fila (Lote J, 2026-11-07):** `fecharNaFila` tem `.catch` (um throw não rejeita a fila). `mudanca()` entra no `try` de `mudarAgora`: um throw vira falha de edição (restaura `antes`, refaz as vivas, mostra o motivo). Se `mudanca` lança, `pendente` não é alterado, porque a guarda `base !== undefined` vale só depois de `mudanca`.

## Relations
- `cites: [.ai/concepts/historico-e-decisoes.md]` — commits, portões, histórico e decisões completas.
- `cites: [.ai/gotchas/bash-heredoc-corrompe-escapes.md]` — editar código com Edit/Write, não heredoc.
- `cites: [.ai/gotchas/load-json-mantem-frame.md]` — `vfx_seek(0)` depois do load em testes.
