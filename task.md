---
workstream_id: pendencias-pos-lows
terminal_state: in_progress
from_agent: claude-opus-5-5
updated_at: 2026-11-07
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="pendencias-pos-lows" policy="offer_not_claim" terminal_state="in_progress">
Notice (`offer_not_claim`): bastão da workstream `pendencias-pos-lows`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- Workstream anterior `lows-lotes-a-e` `completed` (último commit de código `ad0fb3e`, memória `b41dd20`); detalhes em `.ai/sessions/2026-11-07-01-lows-lote-a.md`.
- [measured] Portão após `ad0fb3e`: desktop 64/64 exit 0, web 1/1 exit 0; `check_rules` 0 violações.

## 2. Trabalho In-Flight & Métricas
- Passo 0 respondido pelo usuário (2026-11-07). Lote A em andamento.

## 3. Próximos Passos & Instruções Condicionais
### Lotes (status)
- [x] **Lote A — faíscas 3D** (2026-11-07): oráculo revisão 4 (24 seeds espaçadas) verde; mipmap trilinear em TEX_PLAIN; 7 baselines de `6h/srgb` regravadas à mão (`VFX_UPDATE_BASELINE` não cobre esse arquivo); checker-critical APPROVE. Desktop 65/65, web 1/1, check_rules 0. Resíduo registrado no LEIAME (cauda q37–q40, q33 com margem estreita, halo do glow). Pendências novas: cobertura de rastros sem teste, conferência visual do web. Histórico abaixo.
- (histórico) **Lote A — faíscas 3D finas demais** (`pausado`, 2026-11-07). A2 testou mipmap trilinear em `src/vfx_3d.c`: corrige a causa (q33 0,824, q25 0,741) mas altera 7 fixtures de `6h/srgb` e a razão varia 0,58–1,08 entre seeds. Revertido por decisão do usuário; falta rever o oráculo com várias seeds (fixado antes de medir). `proof`: largura média do traço das faíscas no recorte do AoE01 (câmera e frame da medição já existente) dentro de ±X% da medida no Godot 4.7.2; oráculo em `tests/fixtures/godot_ref/`, X fixado ANTES de medir; nunca regenerar o oráculo para o teste passar.
- [ ] **Lote B — `abrir()` em voo** (`pendente`, depois do Lote A). Entra no escopo como critério. Achado: quando desfazer/refazer ou importação recusada descarta um `abrir()` em voo, `<select id="efeitos">` mostra o arquivo escolhido e `ARQUIVO` segue o antigo; e, se o `abrir()` já passou do fetch e está em `aplicar` (`web/app.js:193`) quando chega um desfazer, `ARQUIVO`/`salvo` ficam do arquivo aberto com o efeito do histórico (`web/app.js:181-205`, `irPara` em `:134`). Teste vermelho em `tests/test_low_c.js`; checker: `checker-critical` (estado concorrente).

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
</verbatim_residue>
