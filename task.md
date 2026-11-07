---
workstream_id: pendencias-pos-lows
terminal_state: completed
from_agent: claude-opus-5-5
consolidated_by: agent (claude-haiku-5-5, /compact)
updated_at: 2026-11-07
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="pendencias-pos-lows" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): bastão da workstream `pendencias-pos-lows`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- Workstream anterior `lows-lotes-a-e` `completed` (último commit de código `ad0fb3e`, memória `b41dd20`); detalhes em `.ai/sessions/2026-11-07-01-lows-lote-a.md`.
- [measured] Portão após `ad0fb3e`: desktop 64/64 exit 0, web 1/1 exit 0; `check_rules` 0 violações.

## 2. Trabalho In-Flight & Métricas
- Nada em andamento. Lotes A (`437df5a`) e B (`bafc0b2`) fechados em 2026-11-07; sem push. Restam as pendências listadas abaixo (SHOULD-FIX do Lote B, cenários fora da spec, resíduo das faíscas, remoto e licença).

## 3. Próximos Passos & Instruções Condicionais
### Lotes (status)
- [x] **Lote A — faíscas 3D** (2026-11-07): oráculo revisão 4 (24 seeds espaçadas) verde; mipmap trilinear em TEX_PLAIN; 7 baselines de `6h/srgb` regravadas à mão (`VFX_UPDATE_BASELINE` não cobre esse arquivo); checker-critical APPROVE. Desktop 65/65, web 1/1, check_rules 0. Resíduo registrado no LEIAME (cauda q37–q40, q33 com margem estreita, halo do glow). Pendências novas: cobertura de rastros sem teste, conferência visual do web. Histórico abaixo.
- (histórico) **Lote A — faíscas 3D finas demais** (`pausado`, 2026-11-07). A2 testou mipmap trilinear em `src/vfx_3d.c`: corrige a causa (q33 0,824, q25 0,741) mas altera 7 fixtures de `6h/srgb` e a razão varia 0,58–1,08 entre seeds. Revertido por decisão do usuário; falta rever o oráculo com várias seeds (fixado antes de medir). `proof`: largura média do traço das faíscas no recorte do AoE01 (câmera e frame da medição já existente) dentro de ±X% da medida no Godot 4.7.2; oráculo em `tests/fixtures/godot_ref/`, X fixado ANTES de medir; nunca regenerar o oráculo para o teste passar.
- [x] **Lote B — `abrir()` em voo** (2026-11-07): `irPara` sincroniza o `<select>` e devolve `ARQUIVO`/`salvo` de um `abrir()` já gravado (`emAbertura`); `atualizarMarcador` marca só o documento que vale. Checker-critical BLOCK na rodada 1 (prova: 3 mutantes vivos), APPROVE na rodada 2. [measured] Desktop 65/65 e web 1/1 exit 0; `node --test tests/test_low_c.js` 24/24; check_rules 0. Pendências abaixo.
- [ ] Pendência (SHOULD-FIX do checker, Lote B): mutante sem o `atualizarMarcador()` do restore do `irPara` (`web/app.js:147`) sobrevive; só aparece quando o `aplicar` do `abrir()` termina antes do `aplicar` do `irPara` (estrela no documento errado até o próximo `aplicar`). Falta o teste de ordem oposta ao de `tests/test_low_c.js:352`.
- [ ] Pendência (fora da spec do Lote B, iguais no HEAD salvo indicação): dois `abrir()` com desfazer no meio deixam efeito de `a` com `ARQUIVO`/`salvo` de `b` (o `anterior` do segundo captura o estado do primeiro); `irPara` superado por `irPara` recusado; `importarGodot` recusado com `abrir()` dentro do `aplicar` não limpa o histórico de `a`; `salvar()` na janela transitória do `irPara`.
- (spec) Lote B, conforme aprovado:
  - rota: `js` subida um nível (sem teste vermelho pronto): maker Sonnet high; checker `checker-critical` (Sonnet xhigh), por tocar estado concorrente.
  - touches: `web/app.js` (`abrir` :181-206, `irPara` :134-145), `tests/test_low_c.js` (bloco #12).
  - criteria (TDD vermelho antes da correção), `proof: test:tests/test_low_c.js`:
    - C1: com um `abrir("b.json")` pendente no fetch (o `<select>` já mostra `b.json`), um desfazer (`andarHistorico`) termina com `efeito` igual ao do histórico, `ARQUIVO === "a.json"` e `<select>.value === "a.json"`.
    - C2: igual a C1, mas com `importarGodot` recusada pelo runtime: `ARQUIVO` e `<select>` continuam `a.json`.
    - C3: com o `abrir("b.json")` já depois do fetch e preso dentro do `aplicar`, um desfazer termina com `efeito` igual ao do histórico, `ARQUIVO === "a.json"`, `salvo === canonico(BASE)`, `<select>.value === "a.json"` e o último `h.carregados` igual a `serializar(efeito)`.
    - C4: os testes #12 existentes e a guarda continuam verdes; um `abrir()` não superado continua gravando `ARQUIVO`, `salvo` e limpando o histórico.
  - guarantee: nos cenários de C1 a C3 vence a ação mais nova, e `efeito`, `ARQUIVO`, `salvo` e o `<select>` descrevem o mesmo documento.
  - not_against: dois `abrir()` concorrentes além dos testes existentes; SSE (`aoMudarEmDisco`) durante um `abrir()`; `salvar()` com `abrir()` em voo; caminhos de cancelamento do `novo()`; concorrência de `carregarShaders` (já coberta no #12); acrescentar `h.carregados` aos testes antigos e o `await` inútil (backlog).
  - exit: `cmake --workflow --preset desktop && cmake --workflow --preset web` com exit 0; `python tools/check_rules.py` com 0 violações.
  - teto de 3 rodadas; commit só após APPROVE; push só com o usuário.
  - Triagem da rodada 1 (decisões do usuário, 2026-11-07): `atualizarMarcador` (`web/app.js:27`) entra em touches; C2 não fica vermelho (`importarGodot` chama `listarEfeitos` antes do `irPara`) e fica como guarda; a pilha de refazer que recebe o efeito de `b` quando um desfazer supera um `abrir()` já gravado fica como not_against e pendência.
- [ ] Pendência (fora do Lote B): no cenário C3, o desfazer empilha o efeito de `b.json` na pilha de refazer de `a.json`; um refazer leva `b` para dentro de `a`. Já acontecia antes do Lote B. Entra no escopo como critério. Achado: quando desfazer/refazer ou importação recusada descarta um `abrir()` em voo, `<select id="efeitos">` mostra o arquivo escolhido e `ARQUIVO` segue o antigo; e, se o `abrir()` já passou do fetch e está em `aplicar` (`web/app.js:193`) quando chega um desfazer, `ARQUIVO`/`salvo` ficam do arquivo aberto com o efeito do histórico (`web/app.js:181-205`, `irPara` em `:134`). Teste vermelho em `tests/test_low_c.js`; checker: `checker-critical` (estado concorrente).

### Decisões do usuário (2026-11-07)
- Critério das faíscas: captura do Godot (opção recomendada), não espessura mínima fixa nem proxy de quantis.
- `abrir()` em voo: entra no escopo (Lote B), não é `not_against`.
- Bastão `lows-lotes-a-e` substituído por este com autorização do usuário.

### Pendências do usuário (não viram lote)
- [ ] Remoto: nenhum configurado (`git remote -v` vazio). Branch `gemini` em `b41dd20`; `master` (`58fb68a`) é ancestral e está 17 commits atrás; não existe `main`. Configurar e enviar só quando o usuário indicar o destino.
- [ ] Licença dos assets (levantamento do @scout, 2026-11-07): cJSON (`third_party/cJSON/LICENSE`, MIT) e GPUTrail (`sprites/demo/GPUTrail-main/LICENSE`, MIT, celyk) têm licença; **GAP_VFX_BeginnerCourse** (`sprites/demo/`, 71 arquivos versionados fora do GPUTrail) não tem licença, URL nem origem no repo; `shaders/godot_dissolve.fs` e `godot_scroll.fs` derivam dele. raylib (zlib) e Godot (MIT) não são vendorizados (`build/` não tem arquivo versionado). Decisão do usuário.

### Regras desta workstream (instrução do usuário)
- Fluxo do @manager (`~/.config/opencode/prompts/manager.md`): spec declarada, triagem, teto de 3 rodadas por lote. Modelos pela tabela de `.ai/_rules/model-routing.md`.
- Um lote por vez; commit só após APPROVE; push só com o usuário.
- Ao final de cada lote: `/compact`, depois parar e pedir `/clear` e `/add`.
- Remoto e licença não viram lote: ficam como pendências do usuário até ele agir.
- Achado fora da spec ou causado pela correção anterior: parar e perguntar.

### Backlog herdado (fora desta workstream)
- [ ] Projectile sem referência do Godot; trail3d sem linearização.
- [ ] Importador não segue `instance=`.
- [ ] Conferir a barra da timeline cortada em `end`.
- [ ] LOWs `dentro` do Lote E: testes do #12 não conferem `h.carregados`; `await` inútil em `tests/test_low_c.js`.
- [ ] `test_reload.c`: nenhum teste afirma que `vfx_load_json` MANTÉM o frame quando B é mais longo.
- [ ] Rode a ampliação quando o link web gerar outro `.js` de runtime: regex de limpeza do `CMakeLists.txt` para `/index(\.[a-z]+)?\.js$` e subteste em `tests/wasm_paridade.js`.
- [ ] Rode a ampliação quando `web/shell.html` usar `SRC=` maiúsculo, `src` sem aspas ou `<script>` em comentário: regex de `scripts_carregados` (`tests/test_exports.py`).

## 4. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`.
- **Preview web:** `.claude/launch.json`, configuração `vfx-web`.
- **Testes de GPU:** `vfx_seek(0)` depois do load (`.ai/gotchas/load-json-mantem-frame.md`). **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- COMMIT: fa37d68 (Lote A), af5e3bc (Lote B), c703c5f (Lote C), f827abe (Lote D), ad0fb3e (Lote E), b41dd20 (/compact)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT (após ad0fb3e, medido): desktop "100% tests passed out of 64", exit 0; web "100% tests passed out of 1", exit 0
- COMMIT: 437df5a (Lote A, faíscas 3D), bafc0b2 (Lote B, abrir() em voo)
- RESULT (após 437df5a, medido): desktop "100% tests passed out of 65", exit 0; web exit 0; check_rules "0 violações, 0 exceções usadas"
- RESULT (após bafc0b2, reportado pelo checker): desktop "100% tests passed out of 65"; web "100% tests passed out of 1"; node --test tests/test_low_c.js 24/24
- FILES (Lote B): web/app.js, tests/test_low_c.js
</verbatim_residue>
