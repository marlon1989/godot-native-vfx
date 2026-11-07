---
workstream_id: costuras-maquinas-estado
terminal_state: ended (unanswered_question)
from_agent: claude-opus-5-5
consolidated_by: agent (claude-haiku-5-5, /compact)
updated_at: 2026-11-07
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" policy="offer_not_claim" terminal_state="ended (unanswered_question)">
Notice (`offer_not_claim`): bastão da workstream `costuras-maquinas-estado`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
Lote fechado = uma linha; spec, checker e `RED` ficam na sessão (`.ai/_rules/teto-do-bastao-ed185fde.md`). Textos de D e F e a tabela M1–M13: `.ai/sessions/2026-11-07-09-reflect-e-teto.md`.
- [x] Lote B/M1 — `andarHistorico` usa `emAbertura.efeito` — `c9516d1` — `.ai/sessions/2026-11-07-04-costuras-lote-b.md`
- [x] Lote C/M4 — `pointercancel` na curva e no gradiente — `5c735ce` — `.ai/sessions/2026-11-07-05-costuras-lote-c.md`
- [x] Lote D/M2 — fila em `mudar()` (`081015e`), LOWs (`a6d976a`), item 1 `adicionar` (`e7bd579`), item 2 viva em voo (`fde538d`) — `.ai/sessions/2026-11-07-09-reflect-e-teto.md`
- [x] Lote F/M9 — alvo float degradado em `vfx_last_error` — `0661834` — `.ai/sessions/2026-11-07-09-reflect-e-teto.md`
- [x] Lote G — `efeitoDoPainel`, painel defasado — `e466dda` — `.ai/sessions/2026-11-07-06-lote-g-painel-defasado.md`
- [x] Lote H — `remontarPainel` no restauro que falha — `3b3db03` — `.ai/sessions/2026-11-07-07-lote-h-restauro-painel.md`
- [x] Lote I (H-LOW) — C5/C6, uma remontagem no restauro que dá certo — `5f62f8c` — `.ai/sessions/2026-11-07-08-lote-i-hlow.md`
- Lote E removido (nenhuma costura confirmada). M2b corrigida em `081015e`; M5 sem bug.
- [measured] portão após `5f62f8c`: desktop 68/68, web 1/1, exit 0; check_rules 0.
- Memória: `/reflect` em `c7663bb` (teto do bastão, checker `js` em high, gotcha do graphify).

## 2. Trabalho In-Flight & Métricas
- Nenhum lote em voo. Próximo: após `/clear` e `/add` do usuário, perguntar se o G0 vira o próximo lote e apresentar a spec antes de despachar.
- Costuras confirmadas lendo o arquivo (`.ai/gotchas/graphify-nao-modela-variaveis.md`).
- Campos de estado de `app.js`: `efeito`/`salvo`/`ARQUIVO` (:5), `selecionada` (:6), `geracao` (:7), `emAbertura` (:8), `pendente`/`fechamento` (:9), `efeitoDoPainel` (:10), `filaDeEdicoes` (:90), `vivasEmVoo` (:93); em `painel.js`, `sec.open` × `selecionada` (:40-44).

### Candidatas ao próximo lote (2026-11-07, só leitura)
| Candidata | Máquinas (arquivo:linha) | `touches` | Risco | Depende de | Checker |
|---|---|---|---|---|---|
| G0: extração de `app.js` (468 L) | bloco coeso, ex.: histórico e fila `:88-218` → `web/edicao.js`; sem comportamento, o portão é a prova | 2 + CMake se houver teste | baixo | nada | checker |
| G1: `novo()` sem checar `aplicar` | `app.js:296` × guarda `:98` (`efeitoDoPainel` fica no anterior: edições somem) | 2 | UI | G0 | checker |
| G2: `aoMudarEmDisco` shaders sem `catch` | `app.js:343-347` (404 lança, `montarPainel` não roda) | 2 | UI + SSE | G0 | checker |
| G3: `deslocar`/`remover` mudam `selecionada` antes | `app.js:391`, `:395` × guarda `:98` e restauro `:119`; `painel.js:40-44` | 2 | UI | G0 | checker |
| G4: edição na fila muta o efeito de um `abrir` posterior | `mudar` checa a guarda ao enfileirar (`:98`), `mudarAgora` roda depois sem `geracao` (`:104-107`) | 2-3 | concorrente | G0 | checker (high) |
| G5: `abrir(c)` sobre `abrir(b)` | `anterior.efeito = b` em `:241`; `emAbertura` `:252` | 2-3 | concorrente + persistido (`salvo`/`ARQUIVO`) | G0, junto de G4 | checker (high) |
| D-item2 residual | `fecharNaFila` sem `.catch` (`:155`); `deslocar`/`remover` = G3; `mudarAgora` sem `geracao` = G4 | 1-2 | concorrente | junto de G4 | checker |
- Ordem recomendada: (1) G0; (2) G1+G2; (3) G3; (4) G4+G5+D-item2, por último e com o checker em high.

## 3. Próximos Passos & Instruções Condicionais
### Pendências abertas (fora da spec, sem correção)
- [ ] Do item 2 do Lote D: painel defasado em edição estrutural em voo (o resto está em G3, G4 e D-item2).
- [ ] Do Lote B (fora da spec até decisão): dois `abrir()` com desfazer no meio; `irPara` superado por `irPara` recusado; `importarGodot` recusado com `abrir()` dentro do `aplicar`; `salvar()` na janela transitória do `irPara`.
- [ ] LOWs do checker do Lote C (pré-existentes; decidir com o usuário): `contextmenu` apagar parada, ou `cor`/`alfa` mudar, no meio de um arrasto já chama `aoMudar`, e um cancel depois restaura `ed.antes` anterior (`web/curva.js:68-74`, `web/gradiente.js:77-91`); segundo `pointerdown` de botão 0 durante o arrasto sobrescreve `ed.antes` (multitoque); sem teste do cancel após clicar num ponto existente.
- [ ] Gradiente com 16 paradas (`MAX` em `paradas.js`): clique longe dos marcadores faz `adicionar()` devolver a mesma lista, `findIndex` dar -1, `ed.sel = ed.i = -1` e `sincronizarGradiente` ler `ed.p[-1][1]` (TypeError). Lido no código, não reproduzido.
- [ ] Lote F: não verificado em WebGL2 real sem `EXT_color_buffer_float` (só gancho forçado no desktop). Lote G: não verificado em navegador real.
- Nota: `node --test tests/test_low_c.js` só passa com `VFX_PARSE_CHECK=build/desktop/parse_check.exe` definido, como o ctest.

### Decisões do usuário (2026-11-07)
- M7: manter o shader antigo desenhando enquanto o novo tem erro.
- M9: o fallback para 8 bits (e o glow desligado) deve avisar o usuário na barra de erro.
- M10: falha de carga memorizada fica até o próximo `vfx_load_json`.
- M3: manter a espera de dois quadros (atalho documentado).

### Regras desta workstream (instrução do usuário)
- Spec declarada por lote; cada costura vira um critério com um teste que a reproduz e falha antes da correção.
- Não transformar as máquinas implícitas em explícitas (enums, classes de estado): corrigir só a costura.
- `checker-critical` nos lotes de runtime C e shaders (F; E se voltar); `checker` nos demais.
- Teto de 3 rodadas, triagem dentro/fora, commit só após APPROVE, push só com o usuário.
- Fim de cada lote: `/compact`, depois parar e pedir `/clear` e `/add`.
- Modelos pela tabela de `.ai/_rules/model-routing.md`; achado fora da spec ou causado pela correção anterior: parar e perguntar.

### Pendências do usuário (não viram lote)
- [ ] Remoto: nenhum configurado (`git remote -v` vazio); branch `gemini`; `master` é ancestral; não existe `main`. Configurar e enviar só quando o usuário indicar o destino.
- [ ] Licença dos assets: **GAP_VFX_BeginnerCourse** (`sprites/demo/`, 71 arquivos fora do GPUTrail) sem licença, URL nem origem; `shaders/godot_dissolve.fs` e `godot_scroll.fs` derivam dele. cJSON e GPUTrail são MIT. Decisão do usuário.

### Backlog herdado (fora desta workstream)
- [ ] Faíscas 3D: cobertura de rastros sem teste; conferência visual do web.
- [ ] Projectile sem referência do Godot; trail3d sem linearização.
- [ ] Importador não segue `instance=`.
- [ ] Conferir a barra da timeline cortada em `end`.
- [ ] LOWs do Lote E antigo: testes do #12 não conferem `h.carregados`; `await` inútil em `tests/test_low_c.js`.
- [ ] `test_reload.c`: nenhum teste afirma que `vfx_load_json` MANTÉM o frame quando B é mais longo.
- [ ] Rode a ampliação quando o link web gerar outro `.js` de runtime: regex de limpeza do `CMakeLists.txt` para `/index(\.[a-z]+)?\.js$` e subteste em `tests/wasm_paridade.js`.
- [ ] Rode a ampliação quando `web/shell.html` usar `SRC=` maiúsculo, `src` sem aspas ou `<script>` em comentário: regex de `scripts_carregados` (`tests/test_exports.py`).

## 4. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`.
- **Preview web:** `.claude/launch.json`, configuração `vfx-web`.
- **Testes de GPU:** `vfx_seek(0)` depois do load (`.ai/gotchas/load-json-mantem-frame.md`). **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- COMMIT: 3b3db03 (Lote H, remontarPainel); FILES: web/app.js, tests/test_fila_painel.js
- RESULT (após 3b3db03, medido pelo orquestrador): "100% tests passed out of 68", "desktop exit 0", "100% tests passed out of 1", "web exit 0"; check_rules "0 violações, 0 exceções usadas"
- RED (checker, app.js do HEAD): "pass 20", "fail 4" (C1, C2, C3, C4); C1 "o último montarPainel é do efeito restaurado"; C3 "0 !== 7"; C4 "1 !== -1"
- COMMIT: 5f62f8c (Lote I, C5/C6 restauro que dá certo); FILES: tests/test_fila_painel.js
- RESULT (após 5f62f8c, medido pelo orquestrador): "100% tests passed out of 68", "desktop exit=0", "100% tests passed out of 1", "web exit=0"; check_rules "0 violações, 0 exceções usadas"
- RED (checker rodada 2): restauro em 404 "AssertionError: o restauro chegou ao runtime" actual 0 expected 1 (C5), actual 1 expected 2 (C6); mutantes A/B "actual: 2, expected: 1"
- COMMIT: c7663bb (/reflect: teto do bastão, model-routing, gotcha do graphify)
</verbatim_residue>
