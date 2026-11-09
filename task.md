---
workstream_id: costuras-maquinas-estado
terminal_state: completed
from_agent: claude-haiku-5-5
consolidated_by: agent (claude-haiku-5-5, /compact)
updated_at: 2026-11-09
claim_policy: offer_not_claim
last_commit: 82e836a
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" policy="offer_not_claim" terminal_state="completed">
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
- [x] Lote G0c (MH) — `historico`, `ocupadoHistorico`, `limparHistorico`, `andarHistorico`, `andarAgora` → `web/historico.js` — `ef22da0` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-07-12-lotes-g0c-g0d-j.md`
- [x] Testes MH (lacunas do abrir em voo e do relógio falso) — `0236cda` — checker APPROVE rodada 1 — mesma sessão
- [x] Lote G0d (MF) — `filaDeEdicoes`, `vivasEmVoo`, `mudar`, `mudarAgora`, `guardarViva`, `fecharNaFila` → `web/fila.js` — `f07fbe4` — checker APPROVE rodada 1 — mesma sessão
- [x] Lote J (A1 `.catch` em `fecharNaFila`; A2 `mudanca()` dentro do `try` em `mudarAgora`) — `01b19c4` — checker BLOCK rodada 1 (guarda de `pendente` sem teste), APPROVE rodada 2 — `tests/test_fila_correcoes.js` — mesma sessão
- [x] Lote K (fidelidade de cor, não é costura) — `VFX_TINT_MAX` 1024 → 65504 no shader padrão linear (C-H3-07); T-K1 novo e R7 com alfa 3 — `db020f9` — checker-critical APPROVE rodada 1 — `.ai/sessions/2026-11-08-01-lote-k-teto-tint.md`
- [x] Lote G0e (MA abertura: `geracao`, `emAbertura`, `abrir` → `web/abertura.js`; só movimento) — `05799d2` — checker-critical APPROVE rodada 1 — C1 `tests/test_abertura.js` (8 casos) verde no HEAD antes da extração, hash inalterado depois — `.ai/sessions/2026-11-08-02-lote-g0e-abertura.md`
- [measured] portão após `05799d2` (orquestrador, exit do `rtk err` e do `check_rules`): desktop exit 0; web exit 0; `python tools/check_rules.py` "0 violações, 0 exceções usadas".
- [measured] portão após `db020f9`: `rtk err cmake --workflow --preset desktop` exit 0 e `--preset web` exit 0 (orquestrador); `python tools/check_rules.py` "0 violações, 0 exceções usadas". Aceite: AoE02 quadros 20 e 45 a ±5 do Godot na cor média das faíscas; AoE01 quadro 45 a 9-10.
- [reported] portão após `01b19c4`: desktop 72/72 exit 0; web 1/1 exit 0; check_rules 0 violações. Medido pelo maker e pelo checker; não rodado de novo no `/compact`.
- [reported] portão após `f07fbe4` (G0d): desktop 71/71 exit 0; web 1/1 exit 0; check_rules 0 violações.
- [measured] portão após `8120cb2`: desktop 70/70 exit 0; web 1/1 exit 0; check_rules 0 violações. Medido antes dos ajustes de comentário; MV 61/61 depois deles (com `VFX_PARSE_CHECK`).
- [x] Lote S1 (instrumentação de `tests/test_strip.c`: relatório com tamanhos, IHDR, pixels, count e hash de `sim(0)` e PNGs em `build/desktop`; asserção de bytes intacta) — `f13c66f` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-08-03-lote-s1-strip.md`
- [measured] portão após `f13c66f`: desktop exit 0 (ctest 73/73); web exit 0; check_rules "0 violações, 0 exceções usadas" (orquestrador).
- [x] Lote G1 (`novo()` volta ao estado de antes quando o runtime recusa; testes em `tests/test_novo_restaura.js`) — `84bf0d6` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-08-04-lote-g1-novo.md`
- [x] Lote G2 (SSE de shader com 404: `aoMudarEmDisco` remonta o painel e mostra o erro; teste `G2:` em `tests/test_low_c.js`) — `e88543d` — checker APPROVE rodada 1 — `.ai/sessions/2026-11-08-05-lote-g2-sse-shader.md`
- [x] Lote G3 (`deslocar`/`remover` mudam `selecionada` junto com a edição; `mudarAgora` restaura a seleção de antes) — `6a7ca17` — checker-critical APPROVE rodada 1 (MEDIUM do C4 corrigido) — `.ai/sessions/2026-11-08-06-lote-g3-selecionada.md`
- [x] Lote G4+G5+D-item2 (G4: edição na fila descartada se um abrir trocou o efeito, `documento`; G5: abrir(c) sobre abrir(b) em voo volta ao a e reaplica) — `efac1e5` — checker-critical APPROVE rodada 1 — `.ai/sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md`
- [x] Lote F1+F3+F4 (itens fora da spec do G4+G5: abrir superado em cadeia, novo/importarGodot com edição enfileirada, mudarAgora com abrir em voo; F1b-F1d: irPara em voo, abrir que falha volta ao de antes do abrir) — `83ffe7a` e `7042396` — checker-critical APPROVE rodada 3 (BLOCK nas rodadas 1 e 2, corrigidas) — `.ai/sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md`
- [x] Lote M1 (só testes, rota oraculo: M1-b e M1-c de `importarGodot` e L3 com o `limparHistorico` real, em `tests/test_abertura.js`; o mutante (a) já morria) — NÃO commitado — maker Opus high, checker Sonnet high APPROVE rodada 1 — LOWs: sobrevive `if (minha === geracao) limparHistorico(); emAbertura = null;` (`web/abertura.js:26`, candidato N1) e `M1-c` não isola a asserção do refazer.
- [measured] portão após `6a7ca17` (orquestrador, árvore final): desktop 74/74 exit 0; web 1/1 exit 0; check_rules "0 violações, 0 exceções usadas".
- [reported] portão após `84bf0d6` (maker e checker; não rodado pelo orquestrador no `/compact`): desktop 74/74 exit 0; web exit 0; check_rules 0 violações.
- Lote E removido (nenhuma costura confirmada). M2b corrigida em `081015e`; M5 sem bug.
- Branch: `gemini` apagada (já mesclada); trabalho agora em `master` (fast-forward até `fc8940b`).
- Memória: `/reflect` em `c7663bb`; `/compact` anterior em `fc8940b`; este `/compact` (commit de memória a seguir, não commitado ainda).

## 2. Trabalho In-Flight & Métricas
- Nenhum lote em voo. Lote F1+F3+F4 fechado em `7042396`. Próximo passo: decisão do usuário sobre as pendências abaixo (nenhuma é obrigatória).
- Extrações G0 (MS, MV, MH, MF, MA) fechadas; MP e MT ficam em `app.js`. Regra de checker: `checker` ou `checker-critical` conforme o risco. Molde: C1 caracterização antes (rota `oraculo`), C2 extração (rota `js`), harnesses só ganham o arquivo na lista.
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
- G0c = MH: FECHADO em `ef22da0` (testes em `0236cda`).
- G0d = MF: FECHADO em `f07fbe4`.
- G0e = MA (fluxo de arquivo: checker-critical): FECHADO em `05799d2` (C1 em `tests/test_abertura.js`). MP e MT ficam em `app.js` (pequenas, lidas por painel/timeline).
- Lote J (A1/A2 da fila, antes "D-item2" residual): FECHADO em `01b19c4`.
- Correções G1–G5 só depois da extração da máquina que tocam.

### Candidatas de correção (2026-11-07, só leitura)
| Candidata | Máquinas | `touches` | Risco | Depende de | Checker |
|---|---|---|---|---|---|
| G1 (FEITO `84bf0d6`): `novo()` sem checar `aplicar` | `app.js` `novo` × guarda de `mudar` (`efeitoDoPainel` fica no anterior: edições somem) | 2 | UI | G0 | checker |
| G2: `aoMudarEmDisco` shaders sem `catch` | `app.js` `aoMudarEmDisco` (404 lança, `montarPainel` não roda) | 2 | UI + SSE | G0 | checker |
| G3: `deslocar`/`remover` mudam `selecionada` antes | `app.js` `acoesDaTimeline`; `painel.js` | 2 | UI | G0 | checker |
| G4: edição na fila muta o efeito de um `abrir` posterior | `mudar` checa a guarda ao enfileirar, `mudarAgora` roda depois sem `geracao` | 2-3 | concorrente | G0 | checker (high) |
| G5: `abrir(c)` sobre `abrir(b)` | `anterior.efeito = b` em `abrir`; `emAbertura` | 2-3 | concorrente + persistido (`salvo`/`ARQUIVO`) | G0, junto de G4 | checker (high) |
| D-item2 residual | `fecharNaFila` sem `.catch`; `deslocar`/`remover` = G3; `mudarAgora` sem `geracao` = G4 | 1-2 | concorrente | junto de G4 | checker |
- Ordem recomendada: (1) G0 e G0b feitos; (2) G0c, G0d, G0e; (3) G1 feito (`84bf0d6`) e G2 pendente; (4) G3; (5) G4+G5+D-item2, por último e com o checker em high.
- Nota (G0b, checker): `limparHistorico` muta `fechamento` e `pendente` por globais de outro arquivo; um reset exposto por `edicao_viva.js` seria mais limpo. Fora da spec "só mover"; candidato a correção junto de G4.

## 3. Próximos Passos & Instruções Condicionais
### Próxima ação (condicional)
- [x] Lote G4+G5+D-item2 fechado em `efac1e5`. Itens fora da spec resolvidos em F1+F3+F4 (`83ffe7a`, `7042396`).
- [x] Pendências (a)–(d) após F1+F3+F4, mais `novo()` com abrir em voo (LOW 2 do G1), gradiente/curva com 16 paradas e comentários desatualizados — `0b2e655` (2026-11-09) — checker-critical BLOCK rodada 1 (pilha com irPara superado), APPROVE rodada 2 — [measured] portão desktop 74/74 exit 0, web 1/1 exit 0, check_rules 0 violações; JS 244/244. `andarAgora` anda a pilha pelo estado final; `carregarShaders` superada espera a mais nova (`cargaDeShaders`).
- [x] LOW residual do checker (resolvido em `82e836a`, L3) (`web/historico.js`, fim de `andarAgora`): abrir superador com conteúdo idêntico ao desfeito que já limpou o histórico faria `andarEstado` sobre pilha vazia. Blindagem: checar que `texto` segue no topo. Chance praticamente nula.
- Fim de cada lote: `/compact`, depois parar e pedir `/clear` e `/add`.

### Fidelidade AoE × Godot (2026-11-08, depois do Lote K)
- [ ] Teste `strip` instável (invariante de determinismo): [measured] 0 falhas em cerca de 410 rodadas após o Lote K; causa não achada (descartados: parse, simulação, alvos). S1 (`f13c66f`) faz a próxima falha trazer relatório. S2 (correção) só com essa evidência: GPU ou leitura de pixel leva sincronização; CPU leva a correção do estado. Ver `.ai/sessions/2026-11-08-03-lote-s1-strip.md`.
- [ ] Alcance das faíscas (pontos distantes na explosão): método de 24 seeds de `faiscas.json`.
- [ ] Cilindro: anel duro na boca e vida curta (quadros 27 a 29 a 55-65% do Godot); temporização de ±1 quadro (delay 0,5 s começa no quadro 31 no Godot, 30 no nosso); halo e lâminas (quadros 35 a 60); AoE01 quadro 45 a 9-10 de diferença de cor.
- [ ] LOWs do checker do Lote K: razão R/G do T-K1 e `[16]=[8]` redundantes (`tests/test_linear_hdr.c`); linha sobre Inf no acúmulo aditivo em `PLANO_VFX.md:179`; blend alfa sobre Inf sem cobertura em WebGL.

### Pendências abertas (fora da spec, sem correção)
- [ ] LOWs do checker do Lote G1 (`.ai/sessions/2026-11-08-04-lote-g1-novo.md`): (1) ramo `!restaurou` coberto em `82e836a`; (2) resolvido em `0b2e655`; (3) `montarPainel` stub em `tests/test_novo_restaura.js:52`, aceitável.
- [ ] Grafo `graphify-out` não atualizado: scout anterior viu 77 arquivos mudados; docs e imagens exigem extração semântica; `/graphify . --update` pendente.
- [ ] Do item 2 do Lote D: painel defasado em edição estrutural em voo (o resto está em G4).
- [ ] LOWs do checker-critical do G3: (1) clique de seleção feito durante uma edição em voo que falha é desfeito pelo restauro (`web/fila.js:41`), aceito; (2) espelho de `deslocar`: nenhum mutante novo o pede (medido em `82e836a`), não feito.
- [ ] Fila (Lote J, fechado): `.catch` em `fecharNaFila` e `mudanca()` no `try` resolvidos em `01b19c4`. Restam LOW: `e.message` undefined quando `mudanca` lança algo que não é Error (já existia); a viva fechada por `editar` antes de um throw fica na pilha (já existia).
- [ ] Limpeza LOW: comentários resolvidos em `0b2e655`. Harness de `tests/test_fila_correcoes.js` duplica o de `test_fila_painel.js` (extrair helper num lote futuro).
- [x] Fim de linha (Lote E1, decisão do usuário 2026-11-09: CRLF e renormalizar tudo): `.gitattributes` com `* text=auto eol=crlf`; exceções LF: `tests/fixtures/**`, `third_party/**`, `sprites/**`, arquivos do Godot (`*.gd *.tscn *.tres *.import *.uid *.gdshader *.gdshaderinc *.godot *.cfg`) e `vfx/*.json` (o servidor grava em LF). 96 arquivos do working tree convertidos para CRLF; o índice já guardava LF, então o conteúdo no git não mudou (hash pelo filtro igual ao do HEAD). NÃO commitado: aguarda o usuário (e o checker, se for exigido).
- [ ] `limparHistorico` (agora em `web/historico.js`) zera `fechamento` e `pendente` por globais de `edicao_viva.js`: candidato a reset exposto junto de G4.
- [ ] Do Lote B: dois `abrir()` com desfazer no meio (P-b, P-b2, L3), `irPara` superado por `irPara` recusado (F1c, F1d, P-a) e `importarGodot` recusado com `abrir()` pendente (D1 em `tests/test_low_c.js`) já têm teste; resta `salvar()` na janela transitória do `irPara` (candidato N1).
- [x] Lote C2 (gestos de canvas, `web/curva.js`, `web/gradiente.js`, `tests/test_gestos.js`): contextmenu/cor/alfa no meio do arrasto confirmam o arrasto (`ed.i = -1` depois do `if (m.perto < 0) return`); com arrasto ativo, `pointerdown` é ignorado e move/up/cancel de outro `pointerId` também (`ed.id`); C2-6 cobre o cancel após arrastar ponto existente. Achado novo corrigido: `pointermove` depois de apagar um ponto no meio do arrasto lançava `TypeError` (`ed.i` velho). Maker Haiku high, checker Sonnet high: BLOCK rodada 1 (2 MEDIUM de teste), APPROVE rodada 2 (19 mutantes, 0 sobreviventes). LOWs aceitos: a guarda ignora também o `pointerdown` do mesmo `pointerId` (decisão registrada); sem `lostpointercapture` (Pointer Events garante up/cancel).
- [ ] LOW pré-existente do C2 (fora): `apagarParadaGradiente` faz `ed.sel = Math.min(ed.sel, len-1)` e a seleção pode passar para outra parada quando a apagada vem antes dela (`web/gradiente.js:84`); decrementar `sel` nesse caso.
- [x] (texto original, resolvido pelo C2) LOWs do checker do Lote C (pré-existentes; decidir com o usuário): `contextmenu` apagar parada, ou `cor`/`alfa` mudar, no meio de um arrasto já chama `aoMudar`, e um cancel depois restaura `ed.antes` anterior (`web/curva.js`, `web/gradiente.js`); segundo `pointerdown` de botão 0 durante o arrasto sobrescreve `ed.antes` (multitoque); sem teste do cancel após clicar num ponto existente.
- [ ] Lote F: não verificado em WebGL2 real sem `EXT_color_buffer_float` (só gancho forçado no desktop). Lote G: não verificado em navegador real.
- [ ] Lote G0e (achado do checker, fora do escopo): `abrir()` superada que chega até `aplicar` ainda chama `vfx_load_json` com o `efeito` global mais novo (`web/app.js`, `web/carga_shaders.js`); se o runtime recusar, `aplicar` mostra erro sem guarda de geração. Candidato a lote próprio junto de `aplicar` (G4/G5).
- [x] Lote G0e (LOW de cobertura do C1): `limparHistorico` já morria; `selecionada = -1` coberto por L1 em `82e836a`. Antes: nenhum teste mata o mutante que remove `limparHistorico` no caminho de `abrir()` superada aceita pelo runtime (teste de 9 linhas proposto pelo checker); `selecionada = -1` sobrevive a mutante.
- [ ] Lote G0b: CRLF avisado pelo git nos arquivos commitados; política de fim de linha do repo não verificada.
- Nota: `node --test tests/test_low_c.js` só passa com `VFX_PARSE_CHECK=build/desktop/parse_check.exe` definido, como o ctest.

- [ ] LOWs do checker-critical do G4+G5 (`.ai/sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md`): (1) teste para `irPara` recusado que deixa `emAbertura` velho (`web/abertura.js:10`, guarda `minha === geracao` sem teste); (2) coberto por L2 em `82e836a`; (3) resolvido: cadeia b, c, d recusado volta ao a (F1 em `83ffe7a`; decisão do usuário 2026-11-09); (4) resolvido em `0b2e655`; (5) resolvido: `novo()` e `importarGodot()` sobem `documento` (`web/app.js:142`, `:197`; F3c).
- [ ] LOWs do checker de `82e836a`: mutantes de `importarGodot` e stub do L3 resolvidos no Lote M1 (M1-b, M1-c, L3 com o `limparHistorico` real). Cancel em ponto existente (Lote C): nenhum mutante novo o pede.
- [ ] Edição em voo (não na fila) durante `abrir` empilha no histórico de `b` o estado de `a` (FORA da spec, medido pelo checker).

### Decisões do usuário (2026-11-07)
- M7: manter o shader antigo desenhando enquanto o novo tem erro.
- M9: o fallback para 8 bits (e o glow desligado) deve avisar o usuário na barra de erro.
- M10: falha de carga memorizada fica até o próximo `vfx_load_json`.
- M3: manter a espera de dois quadros (atalho documentado).
- (2026-11-09) E1: fim de linha CRLF, renormalizar tudo (feito em `eaf0ff7`, com exceções em LF). N1: cadeia de aberturas com a última recusada volta ao estado de antes da primeira (a). C2: gestos de canvas (`contextmenu`, `cor`, `alfa` no meio de um arrasto) confirmam o arrasto.

### Regras desta workstream (instrução do usuário)
- Spec declarada por lote; cada costura vira um critério com um teste que a reproduz e falha antes da correção.
- Não transformar as máquinas implícitas em explícitas (enums, classes de estado): corrigir só a costura.
- `checker-critical` nos lotes de runtime C e shaders (F; E se voltar); `checker` nos demais.
- Teto de 3 rodadas, triagem dentro/fora, commit só após APPROVE, push só com o usuário.
- Fim de cada lote: `/compact`, depois parar e pedir `/clear` e `/add`.
- Modelos pela tabela de `.ai/_rules/model-routing.md`; achado fora da spec ou causado pela correção anterior: parar e perguntar.

### Pendências do usuário (não viram lote)
- [ ] Remoto: nenhum configurado (`git remote -v` vazio); branch `gemini`; `master` é ancestral; não existe `main`. Configurar e enviar só quando o usuário indicar o destino.
- [ ] Push dos commits locais (inclui `84bf0d6`): não feito; sem remoto. Só com o usuário.
- [x] Licença dos assets: **GAP_VFX_BeginnerCourse** (`sprites/demo/`, 71 arquivos fora do GPUTrail) é curso comprado pelo usuário (declaração do usuário, 2026-11-09; sem comprovante no repositório); `shaders/godot_dissolve.fs` e `godot_scroll.fs` derivam dele. cJSON e GPUTrail são MIT. Fechado pelo usuário.

### Backlog herdado (fora desta workstream)
- [ ] Faíscas 3D: cobertura de rastros sem teste; conferência visual do web.
- [ ] Projectile sem referência do Godot; trail3d sem linearização.
- [ ] Importador não segue `instance=`.
- [ ] Conferir a barra da timeline cortada em `end`.
- [ ] LOWs do Lote E antigo: testes do #12 não conferem `h.carregados`; `await` inútil em `tests/test_low_c.js`.
- [x] `test_reload.c` (`check_frame_mantido`, `82e836a`): antes nenhum teste afirmava que `vfx_load_json` MANTÉM o frame quando B é mais longo.
- [ ] Rode a ampliação quando o link web gerar outro `.js` de runtime: regex de limpeza do `CMakeLists.txt` para `/index(\.[a-z]+)?\.js$` e subteste em `tests/wasm_paridade.js`.
- [ ] Rode a ampliação quando `web/shell.html` usar `SRC=` maiúsculo, `src` sem aspas ou `<script>` em comentário: regex de `scripts_carregados` (`tests/test_exports.py`).

## 4. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`. Decisão do usuário (2026-11-08): prefixar o portão com `rtk err` (o hook não cobre cmake, ctest, python, node, PowerShell nem o painel Terminal).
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
- COMMIT: ef22da0 (Lote G0c, MH → web/historico.js); FILES: web/historico.js, web/app.js, web/shell.html, tests/test_historico.js, tests/test_low_c.js, tests/test_fila_painel.js, tests/test_edicao_viva.js; RESULT (reportado): "100% tests passed out of 71", "100% tests passed out of 1", check_rules "0 violações, 0 exceções usadas"
- COMMIT: 0236cda (testes MH: abrir em voo e relógio falso); HASH C1: 8a13547f07169257c9804169882d0872de54da1214112e7126f2feccc799c3dd tests/test_historico.js; HASH C1 anterior ao G0c: 34a86e1c388309b80701a52bf9de84f1574eca8e1750fdc5809646b96e6011f3
- COMMIT: f07fbe4 (Lote G0d, MF → web/fila.js); RESULT (reportado): "100% tests passed out of 71", "100% tests passed out of 1", check_rules "0 violações"
- COMMIT: 01b19c4 (Lote J, A1/A2 da fila); HASH: web/fila.js 41214144bbcf96eaf1f4b8de6eace8a0be06367b755ccad7ff2b6f0b79d45f19; tests/test_fila_correcoes.js b8c316c8a889b7d6ceb84fb4b8a1100fb041972f08ad9d8c7e1109d232270a72 (reportado; hash do teste final após a rodada 2); RESULT (reportado): "100% tests passed out of 72", "100% tests passed out of 1", check_rules "0 violações"
- COMMIT: db020f9 (Lote K, VFX_TINT_MAX 65504); FILES: src/vfx_material3d.c, PLANO_VFX.md, .ai/concepts/historico-e-decisoes.md, tests/test_linear_hdr.c, tests/test_linear_color.c, tests/fixtures/6h3/gen_h3.py, tests/fixtures/6h3/h3_tabela.txt; RESULT: "[ok] Command completed successfully (no errors)desktop exit=0", "web exit=0", check_rules "0 violações, 0 exceções usadas"
- RED (HEAD, teto 1024, relatado pelo oráculo): "obtido (117,75), oráculo (255.00,74.93)"; "S1 R7 padrao_vtx_true: obtido (21,21,21), esperado (182,182,182)"; sha256 (reportado): test_linear_hdr.c b64b196aaa6b0d72fe44b9c51669618c5abcfc18dba705f3980a6253310c81aa, test_linear_color.c d7f99ddcf650ed6c4b7c424269474b46c94b5bf069eb53fef6f961058ab5130d
- FAIL (intermitente, `strip`): "FAIL seed 1 de novo difere da primeira captura" (tests/test_strip.c:100)
- COMMIT: f13c66f (Lote S1, só tests/test_strip.c); RESULT (medido pelo orquestrador): desktop exit=0 (ctest 73/73), web exit=0, check_rules "0 violações, 0 exceções usadas"; RESULT (reportado, checker): APPROVE rodada 1
- RESULT (medido, investigação do strip): 0 FAIL em 40 execuções em série, 80 com 8 paralelas, 240 com 16 paralelas; ctest desktop `--repeat until-fail:6` 73/73
- HASH test_edicao_viva.js (após a lista de harness de G0c): 4e0717384c5464a6a8cce67d7571f3bf3b91d8bdc329d055aba3a071a9d043cc (o hash 979620d8… acima ficou desatualizado)
- COMMIT: 05799d2 (Lote G0e, MA → web/abertura.js); FILES: web/abertura.js, web/app.js, web/shell.html, tests/test_abertura.js, tests/test_edicao_viva.js, tests/test_fila_correcoes.js, tests/test_fila_painel.js, tests/test_low_c.js; HASH C1: e32f237d9d25c163ee22bdefb93275a39b7516e040df644e7be5208cb2022b79 tests/test_abertura.js (antes e depois)
- RESULT (medido pelo orquestrador): "[ok] Command completed successfully (no errors)" + "desktop exit=0"; web "exit=0" (aviso de GRAPHICS_API do raylib, não erro); check_rules "0 violações, 0 exceções usadas"
- RESULT (reportado, maker): "ℹ tests 8 / ℹ pass 8 / ℹ fail 0" no C1 antes e depois da extração; mutantes mortos: remover `emAbertura = anterior`; remover a guarda de restauração (caso e3)
- PRÉ-EXISTENTE (não regressão): `node --test tests/*.js` solto dá 12 falhas por `parse_check` ausente e `build/web` velho (test_godot_*, test_web.js, wasm_paridade, 2 casos de test_low_c.js); o mesmo 2 casos falham no HEAD antes do lote
- COMMIT: e88543d (Lote G2, SSE de shader com 404; FILES: web/app.js, tests/test_low_c.js); RESULT (reportado, checker): APPROVE rodada 1; RESULT (medido pelo orquestrador): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; JS 92/92 nos módulos afetados
- COMMIT: 84bf0d6 (Lote G1, `novo()` volta ao estado de antes quando o runtime recusa); FILES: web/app.js, tests/test_novo_restaura.js
- [measured pelo orquestrador] git status antes do commit: "M web/app.js", "?? tests/test_novo_restaura.js"; git log -1 --oneline: 84bf0d6
- RESULT (reportado, maker): RED no HEAD "pass 1 / fail 3" (shaders/onda.fs 404 no efeito de antes); GREEN test_novo_restaura "pass 4/4"; mutante sem restauração "pass 1 / fail 3"
- RESULT (reportado, maker): G0 afetados test_low_c 32/32, test_abertura 8/8, test_fila_painel 26/26, test_edicao_viva 3/3, test_historico 9/9, test_maquina_shaders 5/5
- RESULT (reportado, maker): desktop exit=0 "100% tests passed out of 74"; web exit=0; check_rules "0 violações, 0 exceções usadas"
- RESULT (reportado, checker aa2bb3ab897887d4c): APPROVE rodada 1; G0 83/83 com VFX_PARSE_CHECK; RED pass 1 / fail 3 e mutante pass 1 / fail 3 confirmados
- COMMIT: 6a7ca17 (Lote G3: deslocar/remover mudam selecionada dentro da edição; mudarAgora restaura selecionada de antes); FILES: web/app.js, web/fila.js, tests/test_fila_correcoes.js, tests/test_fila_painel.js
- RED (medido, antes da correção): "G3 deslocar com abrir em voo (a guarda ignora a edição): a selecionada não muda" falhou com "1 !== 0"; "G3 remover com o runtime recusando: a selecionada volta à camada de antes" falhou com "0 !== 1"
- RESULT (medido pelo orquestrador): "100% tests passed out of 74" e "desktop exit=0"; "100% tests passed out of 1" e "web exit=0"; check_rules "0 violações, 0 exceções usadas"
- RESULT (medido): mutante sem `selecaoValida` em `remontarPainel` (web/app.js) faz o C4 de tests/test_fila_painel.js falhar (fail 1); com a linha restaurada, 33/33 em test_fila_painel + test_fila_correcoes e 58/58 em fila, novo, abertura e editor
- RESULT (reportado, checker-critical a23ba3f563d47a975): APPROVE, sem HIGH; MEDIUM (C4 sem clamp, tests/test_fila_painel.js:423) corrigido com `selecionada = 5` antes da edição; LOW (`await pe` em teste de remover) corrigido para `await h.ctx.filaDeEdicoes`
- JS: `VFX_PARSE_CHECK=build/desktop/parse_check.exe node --test tests/test_low_c.js ...` precisa da variável; sem ela 2 casos de test_low_c.js falham (condição conhecida, não regressão)
- COMMIT: efac1e5 (Lote G4+G5+D-item2); FILES: web/abertura.js, web/fila.js, tests/test_abertura.js, tests/test_fila_correcoes.js; RESULT (medido pelo orquestrador, antes do ajuste de G5-b): desktop exit=0 (ctest 74/74), web exit=0 (wasm_paridade 1/1), check_rules "0 violações, 0 exceções usadas"; RESULT (medido, após o ajuste de G5-b em test_abertura.js): test_abertura + test_fila_correcoes + test_historico + test_fila_painel + test_low_c + test_novo_restaura = 92/92; RED (medido no HEAD): G4-a, G4-b, G5-a, G5-b falharam (pass 16 / fail 4); G4-c verde nos dois lados; RESULT (reportado, checker-critical APPROVE rodada 1): mutantes mortos (remover ++documento, remover o guard de doc, doc=geracao, remover reaplicar, abrindo=null); sobreviventes na rodada: remover remontarPainel e o guard de minha===geracao; o ajuste de G5-b fez o mutante sem mostrar(motivo) morrer (medido: G5-b falha)
- COMMIT: 83ffe7a (Lote F1+F3+F4); FILES: web/abertura.js, web/app.js, web/fila.js, tests/test_abertura.js, tests/test_fila_correcoes.js; RESULT (medido pelo orquestrador): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; RESULT (medido): 106/106 nos testes JS afetados; RED (medido): F1, F3, F4-a, F4-b falharam no HEAD efac1e5 (pass 21 / fail 3 antes de F4-b ser corrigido o teste); checker-critical APPROVE rodada 1 com lacuna de cobertura (F3b, F3c) coberta na mesma rodada, com mutantes mortos.
- COMMIT: 7042396 (Lote F1b-F1d, irPara em voo); FILES: web/abertura.js, web/app.js, tests/test_abertura.js; RESULT (medido): desktop exit=0, web exit=0, check_rules 0 violações (portão medido antes do ajuste de comentário de abertura.js:10); RESULT (medido depois do comentário): 109/109 nos testes JS afetados; RED (medido): F1b falhou sem a remoção da linha; F1c e F1d falharam sem a linha nova em irPara; checker-critical BLOCK rodadas 1 e 2 (emAbertura velho com irPara recusado e com dois irPara sobrepostos), APPROVE rodada 3 com sondas contra o HEAD.
- E1 (fim de linha, não commitado): HASHES novos em CRLF no working tree (os de antes ficam obsoletos): tests/test_abertura.js 4e5062e39a42f3289103e70b6e7258070284d724de38632b3d64bb625ffc8b63; tests/test_edicao_viva.js 6f51a35f31df32b212792bc662cca715568c94a7a49f3c2b50e33ec9ad0b3803; tests/test_historico.js cf2054101fb0af7ab3df5676eac49858e6ab3af9dd09686fbe30dcd611a84658; tests/test_maquina_shaders.js 3aac5c877b8e48199d2a8c36e1c3d95f526d398985fa19469a1fd1e1ac1a3879; tests/test_fila_correcoes.js 579d711eee7ea7e71eec1421ee1933035aaf749d5c932bd98e4d3b0d17b678c2; web/fila.js 960a47a4fcb72c55a507833d061d948870ffef7321c5e51a09cad617092a0188
- RESULT (medido pelo orquestrador, E1): "[ok] Command completed successfully (no errors)desktop exit=0", "web exit=0", check_rules "0 violações, 0 exceções usadas"; git diff mostra só .gitattributes e task.md
- M1 (não commitado): HASH tests/test_abertura.js d2dcbb3c9829a89153a870f7dacce8704ae2b454e48b3d3d92359b1072359107 (112 testes JS: "ℹ tests 112 / ℹ pass 112 / ℹ fail 0"); tests/test_low_c.js inalterado (0cfe4ea9b074c47e314ed3bc6ccaaa3fd6f89a630f3fec58741c9d330e951b95, era 494 linhas e estouraria 500)
- RESULT (medido pelo orquestrador, M1): "desktop exit=0", "web exit=0", check_rules "0 violações, 0 exceções usadas"; RED (reportado, checker): M1-b "pass 111 / fail 1" sem `selecionada = -1`, M1-c "pass 111 / fail 1" sem `limparHistorico()`, L3 vermelho sem `historico = novoHistorico();` em web/historico.js
- C2: HASH web/curva.js bb12a0f05484f2fac55d50de9c250a91da7251ab0c0d40eec96cf59ba099838a; web/gradiente.js fcad09ca54d2d6b57ad7b3f4e9491c635c33ff0c5fb3e254363f36d01990a3f3; tests/test_gestos.js 0f0e28a6bfb7b05857027992994273a88241e87f9436f03a55b46fafc5429661
- RESULT (medido pelo orquestrador, C2): "desktop exit=0", "web exit=0", check_rules "0 violações, 0 exceções usadas", JS "ℹ tests 132 / ℹ pass 132 / ℹ fail 0"; RED (reportado, maker; confirmado pelo checker com stash): C2-1..C2-5 falham no HEAD (TypeError em gradiente.js:74 no move após contextmenu; cancel desfazendo cor; segundo ponteiro sobrescrevendo ed.antes)
</verbatim_residue>
