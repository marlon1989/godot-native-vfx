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
- [x] Lote G0 (MS) — `geracaoShaders` → `web/carga_shaders.js`, C1 `tests/test_maquina_shaders.js` — `f461840` — `.ai/sessions/2026-11-07-10-lote-g0-shaders.md`
- [measured] portão após `f461840`: desktop 69/69, web 1/1, exit 0; check_rules 0.
- Lote E removido (nenhuma costura confirmada). M2b corrigida em `081015e`; M5 sem bug.
- [measured] portão após `5f62f8c`: desktop 68/68, web 1/1, exit 0; check_rules 0.
- Memória: `/reflect` em `c7663bb` (teto do bastão, checker `js` em high, gotcha do graphify).

## 2. Trabalho In-Flight & Métricas
- Nenhum lote em voo. Próximo: após `/clear` e `/add`, apresentar a spec do G0b (MV, edição viva) no mesmo molde do G0 e esperar aprovação. Molde: C1 caracterização antes (rota `oraculo`), C2 extração (rota `refator`), harnesses só ganham o arquivo na lista (opção a), checker recusa mudança no C1 (hash).
- Linhas do inventário abaixo são do `app.js` de `5ed5b23`; depois de `f461840` as linhas ≥ 39 caíram 24 (reconferir antes do G0b).
- Inventário pelo graphify só achou funções (gotcha confirmado); estado lido em `web/app.js` (468 L) completo.

### Inventário das máquinas de `app.js` (2026-11-07, só leitura)
| Máq. | Estado e valores | Transições (gatilho :linha) | Lê | Testes que cobrem |
|---|---|---|---|---|
| MS shaders | `geracaoShaders` (:7) contador | ++ `carregarShaders` :49 (de `aplicar(true)` :75, `aoMudarEmDisco` :344) | `carregarShaders` :55, :58 | `test_low_c.js` :172, :202 |
| MA abertura | `geracao` (:7) contador; `emAbertura` (:8) null/{minha,efeito,salvo,arquivo,selecionada}; `ARQUIVO`/`salvo` (:5) | `geracao`++ `abrir` :241, `irPara` :177, `novo` :291; `emAbertura` null→anterior :252, →null :254, :266, :185 | `abrir` :244-260, `irPara` :176, :182, `andarAgora` :215 | `test_low_c.js` :130-394 (#12, D1, D2, Lote B) |
| MV edição viva | `pendente` (:9) null/texto; `fechamento` (:9) null/timer | null→texto `antesDaEdicaoViva` :143 (`editarLeve`, `painel.js` :224, :361); →null `fecharEdicaoViva` :163 (`editar` :131, `fecharNaFila` :155, `andarAgora` :214), `limparHistorico` :170; →antes `mudarAgora` :120 | `mudarAgora` :108, :120, `fecharEdicaoViva` :162 | `test_fila_painel.js` :74-109, :215-240; `test_low_c.js` :438-464 |
| MF fila | `filaDeEdicoes` (:90) promessa; `vivasEmVoo` (:93) null/[] | fila += `mudar` :99, `fecharNaFila` :155, `andarHistorico` :204; vivas null→[] :106, push `guardarViva` :150, →null :112, :122 | `mudarAgora` :121, `guardarViva` :150 | `test_low_c.js` :396-464; `test_fila_painel.js` :54-109 |
| MH histórico | `historico` (:9) pilhas; `ocupadoHistorico` (:9) bool | empilha :111, :162; anda :217; zera :171; ocupado false→true :202, →false :208 | `andarAgora` :216 | `test_editor.js` :13, :28; `test_low_c.js` :240-394, :407; `test_fila_painel.js` C9, C2/C6 |
| MP painel | `efeitoDoPainel` (:10) null/obj; `selecionada` (:6) -1/i | painel ← `remontarPainel` :69; seleção :66, :251, :264, :295, :336, :371, :391, :395, :402 | `mudar` :98, `fecharEdicaoViva` :162, `painel.js` :40-43, :221, :357, `timeline.js` :188 | `test_fila_painel.js` C1-C9, :54, :65; `test_editor.js` :126, :136 |
| MT reprodução | `tocando` (:5) bool | false `pausar` :365; true `alternar` :382 | `acoesDaTimeline.tocando` :378, `acompanharQuadro` :429 | nenhum encontrado |

### Lotes de extração (uma máquina por lote; ordem proposta)
- G0 = MS → `web/carga_shaders.js`: FECHADO em `f461840`.
- G0b = MV; G0c = MH; G0d = MF; G0e = MA (fluxo de arquivo: checker-critical). MP e MT ficam em `app.js` (pequenas, lidas por painel/timeline).
- Correções G1–G5 só depois da extração da máquina que tocam.

### Candidatas de correção (2026-11-07, só leitura)
| Candidata | Máquinas (arquivo:linha) | `touches` | Risco | Depende de | Checker |
|---|---|---|---|---|---|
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
- COMMIT: f461840 (Lote G0); FILES: web/app.js, web/carga_shaders.js, web/shell.html, tests/test_maquina_shaders.js, tests/test_low_c.js, tests/test_fila_painel.js
- RESULT (após f461840, medido pelo orquestrador): "desktop exit=0", "100% tests passed out of 69", "web exit=0", "100% tests passed out of 1"; check_rules "0 violações, 0 exceções usadas"
- HASH C1: 300430cc6ec7e6db271fc4a96bbd347533742a5d2e6d0bdd825dd2e160cf82f0 tests/test_maquina_shaders.js
</verbatim_residue>
