---
workstream_id: costuras-maquinas-estado
terminal_state: completed
from_agent: claude-opus-5-5
consolidated_by: agent (claude-haiku-5-5, /compact)
updated_at: 2026-11-09
claim_policy: offer_not_claim
last_commit: e098926
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): bastão da workstream `costuras-maquinas-estado`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal
Todos os lotes fechados (B a K, G0 a G5, F1 a F4, S1, E1, M1, C2) estão em `.ai/concepts/historico-e-decisoes.md` (seção "Arquivo do Bastao") e em `.ai/sessions/`. Último: C2 em `e098926`, M1 em `7dded1f`, E1 em `eaf0ff7`. Nenhum lote em voo.
- [measured] portão após C2: desktop exit 0, web exit 0, check_rules 0 violações, JS 132/132.
- Branch `master`, sem remoto, sem push. Poda do bastão em 2026-11-09 (`/reflect`, teto de `.ai/_rules/teto-do-bastao-ed185fde.md`).
- Não commitado (2026-11-09): edições do `/reflect` em `.ai/_rules/test-policy.md`, `.ai/procedures/ciclo-lote-tdd-e-oraculo.md`, `CLAUDE.md`, `.ai/index.md`, `PROJECT_MEMORY.md`, `task.md`, `.ai/concepts/historico-e-decisoes.md`, e as páginas novas `.ai/gotchas/escrita-apos-await-sem-guarda-de-geracao.md` e `.ai/decisions/0002-rollback-de-abertura-encadeada.md`. Detalhes em `.ai/sessions/2026-11-09-02-reflect-e-compact.md`. Commit só com aprovação do usuário; portão cmake não rodado após essas edições.
- [measured] prefixo de SessionStart após a poda: 22.799 caracteres (teto 10.000, estourado). Decisão pendente do usuário (cortar `CLAUDE.md` ou revisar o teto).

## 2. Próximos Passos (decisão do usuário, 2026-11-09)
1. `salvar()` na janela transitória do `irPara` (N1), sozinho.
2. Fidelidade AoE × Godot (cilindro, alcance das faíscas) e `importador não segue instance=`.
3. N2 (histórico × abertura), P1 (painel defasado), K2 (LOWs do Lote K), R1 (helper de harness).
- Não viram lote: remoto (inexistente, sem push); `strip` instável (espera relatório de falha real, S1 em `f13c66f`).
- Fim de cada lote: `/compact`, depois parar e pedir `/clear` e `/add`.

### Pendências abertas (fora da spec, sem correção)
- [ ] `strip` instável: 0 falhas em ~410 rodadas; S2 só com evidência (`.ai/sessions/2026-11-08-03-lote-s1-strip.md`).
- [ ] Fidelidade: alcance das faíscas (24 seeds de `faiscas.json`); cilindro (anel duro na boca, vida curta nos quadros 27-29, ±1 quadro, halo e lâminas, AoE01 quadro 45 a 9-10).
- [ ] LOWs do Lote K: razão R/G do T-K1 e `[16]=[8]` redundantes (`tests/test_linear_hdr.c`); Inf no acúmulo aditivo em `PLANO_VFX.md:179`; blend alfa sobre Inf sem WebGL.
- [ ] `salvar()` na janela do `irPara` (N1); `web/abertura.js:26` sobrevive ao mutante `if (minha === geracao) limparHistorico(); emAbertura = null;`; `M1-c` não isola a asserção do refazer.
- [ ] Edição em voo (fora da fila) durante `abrir` empilha no histórico de `b` o estado de `a`; painel defasado em edição estrutural em voo (P1).
- [ ] `abrir()` superada que chega a `aplicar` chama `vfx_load_json` com o `efeito` global mais novo e mostra erro sem guarda de geração (`web/app.js`, `web/carga_shaders.js`).
- [ ] `limparHistorico` zera `fechamento` e `pendente` por globais de `edicao_viva.js`: reset exposto seria mais limpo.
- [ ] `web/gradiente.js:84`: apagar parada anterior à selecionada passa a seleção a outra parada (decrementar `sel`).
- [ ] LOWs aceitos: clique de seleção durante edição em voo que falha é desfeito (`web/fila.js:41`); `e.message` undefined se `mudanca` lança não-Error; viva fechada por `editar` antes de um throw fica na pilha; `montarPainel` stub em `tests/test_novo_restaura.js:52`; guarda do C2 ignora o `pointerdown` do mesmo `pointerId`.
- [ ] Harness de `tests/test_fila_correcoes.js` duplica o de `test_fila_painel.js` (R1).
- [ ] Grafo `graphify-out` desatualizado (`/graphify . --update`). Lote F não verificado em WebGL2 real sem `EXT_color_buffer_float`; Lote G não verificado em navegador real.
- Nota: `node --test tests/test_low_c.js` só passa com `VFX_PARSE_CHECK=build/desktop/parse_check.exe`, como o ctest.

### Decisões do usuário
- (2026-11-07) M7: shader antigo segue desenhando enquanto o novo tem erro. M9: fallback para 8 bits e glow desligado avisam na barra de erro. M10: falha de carga memorizada fica até o próximo `vfx_load_json`. M3: manter a espera de dois quadros.
- (2026-11-09) E1: CRLF, renormalizar tudo. N1: cadeia de aberturas com a última recusada volta ao estado de antes da primeira (a). C2: gestos de canvas confirmam o arrasto. Licença GAP_VFX_BeginnerCourse: curso comprado pelo usuário, fechado.

### Regras desta workstream (instrução do usuário)
- Spec declarada por lote; cada costura vira um critério com teste que reproduz e falha antes da correção.
- Não transformar as máquinas implícitas em explícitas: corrigir só a costura.
- `checker-critical` nos lotes de runtime C e shaders; `checker` nos demais. Teto de 3 rodadas, triagem dentro/fora, commit só após APPROVE, push só com o usuário.
- Modelos pela tabela de `.ai/_rules/model-routing.md`; achado fora da spec ou causado pela correção anterior: parar e perguntar.

### Backlog herdado (fora desta workstream)
- [ ] Faíscas 3D: rastros sem teste, conferência visual do web. Projectile sem referência do Godot; trail3d sem linearização. Importador não segue `instance=`. Barra da timeline cortada em `end`.
- [ ] Ampliações condicionais: regex de limpeza do `CMakeLists.txt` para `/index(\.[a-z]+)?\.js$` (+ subteste em `tests/wasm_paridade.js`) se o link web gerar outro `.js`; regex de `scripts_carregados` em `tests/test_exports.py` se `web/shell.html` usar `SRC=` maiúsculo, `src` sem aspas ou `<script>` em comentário.

## 3. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`. Prefixar o portão com `rtk err` (decisão de 2026-11-08).
- **Preview web:** `.claude/launch.json`, configuração `vfx-web`. **Testes de GPU:** `vfx_seek(0)` depois do load (`.ai/gotchas/load-json-mantem-frame.md`). **Credenciais:** nenhuma.

## 4. Verbatim Residue
<verbatim_residue>
- M1 (commit `7dded1f`): HASH tests/test_abertura.js d2dcbb3c9829a89153a870f7dacce8704ae2b454e48b3d3d92359b1072359107 (112 testes JS); RESULT (medido): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; RED (reportado, checker): M1-b "pass 111 / fail 1" sem `selecionada = -1`, M1-c "pass 111 / fail 1" sem `limparHistorico()`, L3 vermelho sem `historico = novoHistorico();` em web/historico.js
- C2 (commit `e098926`): HASH web/curva.js bb12a0f05484f2fac55d50de9c250a91da7251ab0c0d40eec96cf59ba099838a; web/gradiente.js fcad09ca54d2d6b57ad7b3f4e9491c635c33ff0c5fb3e254363f36d01990a3f3; tests/test_gestos.js 0f0e28a6bfb7b05857027992994273a88241e87f9436f03a55b46fafc5429661
- RESULT (medido, C2): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas", JS "ℹ tests 132 / ℹ pass 132 / ℹ fail 0"; RED (reportado, confirmado pelo checker com stash): C2-1..C2-5 falham no HEAD (TypeError em gradiente.js:74 no move após contextmenu; cancel desfazendo cor; segundo ponteiro sobrescrevendo ed.antes)
</verbatim_residue>
