---
workstream_id: costuras-maquinas-estado
terminal_state: completed
from_agent: claude-haiku-5-5
consolidated_by: agent (claude-haiku-5-5, /compact após 739026b, 2026-11-10)
updated_at: 2026-11-10
claim_policy: offer_not_claim
last_commit: 739026b
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="costuras-maquinas-estado" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): bastão da workstream `costuras-maquinas-estado`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal
Todos os lotes da workstream (B a K, G0 a G5, F1 a F4, S1, E1, M1, C2, N1, A1, A2) estão fechados. Último commit: `739026b` (memória: medição c/d, descarte do BB1, sessão do MF1). Último commit de código: `4fe5a3e`. Nenhum lote em voo. Árvore limpa em `master`.
- `739026b` Memória (sem `src/` nem testes): LEIAME com a remedição do MF1 e o diagnóstico de c/d; task.md; sessão `2026-11-09-11` arquivada. [measured] `git show --stat 739026b`: 5 arquivos, só memória e medição.
- [measured 2026-11-10] Após a reversão do BB1, `cmake --workflow --preset desktop` exit 0, 79/79 (`src/` e `tests/` iguais a `4fe5a3e`). Web e check_rules não rerodados nesta data.
- `4fe5a3e` Lote MF1 (harness, sem `src/`): `tools/godot_ref/comparar_aoe.py` (aritmética exata) e `tools/godot_ref/dump_aoe.c`, 21 testes e linha no CMake; medição registrada no LEIAME. [measured] portão desktop exit 0 (79/79), web exit 0 (1/1), check_rules 0 violações. Checker BLOCK nas rodadas 1, 2 e 3 (teto de 3 atingido). Os testes extras da rodada 3 foram aplicados sem reauditoria, por decisão do usuário, e o commit saiu com o aval do usuário, não do checker. Medição (Godot 4.7.2, 24 seeds): b Cylinder q27/q28/q29 razões 0,997/1,010/0,992, aprovado; c ImpactFlare q35 0,870 aprovado, q40 0,834 FALHA, q45 não mensurável; ImpactParticles q35 0,937 e q45 0,956 aprovados, q40 0,825 FALHA; ShockwaveGround q35/q40/q45 0,879/0,979/0,988 aprovados; d AoE01 seed 1 q45 cor nossa (91,127,164) contra Godot (77,77,77), FALHA. Não investigado: se o recorte de cor do lado Godot mede o que deveria.
- `8bd9dae` Lote A2 fechado (runtime): baseline `tests/fixtures/6h/baseline_srgb.txt` regravada com aprovação do usuário; novo `tests/test_curvas3d_idade.c` (rampa com os quatro canais e `curve_xyz` não plano na idade 8); checker-critical APPROVE na rodada 2 (rodada 1 BLOCK: lacunas de teste, corrigidas). Dispensa do q37 (0,40) pelo usuário, registrada na seção de decisões. [measured] nesta sessão: desktop exit 0 (78/78), web exit 0 (1/1), check_rules 0 violações; mutantes de rampa G/B/A, `scale_y`, `scale_z` e meio texel morrem com o teste novo rodando sozinho. Não verificado: se o divisor 255 e o atraso de 0,5 texel batem com o Godot 4.7.2 (o checker só conferiu consistência interna).
- [inferred] `step_one` (`src/vfx_particles3d.c:236`) segue usando a amostra mais próxima para `accelerate` e `damp`, sem teste. Registrado pelo checker como LOW; decidir se é intencional.
- `2ede389` Lote A1 (runtime): camada `particles3d` com `start > 0` não desenha no quadro do start, como o Godot 4.7.2 (atraso do `PlayParticleSystems.gd`). Simulação inalterada. [measured] AoE01 inteiro contra o filme do Godot, harness fora do repo (`scratchpad/dump.c` e `comparar.py`, não versionado): MAD do q30 2,74 → 1,41; q28, q29, q31 e q32 iguais. Checker-critical rodada 1 BLOCK (teste fraco: mutantes `start > 1`, `layers[k]`, `layers[0]` sobreviviam), corrigido com `test_start_por_camada` (duas camadas); rodada 2 APPROVE, só LOWs. [measured] portão desktop 77/77 exit 0, web 1/1 exit 0, check_rules 0 violações.
- `365e158` `test_tempo3d` mede o quadro 61 (o 60 é o start e não desenha). [measured] `ctest`/`cmake --workflow` desktop 77/77 exit 0, web 1/1 exit 0, check_rules 0; mutante do `u_time` pelo tempo da camada vermelho nos quadros 61 e 120 (r=255 e r=0).
- `4fee098` Lote A2 (runtime): `look()` em `src/vfx_particles3d.c` interpola escala, rampa e alfa entre amostras e aplica meio texel (o Godot lê curva e rampa de textura de 256; [inferred] a causa do atraso). Física, 2D, trails e `gradient_color` seguem na amostra mais próxima. [measured] GroundMarkBright seed 1, MAD contra o Godot, quadros ímpares 31–39: q31 3,65 → 0,08; q33 1,50 → 0,05; q35 0,64 → 0,10; q37 0,21 → 0,40 (fora do critério 0,3). Testes: `test_curvas_e_cor` atualizado, novo `test_rampa_interpolada`, `test_nascimento3d` F1a recalculado. **Portão vermelho:** [measured] `ctest` desktop 76/77, só `baseline6g` falha (a `baseline_srgb` não foi regravada, sem aprovação); `check_rules` 0 violações; web não rodado.
- Commits pós-workstream já no git, sem bastão próprio (commit messages como fonte; não re-medidos nesta reconciliação):
  - `55bea65` Lote N1: `salvar()` espera a troca de efeito em voo (`trocasEmVoo` em `web/app.js`); testes `tests/test_salvar_em_voo.js`. Sessão `.ai/sessions/2026-11-09-01-lotes-e1-n1-m1-c2.md`.
  - `3d10f70` `/reflect` + `/compact`: poda do bastão, propostas 1 a 6; reporta desktop 75/75, web 1/1, check_rules 0. Sessão `.ai/sessions/2026-11-09-02-reflect-e-compact.md`.
  - `7c0076f` Lote I1 (importador): segue `instance=` de `.tscn` nas cenas; `VFX_AoE` importa AoE01 e AoE02 (24 camadas); fixture `6g` regravada. Reporta checker APPROVE rodada 2.
  - `1a93d6c` Lote 3a (runtime): textura de gradiente 2D com wrap em clamp; topo do Cylinder do AoE01 a 0-3 px do Godot 4.7.2. Reporta checker-critical APPROVE rodada 2.
  - `827dc3a` Lote 3b (runtime): `u_time` dos materiais 3D é o quadro do efeito, não o do start da camada. Erro de área ShockwaveRings 38,5% → 9,0%, HalfSphere 8,1% → 3,5% (24 seeds, reportado). Reporta checker-critical APPROVE rodada 1.
  - `1e4603b` Lote AoE-F1 (runtime): nascimento das particles3d como no Godot 4.7.2 (`fractional_delta`; regra F1b do one_shot inferida de medição). Faíscas: crescimento q4-q18 → 1,00-1,05, cauda q38-q44 → 0,97-1,05. Reporta checker-critical APPROVE rodada 2, portão 77/77.
  - `5c6d170` Oráculo das faíscas revisão 5 (48 seeds, q25 0,944, q33 0,912, q38 0,964, tolerância 15%). Cilindro no quadro 0: quadro 0 do Godot = nosso quadro 1, sem mudança no runtime (LEIAME). Reporta checker APPROVE rodada 1, portão 77/77.
- Arquivo em `.ai/sessions/` para 3a, 3b, I1, AoE-F1 e revisão 5 criado em `8237da6`, marcado como não verificado nesta arquivação (números da mensagem do commit).
- Causa do item de fidelidade reaparecer: AoE-F1 e revisão 5 fecharam sem `/compact`, e o item não tinha critério de fechamento. Agora está dividido em subitens medíveis (seção 2).
- [measured] Portão em `cba7500` (2026-11-09): desktop exit 0 (76/76 testes), web exit 0 (1/1), check_rules 0 violações, 0 exceções usadas.
- Branch `master`, sem remoto, sem push.
- [measured] prefixo de SessionStart após a poda (`3d10f70`): 22.799 caracteres (teto 10.000, estourado). Decisão pendente do usuário (cortar `CLAUDE.md` ou revisar o teto).

## 2. Próximos Passos (decisão do usuário)
1. Fidelidade AoE × Godot. **Fechados (não reabrir):** alcance e cauda das faíscas (`1e4603b`, `5c6d170`), anel na boca do cilindro (`1a93d6c`), rolagem das camadas 3D com atraso (`827dc3a`), cilindro no quadro 0 (explicado em `5c6d170`), quadro do start das camadas atrasadas (`2ede389`, subitem a). **Abertos, sintomas do Lote K (2026-11-08), não medidos de novo depois de 3a/3b/F1. Primeiro passo: medir de novo cada um contra o Godot 4.7.2. Medição já dentro do critério fecha o subitem sem lote:**
   - a. [fechado no A1] Camadas com start > 0 não desenham no quadro do start. **A2 fechado em `8bd9dae` (checker APPROVE rodada 2; q37 dispensado pelo usuário):** curvas e rampa lidas pela amostra mais próxima (`VFX_CURVE_SAMPLES` 64, `src/vfx_particles.c:53`) geram degraus de 2 quadros no GroundMarkBright; critério: interpolação linear, MAD dos quadros ímpares 31–39 ≤ 0,3, tolerância fixada antes de medir; medido depois do commit: ímpares 31–39 entre 0,05 e 0,40, q37 em 0,40 (fora). Baseline regravada em `8bd9dae` com aprovação do usuário.
   - b. [fechado por medição, `4fe5a3e`] Cylinder q27–29 com 24 seeds dentro de 0,85–1,15 (razões 0,997, 1,010, 0,992). Sem lote.
   - c. [aberto, `4fe5a3e`] Halo e lâminas: ImpactFlare q40 0,834 FALHA, ImpactParticles q40 0,825 FALHA, ImpactFlare q45 não mensurável; q35 e os demais aprovados. Lote de correção proposto, sem código ainda.
   - d. [aberto, `4fe5a3e`, remedido sem commit] AoE01 q45 seed 1: a referência antiga do Godot era cinza puro (77,77,77), captura inválida. Remedida: cor nossa (91,127,164) contra Godot (81,116,153), diferença (10,11,11), FALHA (tolerância 6). Diagnóstico com máscara comum (sem mudar veredito): cor no núcleo dentro de 6; a diferença vem de halo fraco só do Godot (9.171 px em +20) e possivelmente de faíscas deslocadas. Próximo: tratar c e d como um problema só (alcance do glow) antes de lote de correção de cor.
   - c (remedido, sem commit): repete o MF1; ImpactFlare q40 0,834 e ImpactParticles q40 0,825 seguem FALHA.
   - Investigação c+d (2026-11-10, sem commit, `src/` intacto): hipótese do alcance do glow refutada ([measured] ShockwaveGround e Cylinder com halo fraco em 0,98–1,00 em todos os limiares). ImpactFlare: causa achada, `draw_facing` (`src/vfx_3d.c`) passa o up do mundo ao `DrawBillboardPro` e a quad achata em cos do mergulho da câmera; [measured] experimento revertido com o up da câmera: razões q31–q41 de 0,79–0,88 para 0,93–1,00 (q40 0,972). Lote BB1 aprovado, implementado e DESCARTADO em 2026-11-10 (opção 2 do usuário): a correção muda os Projectile (billboard particles, sem referência do Godot); reversão em `src/vfx_3d.c` e `tests/test_draw3d.c`; portão desktop 79/79 após a reversão. Causa do ImpactFlare (achatamento pelo up do mundo em draw_facing) segue em aberto. Rota prevista (Fable 5.2 medium) não usada. ImpactParticles: causa não achada; [measured] luz total 0,88–0,92 do Godot, rms horizontal 0,94–0,97. d não muda com o experimento (ImpactFlare morre no q42).
2. N2 (histórico × abertura), P1 (painel defasado), K2 (LOWs do Lote K), R1 (helper de harness).
3. [feito em `8237da6`] Arquivar sessões de 3a, 3b, I1, AoE-F1 e revisão 5.
- Não viram lote: remoto (inexistente, sem push); `strip` instável (espera relatório de falha real, S1 em `f13c66f`).
- Fim de cada lote: `/compact`, depois parar e pedir `/clear` e `/add`.

### Pendências abertas (fora da spec, sem correção)
- [x] **Portão vermelho de `4fee098`:** fechado em `8bd9dae` (baseline regravada com aprovação; desktop 78/78 e web 1/1 com exit 0). q37 = 0,40 segue fora do critério 0,3 por dispensa do usuário.
- [ ] `strip` instável: 0 falhas em ~410 rodadas; S2 só com evidência (`.ai/sessions/2026-11-08-03-lote-s1-strip.md`).
- [ ] Fidelidade AoE: subitens a-d do item 1 de Próximos Passos (faíscas fechadas).
- [ ] LOWs do Lote K: razão R/G do T-K1 e `[16]=[8]` redundantes (`tests/test_linear_hdr.c`); Inf no acúmulo aditivo em `PLANO_VFX.md:179`; blend alfa sobre Inf sem WebGL.
- [ ] `web/abertura.js:26` sobrevive ao mutante `if (minha === geracao) limparHistorico(); emAbertura = null;`; `M1-c` não isola a asserção do refazer.
- [ ] Edição em voo (fora da fila) durante `abrir` empilha no histórico de `b` o estado de `a`; painel defasado em edição estrutural em voo (P1).
- [ ] `abrir()` superada que chega a `aplicar` chama `vfx_load_json` com o `efeito` global mais novo e mostra erro sem guarda de geração (`web/app.js`, `web/carga_shaders.js`).
- [ ] `limparHistorico` zera `fechamento` e `pendente` por globais de `edicao_viva.js`: reset exposto seria mais limpo.
- [ ] `web/gradiente.js:84`: apagar parada anterior à selecionada passa a seleção a outra parada (decrementar `sel`).
- [ ] LOWs aceitos: clique de seleção durante edição em voo que falha é desfeito (`web/fila.js:41`); `e.message` undefined se `mudanca` lança não-Error; viva fechada por `editar` antes de um throw fica na pilha; `montarPainel` stub em `tests/test_novo_restaura.js:52`; guarda do C2 ignora o `pointerdown` do mesmo `pointerId`.
- [ ] Harness de `tests/test_fila_correcoes.js` duplica o de `test_fila_painel.js` (R1).
- [ ] Grafo `graphify-out` desatualizado (`/graphify . --update`). Lote F não verificado em WebGL2 real sem `EXT_color_buffer_float`; Lote G não verificado em navegador real.
- Nota: `node --test tests/test_low_c.js` só passa com `VFX_PARSE_CHECK=build/desktop/parse_check.exe`, como o ctest.

### Decisões do usuário
- (2026-11-09) A2 (`4fee098`): critério MAD dos quadros ímpares 31–39 ≤ 0,3 dispensado para o q37 (medido 0,40). Dispensa dada pelo usuário no chat, não pelo checker. Antes do commit, cobrir no teste: rampa com os quatro canais, `scale_y`/`scale_z` interpolados e meio texel com t ≠ 0,5.
- (2026-11-07) M7: shader antigo segue desenhando enquanto o novo tem erro. M9: fallback para 8 bits e glow desligado avisam na barra de erro. M10: falha de carga memorizada fica até o próximo `vfx_load_json`. M3: manter a espera de dois quadros.
- (2026-11-09) E1: CRLF, renormalizar tudo. N1: cadeia de aberturas com a última recusada volta ao estado de antes da primeira (a). C2: gestos de canvas confirmam o arrasto. Licença GAP_VFX_BeginnerCourse: curso comprado pelo usuário, fechado.

### Regras desta workstream (instrução do usuário)
- Spec declarada por lote; cada costura vira um critério com teste que reproduz e falha antes da correção.
- Não transformar as máquinas implícitas em explícitas: corrigir só a costura.
- `checker-critical` nos lotes de runtime C e shaders; `checker` nos demais. Teto de 3 rodadas, triagem dentro/fora, commit só após APPROVE, push só com o usuário.
- Modelos pela tabela de `.ai/_rules/model-routing.md`; achado fora da spec ou causado pela correção anterior: parar e perguntar.

### Backlog herdado (fora desta workstream)
- [ ] Faíscas 3D: rastros sem teste, conferência visual do web. Projectile sem referência do Godot; trail3d sem linearização. Barra da timeline cortada em `end`.
- [ ] Ampliações condicionais: regex de limpeza do `CMakeLists.txt` para `/index(\.[a-z]+)?\.js$` (+ subteste em `tests/wasm_paridade.js`) se o link web gerar outro `.js`; regex de `scripts_carregados` em `tests/test_exports.py` se `web/shell.html` usar `SRC=` maiúsculo, `src` sem aspas ou `<script>` em comentário.

## 3. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`. Prefixar o portão com `rtk err` (decisão de 2026-11-08).
- **Preview web:** `.claude/launch.json`, configuração `vfx-web`. **Testes de GPU:** `vfx_seek(0)` depois do load (`.ai/gotchas/load-json-mantem-frame.md`). **Credenciais:** nenhuma.

- Pendências do A1 (LOWs do checker, fora da spec, sem código): `PLANO_VFX.md:133` não registra a regra do quadro do start; comentário de `vfx_3d_draw` (`src/vfx_3d.h`, `src/vfx_3d.c`) sem a exceção do start; camada com `end == start + 1` nunca aparece; trail3d e start 0 ficam sem o skip (contrato); a medição do A1 vem de harness fora do repo e o LEIAME não tem o comando para refazê-la.

## 4. Verbatim Residue
<verbatim_residue>
- M1 (commit `7dded1f`): HASH tests/test_abertura.js d2dcbb3c9829a89153a870f7dacce8704ae2b454e48b3d3d92359b1072359107 (112 testes JS); RESULT (medido): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas"; RED (reportado, checker): M1-b "pass 111 / fail 1" sem `selecionada = -1`, M1-c "pass 111 / fail 1" sem `limparHistorico()`, L3 vermelho sem `historico = novoHistorico();` em web/historico.js
- C2 (commit `e098926`): HASH web/curva.js bb12a0f05484f2fac55d50de9c250a91da7251ab0c0d40eec96cf59ba099838a; web/gradiente.js fcad09ca54d2d6b57ad7b3f4e9491c635c33ff0c5fb3e254363f36d01990a3f3; tests/test_gestos.js 0f0e28a6bfb7b05857027992994273a88241e87f9436f03a55b46fafc5429661
- RESULT (medido, C2): desktop exit=0, web exit=0, check_rules "0 violações, 0 exceções usadas", JS "ℹ tests 132 / ℹ pass 132 / ℹ fail 0"; RED (reportado, confirmado pelo checker com stash): C2-1..C2-5 falham no HEAD (TypeError em gradiente.js:74 no move após contextmenu; cancel desfazendo cor; segundo ponteiro sobrescrevendo ed.antes)
- A1 (commit 2ede389): VERMELHO `test_draw3d` antes da correção: "FAIL quadro 10: o quadro do start (> 0) não desenha a idade 0: esperado (0,0,0), obtido (255,255,255)"; mutante `start >= 0`: 13 FAIL; `test_draw3d` exit 0 e `test_tempo3d` "medido: quadro 61 r=0, quadro 120 r=255" exit 0 (commit 365e158). Aviso não bloqueante: "WARNING: TEXTURE: [ID 6] No mipmaps available for TRILINEAR texture filtering". Hashes: `2ede389`, `365e158`.
- A2 (commit `4fee098`, Haiku 5.5): [measured] GroundMarkBright seed 1, MAD ímpares 31–39 depois, em ordem: 0,08 0,11 0,05 0,10 0,10 0,39 0,40 0,14 0,12 (antes: 3,65 0,11 1,50 0,43 0,64 0,63 0,21 0,08 0,15). Diagnóstico com 256 amostras (não commitado, `VFX_CURVE_SAMPLES` voltou a 64): máximo 0,15. Testes RED antes da correção: `test_curvas_e_cor` e `test_rampa_interpolada` com a amostra mais próxima. Desktop: `ctest` "The following tests FAILED: 2 - baseline6g (Failed)" depois de corrigir `test_nascimento3d` (antes "28/77 Test #28: nascimento3d ...***Failed"; 256 amostras davam "14 tests failed out of 77"). Saída do `baseline6g`: "FAIL T-07 tamanho da tira igual ao da linha de base", "FAIL T-07 bytes da tira iguais ao da linha de base". `python tools/check_rules.py`: "0 violações, 0 exceções usadas". Web: não rodado.
- MF1 (commit `4fe5a3e`): [measured] desktop exit=0 (79/79), web exit=0 (1/1), check_rules "0 violações, 0 exceções usadas"; `python tests/test_comparar_aoe.py` "Ran 21 tests ... OK" exit=0; `python tools/godot_ref/comparar_aoe.py <godot> <nossa>` sobre 97 capturas, exit=1, linhas literais no LEIAME. RED: checker BLOCK rodadas 1, 2 e 3 (mutantes vivos, corrigidos; rodada 3 com 7 mutantes que sobreviviam).
- MF1 remedido (2026-11-10, comandos e saídas da sessão): `python tools/godot_ref/comparar_aoe.py <godot> <nossa>` exit 1; linhas: `c ImpactFlare q40: média nossa 1505.29 | média Godot 1804.21 (SE 2.58%) | razão 0.834 (aceita 1 ± 0.15) -> FALHA`; `c ImpactParticles q40: média nossa 6030.96 | média Godot 7310.83 (SE 3.42%) | razão 0.825 (aceita 1 ± 0.15) -> FALHA`; `c ImpactFlare q45: média nossa 0.00 | média Godot 0 (não mensurável) -> não mensurável`; `d AoE01 seed 1 q45: cor nossa (91.24, 127.44, 164.09) | cor Godot (81.11, 116.23, 153.32) | diferença (10.14, 11.21, 10.77) (aceita <= 6) -> FALHA`. Captura antiga do Godot (MF1): 50 quadros com todos os pixels (77,77,77).
- BB1 (reportado pelo maker, Fable 5.2 medium, 2026-11-10; revertido sem commit): teste `billboard particles com mergulho`: vermelho `frente 102x102 (1.000), mergulho 110x92 (0.836)`, exit 8; verde `mergulho 102x102 (1.000)`. Portão desktop com a correção: exit 8, 78/79, só `baseline6g` (seis tiras: AoE01, AoE02, Projectile01 Impact e Muzzle, Projectile02 Impact e Muzzle). Descartado pelo usuário; reversão confirmada por `git status` limpo em `src/` e `tests/test_draw3d.c`.
- Pós-workstream (reportado nas mensagens de commit, não re-medido): `3d10f70` portão desktop 75/75 exit 0, web 1/1 exit 0, check_rules 0; `827dc3a` ShockwaveRings erro de área 9,0%, HalfSphere 3,5% (24 seeds, Godot 4.7.2)
</verbatim_residue>
