---
abstract: "K2: dois checks redundantes saem de test_linear_hdr.c (R/G e [16]=[8]) e PLANO_VFX.md ganha a nota sobre Inf no acúmulo aditivo."
summary: "LOWs do Lote K tratados com prova por mutante: os dois checks removidos não deixam sobreviver nenhum mutante da suíte linear. Portão: desktop 82/82, web 1/1, check_rules 0."
keep_tokens: "K2, test_linear_hdr, razao_casa, COR_DO_TESTE_16, M1, M3, linear_color"
---

# Sessão 2026-11-10-10 — Lote K2, LOWs do Lote K

- `rota: c` (só teste e doc, sem código de produção) — Sonnet 5.5 (Medium) inline no Antigravity.
- Removidos de `tests/test_linear_hdr.c`: `razao_casa` e o check T-K1 de R/G (derivado de R e G ±TOL, que `ok_px` já confere) e o check `[16,16,16] = [8,8,8]` (com `COR_DO_TESTE_16`). Comentários atualizados.
- `PLANO_VFX.md` (fase H, "Teto C-H1-03"): nota de que o acúmulo aditivo também vira Inf (encode: 1) e de que blend alfa sobre Inf não tem teste nem medição em WebGL.
- Fora do K2: o terceiro LOW (blend alfa sobre Inf em WebGL) segue sem cobertura; fica só documentado.

## Prova por mutante (teste enxuto, `ctest -R linear_(hdr|color|post|parse)`)

Mutantes em `src/vfx_material3d.c`, revertidos depois (`git diff src` vazio).

| Mutante | linear_hdr | linear_color | Resultado |
| :--- | :--- | :--- | :--- |
| M1 sem clamp 8 | passa | FALHA | morto por linear_color |
| M2 `VFX_TINT_MAX` 1024 | FALHA | FALHA | morto |
| M3 sem teto | passa | FALHA | morto por linear_color (R7) |
| M4 sem 2a conversão | FALHA | FALHA | morto |

- [measured] Nenhum mutante sobrevive à suíte. M2 e M4 continuam mortos dentro de `linear_hdr` sem o check de R/G.
- [measured] Custo assumido: M1 e M3 deixam de ser mortos por `linear_hdr` isolado; só `linear_color` os pega. O M3 já passava em `linear_hdr` antes (o checker do Lote K já dizia que só o R7 o separa). O M1 era pego pelo `[16]=[8]` removido.

## Portão

- [measured] `cmake --workflow --preset desktop`: 82/82, exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas.
