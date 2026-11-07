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
- Workstream anterior `pendencias-pos-lows` `completed`: Lotes A (`437df5a`, faíscas 3D) e B (`bafc0b2`, `abrir()` em voo); memória em `69f3a08`. Detalhes em `.ai/sessions/2026-11-07-02-faiscas-3d.md` e `.ai/sessions/2026-11-07-03-lote-b-abrir.md`.
- [reported] Portão após `bafc0b2`: desktop 65/65, web 1/1, check_rules 0 (rodado pelo maker e pelo checker-critical).
- Lote C (M4) fechado em `5c735ce`: `pointercancel` encerra o arrasto da curva e do gradiente. Detalhes em `.ai/sessions/2026-11-07-05-costuras-lote-c.md`.

## 2. Trabalho In-Flight & Métricas
- 2026-11-07: verificação (só leitura) de um mapa de 13 máquinas de estado implícitas, feito por outro agente e tratado como hipótese. O graphify localizou as funções, mas não modela variáveis (`path "vfx_seek" "paused"`: nó inexistente); toda costura foi confirmada lendo o arquivo. Nenhum código editado.
- Lotes B, C, D, F, G (`e466dda`), H (`3b3db03`) e I (`5f62f8c`) fechados; sem push. Próximo: após `/clear` e `/add` do usuário, perguntar se o G0 (ou outra candidata da tabela abaixo) vira o próximo lote e apresentar a spec antes de despachar.

### Comparação das candidatas ao próximo lote (2026-11-07, só leitura)
- graphify `update .` (2206 nós, 89 comunidades). As 3 consultas não acham campos de estado (a DFS caiu em `tests/test_screen.c`); `efeitoDoPainel` não é nó, então `path` até os campos não fecha. Todo ponto abaixo foi confirmado lendo `web/app.js` (468 linhas) e `web/painel.js`.
- Campos de estado de `app.js`: `efeito`/`salvo`/`ARQUIVO` (:5), `selecionada` (:6), `geracao` (:7), `emAbertura` (:8), `pendente`/`fechamento` (:9), `efeitoDoPainel` (:10), `filaDeEdicoes` (:90), `vivasEmVoo` (:93); em `painel.js`, `sec.open` × `selecionada` (:40-44).

| Candidata | Máquinas (arquivo:linha) | `touches` | Risco | Depende de | Checker |
|---|---|---|---|---|---|
| H-LOW (remontagem dupla sem teste) | `remontarPainel` `app.js:65-70`, chamadas `:81`, `:124`, `:193` | 1 (`tests/test_fila_painel.js`, 434 L) | baixo; só teste | nada | checker |
| G1: `novo()` sem checar `aplicar` | `app.js:296` × guarda `:98` (`efeitoDoPainel` fica no anterior: edições somem) | 2 (app.js + teste) | UI | G0 (app.js > 450) | checker |
| G2: `aoMudarEmDisco` shaders sem `catch` | `app.js:343-347` (404 lança, `montarPainel` não roda) | 2 | UI + SSE | G0 | checker |
| G3: `deslocar`/`remover` mudam `selecionada` antes | `app.js:391`, `:395` × guarda `:98` e restauro `:119`; `painel.js:40-44` | 2 | UI | G0 | checker |
| G4: edição na fila muta o efeito de um `abrir` posterior | `mudar` checa a guarda ao enfileirar (`:98`), `mudarAgora` roda depois sem `geracao` (`:104-107`) | 2-3 | concorrente | G0 | checker (high) |
| G5: `abrir(c)` sobre `abrir(b)` | `anterior.efeito = b` em `:241`; `emAbertura` `:252` | 2-3 | concorrente + persistido (`salvo`/`ARQUIVO`) | G0, junto de G4 | checker (high) |
| D-item2 residual | `fecharNaFila` sem `.catch` (`:155`); `deslocar`/`remover` = G3; `mudarAgora` sem `geracao` = G4 | 1-2 | concorrente (fila envenenada só se `fecharEdicaoViva` lançar) | junto de G4 | checker |
| M2b | já corrigida em `081015e` (`andarHistorico` na fila, `:200-218`) | 0 | — | — | nenhum lote |
| M5 | `secaoDaCamada` `painel.js:37-47`: `ontoggle` com guarda `:43`; sem bug reproduzido. A divergência real de `selecionada` é G3 | 0 | — | — | nenhum lote |

- G0 (pré-requisito): `app.js` com 468 linhas (limite de extração 450, teto 500): extrair um bloco coeso (ex.: histórico e fila, `:88-218`) para `web/edicao.js` antes de G1–G5. É mudança sem comportamento; o portão é a prova.
- Ordem recomendada: (1) H-LOW, sem tocar em `app.js`; (2) G0, a extração; (3) G1+G2, caminhos de falha simples; (4) G3; (5) G4+G5+D-item2, o lote concorrente, por último e com o checker em high. M2b e M5 ficam fora.
- Escolha do usuário (2026-11-07): **H-LOW primeiro**.

### Lote I — H-LOW — FECHADO em `5f62f8c` — `rota: oraculo` descida um nível (regra 3: um arquivo, só teste): maker Sonnet high, checker Sonnet high
- Resultado: C5 (`mudarAgora`) e C6 (`irPara`) no fim de `tests/test_fila_painel.js` (473 linhas). Checker: REJECT rodada 1 (MEDIUM dentro: com o restauro em 404 os testes também passavam, porque o fallback dá a mesma contagem; corrigido afirmando a contagem de `vfx_load_json`), APPROVE rodada 2. LOW aceito: os nomes C5/C6 repetem os do "painel defasado".
- [reported] checker: node 26/26 no HEAD; restauro em 404 → `pass 24 / fail 2`; mutante A (`:124`) e B (`:193`) → `pass 25 / fail 1` cada. [measured] orquestrador: desktop 68/68, web 1/1, check_rules 0, exit 0.
- Próximo ofertado (após `/clear` e `/add`): perguntar ao usuário se o próximo lote é o G0 (extração de `app.js`, 468 L); ordem recomendada depois: G1+G2, G3, G4+G5+D-item2.
- Spec original:
- touches: `tests/test_fila_painel.js` (só). Nenhuma mudança em `web/`.
- C1: edição estrutural que falha (shader 404) com restauro que dá certo → `montarPainel` e `montarTimeline` rodam exatamente 1 vez desde o `editar`, e a última é do efeito restaurado (`mudarAgora`, `web/app.js:123-124`).
- C2: desfazer que falha (404) com restauro que dá certo → exatamente 1 vez cada (`irPara`, `web/app.js:192-193`).
- Vermelho exigido: mutante `remontarPainel()` incondicional em `:124` faz C1 falhar; o mesmo em `:193` faz C2 falhar; os dois revertidos (`git diff --quiet web/`). No HEAD C1 e C2 passam (teste de proteção, não de bug).
- Fora da spec: `aplicar` que lança depois de `remontarPainel()` remonta 2x (inofensivo, sem correção).
- Pronto: node do arquivo verde, check_rules 0, portão desktop + web exit 0; arquivo ≤ 500 linhas.

### Resultado da verificação (costuras)
| Máquina | Costura | Situação | Classe |
|---|---|---|---|
| M1 | `abrir()` atropelado em `aplicar` | original corrigida em `bafc0b2` (`irPara`, `web/app.js:136-148`); restam as pendências do Lote B (abaixo) | bug (pendências) |
| M2 | `mudar()` sem mutex | `web/app.js:82-97`: `editar` durante o `await carregarShaders()` de outro; o rollback `efeito = JSON.parse(antes)` apaga a segunda mudança; desfazer no meio lê a pilha antes do `empilharEstado` | bug |
| M3 | `doisQuadros` com aba oculta | não trava: o rAF volta com a aba visível; atalho documentado em `web/app.js:74` | intencional (decisão do usuário) |
| M4 | sem `onpointercancel` | `web/curva.js:82-84`, `web/gradiente.js:103-105` (timeline trata em `web/timeline.js:141`); na curva o ponto criado no `pointerdown` também fica | corrigido em `5c735ce` (Lote C) |
| M6 | `vfx_seek` × `paused`, `tocando` sem fim, play antes do load | não reproduz: pause→seek→play continua do frame buscado (contrato de `src/vfx.h:224`); web e desktop só chamam `vfx_play(1)` (loop), o fim não é alcançável; sem efeito, `duration` 0 e o loop zera o frame | intencional / inalcançável |
| M7 | shader antigo desenha com o erro do novo | `src/vfx_shader.c:207-226`, documentado | intencional (decisão do usuário) |
| M8 | `cerr` de usuário persiste após `vfx_load_json` | `src/vfx_shader.c:127-146` e `:173-178`: descreve o fonte que segue no slot; só aparece se o efeito novo usa o shader | intencional |
| M9 | fallback 8 bits / glow desligado | `src/vfx_screen.c:57-61`, `src/vfx_glow.c:75-79`: só `LOG_ERROR` no console | bug (decisão do usuário: avisar na barra) |
| M10 | falha de carga memorizada | `src/vfx.c:30-51`, `src/vfx_3d.c:72-80`, `src/vfx_material3d.c:229-241`; todo `vfx_load_json` limpa | intencional (decisão do usuário) |
| M11 | capture antes do draw | `src/vfx.c:357`, documentado em `:353`; a web sempre desenha antes, e `web/painel.js:383` mostra "captura falhou" | intencional |
- M5 (`web/painel.js:37-52`, não `app.js`), M12 (no C não há `in_string`/`escape`: `skip_str` pula a string, `src/vfx_json.c:67-85`) e M13 (`server/serve.py`) conferem com o mapa; `MAX_DISCARD` não conferido.

## 3. Próximos Passos & Instruções Condicionais
### Lotes (um por vez, na ordem)
- [x] **Lote B — M1** fechado em `c9516d1` (2026-11-07): `andarHistorico` usa `emAbertura.efeito` como `atual` quando o desfazer supera um `abrir()` gravado; testes `#12 Lote B C1` (mata o mutante sem `atualizarMarcador` em `web/app.js:147`) e `C2` (vermelho no HEAD). Maker Sonnet high, checker Sonnet high, APPROVE na rodada 1. [reported] node 26/26, check_rules 0, portão desktop + web exit 0 (maker e checker).
- [x] **Lote G — viva e painel defasado** fechado em `e466dda` (2026-11-07): `efeitoDoPainel` (gravado no `aplicar(true)`); `fecharEdicaoViva` compara com ele (antes comparava o `pendente` de `a` com `b`); painel defasado (`efeito !== efeitoDoPainel`, abrir/irPara em voo) faz `mudar`/`ajustar`/`enviarUniform` ignorarem a edição; restauros que falham em `mudarAgora`/`irPara` ressincronizam. Testes C1–C9 em `tests/test_fila_painel.js`. Maker Haiku high, checker Sonnet high: rodada 1 APPROVE com MEDIUM causado pela correção (restauro que falha travava edições), corrigido a pedido do usuário; rodada 2 APPROVE. [reported] node 52/52, check_rules 0, desktop 68/68, web 1/1 exit 0 (maker e checker). Não verificado em navegador real.
- [x] **Lote H — restauro que falha remonta o painel** fechado em `3b3db03` (2026-11-07): `remontarPainel()` extraído de `aplicar` (`selecaoValida`, `montarPainel`, `montarTimeline`, `efeitoDoPainel`); `mudarAgora` e `irPara` o chamam quando o `aplicar(true)` de restauro falha (false ou exceção), para as closures do painel não seguirem no objeto antigo. Testes C1–C4 em `tests/test_fila_painel.js`. Maker Haiku high, checker Sonnet high, APPROVE na rodada 1. [reported] vermelho no HEAD 20 pass / 4 fail (C1–C4) e mutantes cobertos por site (checker). [measured] portão desktop 68/68, web 1/1, check_rules 0 (orquestrador). `app.js` 468 linhas, `test_fila_painel.js` 434.
- [x] (fechado no Lote I, `5f62f8c`) LOWs do checker do Lote H (dentro da spec, sem correção): nenhum teste garante que o restauro que dá certo não remonta duas vezes (mutante com `remontarPainel()` incondicional passa 24/24); `aplicar` que lança depois de `remontarPainel()` remonta 2x (inofensivo).
- [ ] Pendências do Lote G (fora da spec, sem correção): `novo()` não checa `aplicar(true)` (se recusar, `efeitoDoPainel` fica no anterior e `mudar` descarta edições em silêncio; lido, não reproduzido); `aoMudarEmDisco` ramo `shaders/` sem `catch` (404 vira rejeição não tratada e `montarPainel` não roda); `deslocar`/`remover` mudam `selecionada` mesmo com a edição ignorada; edição enfileirada antes do `abrir(b)` roda depois e muta `b`; `abrir(c)` superando `abrir(b)` captura `anterior.efeito = b`; `app.js` com 468 linhas (> 450).
- [ ] LOWs do checker do Lote C (fora da spec, pré-existentes; decidir com o usuário): `contextmenu` apagar parada, ou `cor`/`alfa` mudar, no meio de um arrasto já chama `aoMudar`, e um cancel depois restaura `ed.antes` anterior (UI diverge do modelo) (`web/curva.js:68-74`, `web/gradiente.js:77-91`); um segundo `pointerdown` de botão 0 durante o arrasto sobrescreve `ed.antes` (multitoque); sem teste do cancel após clicar num ponto existente.
- [ ] Gradiente com 16 paradas (`MAX` em `paradas.js`): clique longe dos marcadores faz `adicionar()` devolver a mesma lista, `findIndex` dar -1, `ed.sel = ed.i = -1` e `sincronizarGradiente` ler `ed.p[-1][1]` (TypeError). Lido no código, não reproduzido.
- [ ] `tests/test_low_c.js` com 486 linhas (> 450 da regra): a próxima adição extrai os testes de `pointercancel` e seus helpers para `tests/test_gestos.js` e registra no CMake.
- Nota: `node --test tests/test_low_c.js` só passa com `VFX_PARSE_CHECK=build/desktop/parse_check.exe` definido, como o ctest.
- (spec original) **Lote B — M1, pendências do `abrir()` em voo** (`web/app.js`, `tests/test_low_c.js`; checker): teste de ordem oposta ao de `tests/test_low_c.js:352` (o `aplicar` do `abrir()` termina antes do do `irPara`; mata o mutante sem o `atualizarMarcador()` de `web/app.js:147`); desfazer que supera `abrir()` já gravado não empilha o efeito de `b` no refazer de `a` (`web/app.js:164-165`). Fora da spec até decisão: dois `abrir()` com desfazer no meio; `irPara` superado por `irPara` recusado; `importarGodot` recusado com `abrir()` dentro do `aplicar`; `salvar()` na janela transitória do `irPara`.
- [x] **Lote C — gestos, M4** fechado em `5c735ce` (2026-11-07): `onpointercancel` encerra o arrasto sem `aoMudar` e devolve os pontos de antes do `pointerdown` (`ed.antes`); no gradiente também `ed.sel` (`ed.selAntes`) e os controles de cor/alfa (`sincronizarGradiente`), escopo extra aprovado pelo usuário. Maker Haiku high, checker Sonnet high, APPROVE na rodada 1. [measured] node 30/30 com `VFX_PARSE_CHECK`, check_rules 0, portão desktop 65/65 e web 1/1 exit 0 (rodado pelo orquestrador).
- [x] **Lote D — assíncrono web, M2/M2b** fechado em `081015e` (2026-11-07): `mudar()` enfileira edições (`filaDeEdicoes`) e `andarHistorico` espera a fila antes de ler a pilha. Testes C1–C3 em `tests/test_low_c.js`; pointercancel do Lote C movido para `tests/test_gestos.js` (linhas do arquivo: 444 e 94) para respeitar o limite de 500. Checker APPROVE na rodada 1; [measured] portão desktop 66/66 e web 1/1 exit 0, check_rules 0. M3 fora (decisão do usuário).
- [x] LOWs do checker do Lote D em `a6d976a` (2026-11-07): comentário do C1 corrigido; snapshot de `editarLeve` e `editar` dentro da fila; desfazer entra na fila (`andarAgora`). Checker APPROVE na rodada 1; [measured] desktop 66/66, web exit 0, check_rules 0.
- [x] Fora da spec do Lote D, item 1 em `e7bd579` (2026-11-07): `adicionar` seleciona a camada nova mesmo com edição em voo. Checker APPROVE na rodada 1; [measured] desktop 67/67, web exit 0.
- [x] Fora da spec do Lote D, item 2 em `fde538d` (2026-11-07): viva (`ajustar`, `enviarUniform`) em voo de edição estrutural que falha não vaza para o objeto nem para a pilha; `vivasEmVoo` e replay; `fecharNaFila`; `base` capturado depois de `mudanca()`. Checker REJECT na rodada 1 (HIGH: `base` antes de `mudanca`), APPROVE na rodada 2; [measured] desktop 67/67, web exit 0.
- [ ] Pendências do item 2 (fora da spec, sem correção): `deslocar`/`remover` (`web/app.js` ~359-365) com edição em voo; painel defasado em edição estrutural em voo; `mudarAgora` ignora `geracao` (abrir em voo pode ser sobrescrito; já existia no HEAD); `fecharNaFila` sem `.catch`; `app.js` com 456 linhas (limite de extração 450).
- [x] **Lote F — erro visível do runtime, M9** fechado em `0661834` (2026-11-07): cadeia linear sem float e glow sem float aparecem em `vfx_last_error` (depois de `last_error` e do shader); editor reconhece recusa pelo prefixo `set_param(`/`set_uniform(`, não pela barra. Checker-critical: REJECT rodada 1 (HIGH: aviso lido como recusa, corrigido), APPROVE rodada 2 com MEDIUM de prova (teste C3 fechado). [measured] desktop 68/68, web exit 0, check_rules 0. Não verificado: WebGL2 real sem `EXT_color_buffer_float` (só gancho forçado no desktop). M7 fora (decisão do usuário).
- Lote E (transporte do runtime: M6, M11) removido: nenhuma costura confirmada como bug.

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
- COMMIT: 437df5a (Lote A, faíscas 3D), bafc0b2 (Lote B, abrir() em voo), 69f3a08 (/compact)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT (após 437df5a, medido): desktop "100% tests passed out of 65", exit 0; web exit 0; check_rules "0 violações, 0 exceções usadas"
- RESULT (após bafc0b2, reportado pelo checker): desktop "100% tests passed out of 65"; web "100% tests passed out of 1"; node --test tests/test_low_c.js 24/24
- COMMIT: c9516d1 (Lote B/M1, andarHistorico); FILES: web/app.js, tests/test_low_c.js
- RESULT (após c9516d1, reportado pelo checker): node --test tests/test_low_c.js "26 pass, 0 fail"; check_rules 0 violações; portão desktop + web exit 0
- RED (maker): C1 com mutante "actual: [ 'a.json', 'b.json *' ]"; C2 no HEAD "actual: efeito de b.json (duration 90, layers [shader onda])"
- GRAPHIFY: explain localiza funções; path não acha variáveis (`No node matching 'paused' found.`)
- COMMIT: 081015e (Lote D, M2/M2b, fila em mudar()); FILES: web/app.js, tests/test_low_c.js, tests/test_gestos.js (novo)
- RESULT (após 081015e, medido pelo orquestrador): "100% tests passed out of 66" (desktop), "out of 1" (web), exit 0 nos dois; check_rules 0 violações
- RED (checker, HEAD de app.js): C1 actual 60 expected 90; C2 actual 60 expected 30; C3 actual '[1,0]' expected '[0,1]'
- COMMIT: 5c735ce (Lote C, M4, pointercancel); FILES: web/curva.js, web/gradiente.js, tests/test_low_c.js
- COMMAND: VFX_PARSE_CHECK=build/desktop/parse_check.exe node --test tests/test_low_c.js; RESULT (medido, orquestrador): "tests 30", "pass 30", "fail 0"; check_rules "0 violações, 0 exceções usadas"
- RESULT (após 5c735ce, medido): cmake --workflow --preset desktop "100% tests passed out of 65"; --preset web "100% tests passed out of 1"; exit 0 nos dois
- COMMIT: e466dda (Lote G, efeitoDoPainel); FILES: web/app.js, web/painel.js, tests/test_fila_painel.js
- RESULT (após e466dda, reportado pelo checker rodada 2): node "tests 52", "pass 52", "fail 0"; check_rules "0 violações, 0 exceções usadas"; desktop "100% tests passed out of 68"; web "100% tests passed out of 1"
- RED (maker, reportado): C8 e C9 "AssertionError [ERR_ASSERTION]: editar muda o efeito de antes" / "60 !== 77"; C1 "o desfazer não tem o que desfazer"; C4 "o runtime não recebe o parâmetro"; C6 "b intacto"
- COMMIT: 3b3db03 (Lote H, remontarPainel); FILES: web/app.js, tests/test_fila_painel.js
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web; RESULT (após 3b3db03, medido pelo orquestrador): "100% tests passed out of 68", "desktop exit 0", "100% tests passed out of 1", "web exit 0"; check_rules "0 violações, 0 exceções usadas"
- RED (checker, app.js do HEAD): "pass 20", "fail 4" (C1, C2, C3, C4); C1 "o último montarPainel é do efeito restaurado"; C3 "0 !== 7"; C4 "1 !== -1"
- COMMIT: 5f62f8c (Lote I, C5/C6 restauro que dá certo); FILES: tests/test_fila_painel.js
- RESULT (após 5f62f8c, medido pelo orquestrador): "100% tests passed out of 68", "desktop exit=0", "100% tests passed out of 1", "web exit=0"; check_rules "0 violações, 0 exceções usadas"
- RED (checker rodada 2): restauro em 404 "AssertionError: o restauro chegou ao runtime" actual 0 expected 1 (C5), actual 1 expected 2 (C6); mutantes A/B "actual: 2, expected: 1"
- RED (maker, reportado): 4 falhas e 26 passam no HEAD (TypeError cv.onpointercancel is not a function); ampliação do sel: "cor: volta à da parada que estava selecionada antes do pointerdown" actual '#808080' expected '#000000'
</verbatim_residue>
