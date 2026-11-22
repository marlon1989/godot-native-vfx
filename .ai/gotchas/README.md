# `.ai/gotchas/` — Catálogo Completo de Armadilhas

> Referência completa (Tier L1/L2 sob demanda). `.ai/index.md` mantém inline apenas as armadilhas de arquitetura/UI mais recorrentes para economizar prefixo.

## Arquitetura & Testes
- [`falso-positivo-sem-mutante-morto.md`](falso-positivo-sem-mutante-morto.md) — Testes que passam de primeira sem mutante morto isolado são falsos positivos; exigir mutante. (`evidence_count: 9`)
- [`sincronia-multi-camada-listas-manuais.md`](sincronia-multi-camada-listas-manuais.md) — Tipo de camada novo precisa estar em CSS, `SCHEMA`, `TYPES` e JS; teste deriva de `src/vfx_json.c`. (`evidence_count: 2`)
- [`escrita-apos-await-sem-guarda-de-geracao.md`](escrita-apos-await-sem-guarda-de-geracao.md) — Escrita de estado depois de `await` precisa reconferir `geracao`/`documento`. (`evidence_count: 4`)
- [`load-json-mantem-frame.md`](load-json-mantem-frame.md) — `vfx_load_json` não volta ao frame 0; testes dependentes de tempo chamam `vfx_seek(0)`. (`evidence_count: 3`)

## Editor Web & WASM/DOM
- [`emscripten-glfw-window-keydown-ui.md`](emscripten-glfw-window-keydown-ui.md) — `GLFW.onKeydown` no Emscripten bloqueia `Tab`/`Backspace` e vaza `t` fora do canvas; usar `isolarTeclasDoCanvas`. (`evidence_count: 1`)
- [`remontagem-painel-blur-no-tab-e-clique.md`](remontagem-painel-blur-no-tab-e-clique.md) — `remontarPainel` na microtask do `blur`/`change` engole `Tab` e cliques em `<summary>`; adiar com `cliqueAtivo`/`tabAtivo`. (`evidence_count: 1`)
- [`preview-reuses-stale-server.md`](preview-reuses-stale-server.md) — `preview_start` reaproveita servidor antigo; após mudar `serve.py`, reiniciar servidor. (`evidence_count: 1`)

## Oráculo Godot & Seeds
- [`exportador-godot-invariantes-motor-real.md`](exportador-godot-invariantes-motor-real.md) — Testes JS de `.tscn` não pegam bugs de runtime do Godot 4.7.2 (`particle_trails`, `TRANSFORM=EMISSION_TRANSFORM`, `Variant::FLOAT`, `transform_align`); validar no motor real. (`evidence_count: 2`)
- [`mudanca-rng-desloca-testes-seed-unica.md`](mudanca-rng-desloca-testes-seed-unica.md) — Mudança de RNG desloca testes estocásticos de seed única; usar amostra robusta/média `lround` em vez de seed sortuda. (`evidence_count: 2`)
- [`seed-identica-irmao-godot-oraculo.md`](seed-identica-irmao-godot-oraculo.md) — Mesma seed fixa em irmãos `GPUParticles3D` no Godot faz emissores colidirem; variar por filho. (`evidence_count: 1`)
- [`ablacao-remover-layers-desloca-seed.md`](ablacao-remover-layers-desloca-seed.md) — Deletar itens de `layers[]` em ablações desloca o índice de `vfx_layer_seed`; neutralizar mantendo posições. (`evidence_count: 1`)

## Ferramental & Mutantes
- [`bash-heredoc-corrompe-escapes.md`](bash-heredoc-corrompe-escapes.md) — Heredoc Bash pode perder `\n`, `\0` e `\\`; preferir ferramentas estruturadas. (`evidence_count: 1`)
- [`edit-write-cortam-espaco-final.md`](edit-write-cortam-espaco-final.md) — Edit/Write aparam espaço no fim da linha; conferir bytes em mutante de espaço. (`evidence_count: 1`)
- [`graphify-nao-modela-variaveis.md`](graphify-nao-modela-variaveis.md) — `graphify` acha funções, não variáveis/estado; confirmar costuras lendo o arquivo. (`evidence_count: 2`)
- [`restauro-mutante-copy-item-mtime.md`](restauro-mutante-copy-item-mtime.md) — `Copy-Item` preserva mtime antigo e o Ninja pode pular recompilação; atualizar mtime ao restaurar. (`evidence_count: 1`)
