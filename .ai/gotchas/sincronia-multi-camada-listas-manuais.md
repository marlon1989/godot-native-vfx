---
type: Gotcha
title: "Invariante de sincronia multi-camada: tipo novo fica fora das listas manuais"
tier: semantic
abstract: "Tipo de camada ou campo 3D novo entra no parser C e fica fora das listas manuais (CSS, SCHEMA, TYPES/EFFECTS, JS); o teste de contrato deve derivar a lista do parser."
summary: "Em 2026-11-12-07 o CSS de web/shell.html não cobria particles3d/trail3d; em -08 os dois faltavam no SCHEMA e length_seconds sombreava length. Correção: teste que lê os tipos de src/vfx_json.c em vez de lista manual."
applies_to: [c, javascript, css, python]
paths: ["src/vfx_json.c", "src/vfx_json3d.c", "src/vfx_params.c", "web/shell.html", "web/painel.js", "web/timeline.js", "web/godot_import.js", "tests/test_exports.py", "tests/test_set_param.c"]
enforced_by: none
evidence_count: 2
supporting_sessions: [2026-11-12-07, 2026-11-12-08]
valid_from: 2026-11-12T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: []
cites: [_rules/test-policy.md, gotchas/falso-positivo-sem-mutante-morto.md]
cited_by: []
---

# Invariante de sincronia multi-camada: tipo novo fica fora das listas manuais

**Sintoma:** o tipo de camada carrega e desenha, mas uma superfície vizinha o ignora sem erro. Em 2026-11-12-07, `particles3d` e `trail3d` importados ficavam com texto preto sobre fundo escuro no painel e na timeline (faltava `background` em `web/shell.html`). Em 2026-11-12-08, os mesmos dois tipos não tinham slider (faltavam em `SCHEMA`, `find_slot` e `min_le_max` de `src/vfx_params.c`), e editar `length` de um `trail3d` importado não sobrevivia à recarga.

**Causa:** a lista de tipos tem uma fonte só, a cadeia `strcmp(type, "...")` de `src/vfx_json.c` (8 tipos), mas cada camada da ferramenta guarda uma cópia manual. Nada falha quando o parser ganha um tipo e a cópia não. Com campo é igual: `src/vfx_json3d.c` prefere `length_seconds` a `length`, `web/godot_import.js` grava `length_seconds`, e o painel editava só `length`.

## Onde vivem as cópias

| Superfície | Arquivo | Guarda atual |
|---|---|---|
| Cor no painel e na timeline | `web/shell.html` | `test_toda_camada_tem_fundo_no_painel_e_timeline` em `tests/test_exports.py` extrai os tipos de `src/vfx_json.c` por regex (`22f6d17`) |
| Sliders do esquema | `SCHEMA`, `find_slot`, `min_le_max` em `src/vfx_params.c` | `tests/test_set_param.c` com os 7 tipos do `SCHEMA` (`8836515`) |
| Campo sombreado | `definirCaminho` em `web/painel.js` apaga `length_seconds` ao editar `length` | `tests/test_palco_tira.js` (`8836515`) |
| Seletor de camada nova | `TIPOS_DE_CAMADA` em `web/timeline.js` | `test_timeline_cobre_tipos_do_parser` em `tests/test_exports.py` (`e73c44f`) |
| Dicas de unidade | `DICAS` e `DICAS_3D` em `web/painel.js` | `test_schema_tem_dica_no_painel` em `tests/test_exports.py` (`e73c44f`) |

## Como aplicar

1. Ao acrescentar tipo de camada ou campo no parser, rode `grep -rn "<tipo vizinho>" src web tests` e trate cada lista achada como parte do lote.
2. O teste de contrato deriva a lista da fonte (`src/vfx_json.c` ou `vfx_schema_json()`) e a cruza com a cópia; lista manual dos dois lados só prova que as duas cópias concordam entre si.
3. Campo com dois nomes para o mesmo valor: a edição apaga o nome que o parser prefere e o teste recarrega o JSON para conferir.
4. O mutante da prova remove o tipo de uma cópia só e o teste tem de morrer sozinho.

## Lacunas fechadas

- `tests/test_set_param.c` (`8836515`): `TYPES` cobre os 7 tipos do `SCHEMA` (incluindo `screen`) e `test_schema` valida `cJSON_GetArraySize(schema) == TYPE_COUNT`.
- `web/timeline.js` (`e73c44f`): `TIPOS_DE_CAMADA` lista os 8 tipos (incluindo `particles3d` e `trail3d`) e `test_timeline_cobre_tipos_do_parser` deriva a lista de `src/vfx_json.c`.
- `web/painel.js` (`e73c44f`): `test_schema_tem_dica_no_painel` deriva os caminhos-base de `src/vfx_params.c` e exige entrada em `DICAS`; `DICAS_3D` diferencia unidades `m/s` e `m/s²` em `particles3d`.
