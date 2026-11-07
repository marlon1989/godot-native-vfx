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

## 2. Trabalho In-Flight & Métricas
- 2026-11-07: verificação (só leitura) de um mapa de 13 máquinas de estado implícitas, feito por outro agente e tratado como hipótese. O graphify localizou as funções, mas não modela variáveis (`path "vfx_seek" "paused"`: nó inexistente); toda costura foi confirmada lendo o arquivo. Nenhum código editado.
- Lote B (M1) fechado em `c9516d1`; sem push. Próximo: após `/clear` e `/add` do usuário, apresentar a spec do Lote C (M4) e esperar aprovação.

### Resultado da verificação (costuras)
| Máquina | Costura | Situação | Classe |
|---|---|---|---|
| M1 | `abrir()` atropelado em `aplicar` | original corrigida em `bafc0b2` (`irPara`, `web/app.js:136-148`); restam as pendências do Lote B (abaixo) | bug (pendências) |
| M2 | `mudar()` sem mutex | `web/app.js:82-97`: `editar` durante o `await carregarShaders()` de outro; o rollback `efeito = JSON.parse(antes)` apaga a segunda mudança; desfazer no meio lê a pilha antes do `empilharEstado` | bug |
| M3 | `doisQuadros` com aba oculta | não trava: o rAF volta com a aba visível; atalho documentado em `web/app.js:74` | intencional (decisão do usuário) |
| M4 | sem `onpointercancel` | `web/curva.js:82-84`, `web/gradiente.js:103-105` (timeline trata em `web/timeline.js:141`); na curva o ponto criado no `pointerdown` também fica | bug |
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
- [ ] Pendência nova (LOW do checker, fora da spec, já existia): `fecharEdicaoViva()` no início de `andarHistorico` (`web/app.js:119-123`), com `pendente` de `a` e um `abrir()` em voo, compara com o `efeito` de `b` e pode empilhar o estado de `a`; o `abrir()` não fecha a edição viva. Candidato ao Lote D.
- (spec original) **Lote B — M1, pendências do `abrir()` em voo** (`web/app.js`, `tests/test_low_c.js`; checker): teste de ordem oposta ao de `tests/test_low_c.js:352` (o `aplicar` do `abrir()` termina antes do do `irPara`; mata o mutante sem o `atualizarMarcador()` de `web/app.js:147`); desfazer que supera `abrir()` já gravado não empilha o efeito de `b` no refazer de `a` (`web/app.js:164-165`). Fora da spec até decisão: dois `abrir()` com desfazer no meio; `irPara` superado por `irPara` recusado; `importarGodot` recusado com `abrir()` dentro do `aplicar`; `salvar()` na janela transitória do `irPara`.
- [ ] **Lote C — gestos, M4** (`web/curva.js`, `web/gradiente.js`; checker): `onpointercancel` encerra o arrasto sem `aoMudar` e devolve os pontos de antes do `pointerdown`.
- [ ] **Lote D — assíncrono web, M2** (`web/app.js`; checker): `mudar()` concorrente com outro `mudar()` ou com `andarHistorico()`. M3 fora (decisão do usuário).
- [ ] **Lote F — erro visível do runtime, M9** (`src/vfx_screen.c`, `src/vfx_glow.c`, erro via `vfx_last_error`; checker-critical): fallback de 8 bits e glow desligado aparecem na barra de erro. M7 fora (decisão do usuário).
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
</verbatim_residue>
