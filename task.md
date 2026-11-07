---
workstream_id: costuras-maquinas-estado
terminal_state: ended (unanswered_question)
from_agent: claude-haiku-5-5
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
- [x] Lote D/M2 — fila em `mudar()` (`081015e`), LOWs (`a6d976a`), `adicionar` (`e7bd579`), viva em voo (`fde538d`) — `.ai/sessions/2026-11-07-09-reflect-e-teto.md`
- [x] Lote F/M9 — alvo float degradado em `vfx_last_error` — `0661834` — `.ai/sessions/2026-11-07-09-reflect-e-teto.md`
- [x] Lote G — `efeitoDoPainel`, painel defasado — `e466dda` — `.ai/sessions/2026-11-07-06-lote-g-painel-defasado.md`
- [x] Lote H — `remontarPainel` no restauro que falha — `3b3db03` — `.ai/sessions/2026-11-07-07-lote-h-restauro-painel.md`
- [x] Lote I (H-LOW) — C5/C6, uma remontagem no restauro que dá certo — `5f62f8c` — `.ai/sessions/2026-11-07-08-lote-i-hlow.md`
- [x] Lote G0 (MS) — `geracaoShaders` → `web/carga_shaders.js` — `f461840` — `.ai/sessions/2026-11-07-10-lote-g0-shaders.md`
- [x] Lote G0b (MV) — `pendente`, `fechamento`, `antesDaEdicaoViva`, `fecharEdicaoViva` → `web/edicao_viva.js` — `8120cb2` — `.ai/sessions/2026-11-07-11-lote-g0b-edicao-viva.md`
- [measured] portão após `8120cb2`: desktop 70/70 exit 0; web 1/1 exit 0; check_rules 0 violações. Medido antes dos ajustes de comentário; MV 61/61 depois deles (com `VFX_PARSE_CHECK`).
- Lote E removido (nenhuma costura confirmada). M2b corrigida em `081015e`; M5 sem bug.
- Memória: `/reflect` em `c7663bb`; `/compact` deste lote (commit de memória a seguir).

## 2. Trabalho In-Flight & Métricas
- Nenhum lote em voo. Próximo: G0c (MH, histórico), apresentar a spec no mesmo molde do G0b e esperar aprovação. Molde: C1 caracterização antes (rota `oraculo`), C2 extração (rota `js`, `checker` Sonnet high), harnesses só ganham o arquivo na lista.
- Linhas do inventário abaixo são do `app.js` de `5ed5b23`; depois de `f461840` e `8120cb2` o arquivo tem ~427 linhas. Reconferir antes de cada spec.
- Inventário pelo graphify só achou funções (gotcha confirmado); estado lido em `web/app.js` completo.

### Inventário das máquinas de `app.js` (2026-11-07, só leitura)
| Máq. | Estado e valores | Transições (gatilho :linha) | Lê | Testes que cobrem |
|---|---|---|---|---|
| MS shaders | `geracaoShaders` contador (movido para `carga_shaders.js`) | ++ `carregarShaders`, de `aplicar(true)`, `aoMudarEmDisco` | `carregarShaders` | `test_maquina_shaders.js`, `test_low_c.js` |
| MA abertura | `geracao` (:7) contador; `emAbertura` (:8) null/{minha,efeito,salvo,arquivo,selecionada}; `ARQUIVO`/`salvo` (:5) | `geracao`++ `abrir`, `irPara`, `novo`; `emAbertura` null→anterior em `abrir`, →null em `abrir`/`irPara` | `abrir`, `irPara`, `andarAgora` | `test_low_c.js` (#12, D1, D2, Lote B) |
| MV edição viva | `pendente`, `fechamento` (movidos para `web/edicao_viva.js`) | null→texto `antesDaEdicaoViva` (`editarLeve`, `painel.js`); →null `fecharEdicaoViva` (`editar`, `fecharNaFila`, `andarAgora`), `limparHistorico`; →antes `mudarAgora` | `mudarAgora`, `fecharEdicaoViva`, `painel.js` | `test_edicao_viva.js` (C1), `test_fila_painel.js`, `test_low_c.js` |
| MF fila | `filaDeEdicoes` (:~66) promessa; `vivasEmVoo` (:~69) null/[] | fila += `mudar`, `fecharNaFila`, `andarHistorico`; vivas null→[] `mudarAgora`, push `guardarViva`, →null | `mudarAgora`, `guardarViva` | `test_low_c.js`; `test_fila_painel.js` |
| MH histórico | `historico` (:9) pilhas; `ocupadoHistorico` (:9) bool | empilha `fecharEdicaoViva`, `editar`; anda `andarAgora`; zera `limparHistorico`; ocupado false→true/→false em `andarHistorico` | `andarAgora` | `test_editor.js`; `test_low_c.js`; `test_fila_painel.js` |
| MP painel | `efeitoDoPainel` (:10) null/obj; `selecionada` (:6) -1/i | painel ← `remontarPainel`; seleção em várias funções | `mudar`, `fecharEdicaoViva`, `painel.js`, `timeline.js` | `test_fila_painel.js` C1-C9; `test_editor.js` |
| MT reprodução | `tocando` (:5) bool | false `pausar`; true `alternar` | `acoesDaTimeline.tocando`, `acompanharQuadro` | nenhum encontrado |

### Lotes de extração (uma máquina por lote; ordem proposta)
- G0 = MS → `web/carga_shaders.js`: FECHADO em `f461840`.
- G0b = MV → `web/edicao_viva.js`: FECHADO em `8120cb2`.
- G0c = MH; G0d = MF; G0e = MA (fluxo de arquivo: checker-critical). MP e MT ficam em `app.js` (pequenas, lidas por painel/timeline).
- Correções G1–G5 só depois da extração da máquina que tocam.

### Candidatas de correção (2026-11-07, só leitura)
| Candidata | Máquinas | `touches` | Risco | Depende de | Checker |
|---|---|---|---|---|---|
| G1: `novo()` sem checar `aplicar` | `app.js` `novo` × guarda de `mudar` (`efeitoDoPainel` fica no anterior: edições somem) | 2 | UI | G0 | checker |
| G2: `aoMudarEmDisco` shaders sem `catch` | `app.js` `aoMudarEmDisco` (404 lança, `montarPainel` não roda) | 2 | UI + SSE | G0 | checker |
| G3: `deslocar`/`remover` mudam `selecionada` antes | `app.js` `acoesDaTimeline`; `painel.js` | 2 | UI | G0 | checker |
| G4: edição na fila muta o efeito de um `abrir` posterior | `mudar` checa a guarda ao enfileirar, `mudarAgora` roda depois sem `geracao` | 2-3 | concorrente | G0 | checker (high) |
| G5: `abrir(c)` sobre `abrir(b)` | `anterior.efeito = b` em `abrir`; `emAbertura` | 2-3 | concorrente + persistido (`salvo`/`ARQUIVO`) | G0, junto de G4 | checker (high) |
| D-item2 residual | `fecharNaFila` sem `.catch`; `deslocar`/`remover` = G3; `mudarAgora` sem `geracao` = G4 | 1-2 | concorrente | junto de G4 | checker |
- Ordem recomendada: (1) G0 e G0b feitos; (2) G0c, G0d, G0e; (3) G1+G2; (4) G3; (5) G4+G5+D-item2, por último e com o checker em high.
- Nota (G0b, checker): `limparHistorico` muta `fechamento` e `pendente` por globais de outro arquivo; um reset exposto por `edicao_viva.js` seria mais limpo. Fora da spec "só mover"; candidato a correção junto de G4.

## 3. Próximos Passos & Instruções Condicionais
### Pendências abertas (fora da spec, sem correção)
- [ ] Do item 2 do Lote D: painel defasado em edição estrutural em voo (o resto está em G3, G4 e D-item2).
- [ ] Do Lote B (fora da spec até decisão): dois `abrir()` com desfazer no meio; `irPara` superado por `irPara` recusado; `importarGodot` recusado com `abrir()` dentro do `aplicar`; `salvar()` na janela transitória do `irPara`.
- [ ] LOWs do checker do Lote C (pré-existentes; decidir com o usuário): `contextmenu` apagar parada, ou `cor`/`alfa` mudar, no meio de um arrasto já chama `aoMudar`, e um cancel depois restaura `ed.antes` anterior (`web/curva.js`, `web/gradiente.js`); segundo `pointerdown` de botão 0 durante o arrasto sobrescreve `ed.antes` (multitoque); sem teste do cancel após clicar num ponto existente.
- [ ] Gradiente com 16 paradas (`MAX` em `paradas.js`): clique longe dos marcadores faz `adicionar()` devolver a mesma lista, `findIndex` dar -1, `ed.sel = ed.i = -1` e `sincronizarGradiente` ler `ed.p[-1][1]` (TypeError). Lido no código, não reproduzido.
- [ ] Lote F: não verificado em WebGL2 real sem `EXT_color_buffer_float` (só gancho forçado no desktop). Lote G: não verificado em navegador real.
- [ ] Lote G0b: CRLF avisado pelo git nos arquivos commitados; política de fim de linha do repo não verificada.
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
- COMMIT: 8120cb2 (Lote G0b, extração MV para web/edicao_viva.js); FILES: web/edicao_viva.js, web/app.js, web/shell.html, tests/test_edicao_viva.js, tests/test_fila_painel.js, tests/test_low_c.js
- RESULT (após 8120cb2, medido pelo orquestrador): "100% tests passed out of 70", "desktop exit=0", "100% tests passed out of 1", "web exit=0"; check_rules "0 violações, 0 exceções usadas"
- RESULT (MV após os ajustes de comentário): "ℹ tests 61", "ℹ pass 61", "ℹ fail 0" com VFX_PARSE_CHECK=build/desktop/parse_check.exe
- HASH C1: 979620d84bf96eb3af996ac87017c7109bd5ef70956241e857e14f8f3b865cb1 tests/test_edicao_viva.js (após a inclusão na lista do harness e o ajuste do comentário de cabeçalho)
- HASH C1 (anterior, pré-lista): 2cfb594e16db9ac976ac510e2dc3c201ea6a707627ee041177e0e71a8cbea376
- COMMIT: f461840 (Lote G0); HASH C1 de MS: 300430cc6ec7e6db271fc4a96bbd347533742a5d2e6d0bdd825dd2e160cf82f0 tests/test_maquina_shaders.js
- COMMIT: 3b3db03 (Lote H); RESULT: desktop 68/68, web 1/1, exit 0
- COMMIT: 5f62f8c (Lote I); RESULT: desktop 68/68, web 1/1, exit 0
</verbatim_residue>
