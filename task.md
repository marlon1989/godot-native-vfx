---
workstream_id: lows-lotes-a-e
terminal_state: completed
from_agent: claude-opus-5-5
updated_at: 2026-11-07
consolidated_by: agent (claude-haiku-5-5, /compact)
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-6-demo-godot-3d" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): bastão da workstream `fase-6-demo-godot-3d`. Sessões paralelas, perguntas rápidas e subagentes NÃO o reivindicam nem sobrescrevem sem confirmação do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- `completed`. Fase 6 (6A–6G), 6H, LOW A–D e T1–T4 entregues; detalhes em `.ai/sessions/2026-11-04-03-testes-e-roteamento.md` e `.ai/concepts/historico-e-decisoes.md`.
- Teste de deriva D1–D4 entregue em `6dc013c`; detalhes em `.ai/sessions/2026-11-04-04-exports-e-glob.md`.
- Espelho do shell, `git diff --check` e cópia web por glob (E1–E4) entregues em `414424e`.
- [measured] Portão: desktop 63/63, web exit 0 após `414424e`; `check_rules` 0 violações.
- Passos R1–R3 e V1 concluídos com sucesso; portão 100% verde nos workflows desktop e web.
- Auditoria de `b71423a`: BLOCKING 1–2 (`eadd3d4`, `df6d9ed`) e SF3–SF6 (`7319f66`) fechados; detalhes em `.ai/sessions/2026-11-07-01-lows-lote-a.md`.
- Lote A dos LOWs fechado em `fa37d68` (checker APPROVE na rodada 2).
- Lote B dos LOWs fechado em `af5e3bc` (checker APPROVE na rodada 1): `tem_camadas` usa `vfx_parse`.
- Lote C dos LOWs fechado em `c703c5f` (REJECT na rodada 1, APPROVE nas rodadas 2 e 3): conserto por fixture na paridade, pré-condição e corte de custo no `reload`.
- Lote D dos LOWs fechado em `f827abe` (checker-critical APPROVE na rodada 1): espelho do shell com atributos, `build/web` sem JS velho, `git_check` sem depender de `core.autocrlf`.
- Lote E dos LOWs fechado em `ad0fb3e` (checker APPROVE na rodada 1): `novo()` e `irPara()` incrementam `geracao`.
- [measured] Portão após `ad0fb3e`: desktop 64/64 exit 0, web 1/1 (`wasm_paridade`) exit 0; `check_rules` 0 violações.

## 2. Trabalho In-Flight & Métricas
- Nada em andamento. Lotes de LOW A–E fechados (2026-11-07). Lição do Lote C: maker roda tudo em primeiro plano; o manager confere processos vivos antes do portão. Push só com o usuário (sem remoto).

## 3. Próximos Passos & Instruções Condicionais
Nenhuma instrução condicional ditada pelo usuário.
- [ ] Faíscas 3D finas demais (Godot: traços grossos): explica o q25 do AoE01 e o AoE02 amarelo.
- [ ] Projectile sem referência do Godot (falta driver que dispare contra a parede); trail3d sem linearização.
- [ ] Importador não segue `instance=` (medições colam câmera e glow da cena à mão).
- [ ] Conferir a barra da timeline cortada em `end`.
- LOWs de C (verificados em 2026-11-07 contra `e4aee74`; `ctest -R "^(shader_header|hdr_dissolve|shader|layer_end|vfx_json)$"` 5/5, exit 0):
  - [x] [measured] Protótipo duplicado em `src/vfx_shader.h`: fechado (`vfx_shader.h:9-28`, cada protótipo uma vez); teste `test_shader_header.c` (`check_sem_duplicatas`).
  - [x] [measured] `test_hdr_dissolve.c` sem checar `img.data`: fechado (`test_hdr_dissolve.c:114` e `:61`).
  - [x] [measured] Erro de shader interno preso em `vfx_last_error`: fechado (`vfx.c:107` chama `vfx_shader_clear_errors`; `vfx_shader.c:186-191` limpa só slots `__`); teste `test_shader.c` (`test_internal_error_does_not_leak`). [inferred] Ressalva sem defeito visível: parse falho não limpa, mas `last_error` do parse tem prioridade (`vfx.c:120`); sem efeito carregado nada desenha shader interno.
  - [x] [inferred] Rastro do projétil corta em seco no quadro 90: fiel ao Godot, não é defeito. `TrailBright`/`TrailDark` são filhos da raiz em `Prefabs/vfx_Projectile01.tscn:823,843` e `Scripts/ProjectileMove.gd` chama `queue_free()` no contato, então no Godot o rastro também some na hora. Nosso corte (`src/vfx_layer.h:8-11`) já é travado por `test_trail_end` (`tests/test_layer_end_draw.c:174-200`). Não medido no Godot. Usuário decidiu em 2026-11-07: fechar como fiel.
  - [x] [measured] Shader de usuário sem `×8` sai escuro: contrato mantido (`PLANO_VFX.md:149`, "Cor HDR (6F)"); o shader de usuário multiplica por `u_hdr`. Lote A, commit `fa37d68`: `test_usuario_hdr` em `tests/test_material3d.c` (S_SEM 16,8,4; S_COM 128,64,32; padrão 128,64,32; só srgb) e aviso nos `godot_*.fs`. Mutante sem a divisão por 8 no vértice derrubou o teste. Checker APPROVE na rodada 2.
- [x] [measured] `start + life > 1e6` é regra do parser desde `e4aee74` (`check_layer_timing` em `src/vfx_json_layer.c`; fixture `paridade/start_mais_life.json`, `test_layer_end.c`, `test_vfx_json.c:117`). Usuário decidiu em 2026-11-07: fica como regra.
- [x] [measured] `novo()`/`importarGodot()`/`irPara` não incrementavam `geracao` (app.js): corrigido no Lote E (`ad0fb3e`), com 3 testes vermelhos em `tests/test_low_c.js`.
- [ ] LOW `fora` do Lote E: quando desfazer/refazer ou importação recusada descarta um `abrir()` em voo, o `<select id="efeitos">` mostra o arquivo escolhido e `ARQUIVO` segue o antigo (só visual; o Salvar usa `ARQUIVO`). Usuário decidiu registrar (2026-11-07).
- [ ] LOW `fora` do Lote E (já existia): se o `abrir()` já passou do fetch e está em `aplicar` quando chega um desfazer, `ARQUIVO`/`salvo` ficam do arquivo aberto com o efeito do histórico. Janela de concorrência real; pede lote próprio com teste.
- [ ] LOWs `dentro` do Lote E: os testes do #12 conferem o estado JS e não o que foi carregado no runtime (`h.carregados`); `json: async () => JSON.parse(await texto)` tem um `await` inútil em `tests/test_low_c.js`.
- [x] [measured] Teste `reload` com ~57 s: corte feito no Lote C (`c703c5f`); 25,16 s no CTest; mutante da linha 114 de `vfx.c` continua falhando.
- [ ] `test_reload.c`: nenhum teste afirma que `vfx_load_json` MANTÉM o frame quando B é mais longo que o frame atual; um load que zerasse sempre passaria (H1 segue o frame reportado). Achado LOW `fora` do checker no Lote C, rodada 2; usuário decidiu em 2026-11-07 deixar para depois, fora do Lote C.
- [ ] Rode a ampliação quando o link web passar a gerar outro `.js` de runtime (ex.: `-sPTHREADS` gera `index.worker.js`): a limpeza do `CMakeLists.txt` (ramo EMSCRIPTEN) só poupa `index.js` e apagaria o novo; ampliar o regex para `/index(\.[a-z]+)?\.js$` e o subteste de `tests/wasm_paridade.js`. LOW `fora` do Lote D; usuário decidiu em 2026-11-07 só registrar.
- [ ] Rode a ampliação quando `web/shell.html` passar a usar `SRC=` maiúsculo, `src` sem aspas ou `<script>` dentro de comentário: o regex de `scripts_carregados` (`tests/test_exports.py`) não cobre esses casos. LOW `fora` do Lote D; usuário decidiu em 2026-11-07 só registrar.
- Ordem dos lotes de LOW (instrução do usuário, 2026-11-07): A (VFX), B (test_reload), C (SHOULD-FIX 3–6 + custo), D (E1–E4), E (`geracao`). Um lote por vez; commit só após APPROVE; push só com o usuário; teto de 3 rodadas por lote; achado fora da spec ou causado pela correção anterior: parar e perguntar; `/compact` ao fim de cada lote.
- [ ] Remoto: configurar e enviar quando o usuário indicar o destino.
- [ ] Licença dos assets GAP_VFX_BeginnerCourse e GPUTrail não verificada.

## 4. Acesso e Verificação
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`.
- **Preview web:** `.claude/launch.json`, configuração `vfx-web`.
- **Testes de GPU:** `vfx_seek(0)` depois do load (`.ai/gotchas/load-json-mantem-frame.md`). **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- COMMIT: 2243fb5 (T1–T4), 81730d0 (check_rules), 39bcb42 (split de testes), 0164ac0 (roteamento), 6dc013c (exports e glob), 414424e (E1–E4)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT (após 414424e, medido): 100% tests passed out of 63; desktop exit 0; web exit 0
- RESULT (R1–R3 e V1): concluídos com sucesso; portão 100% verde.
- COMMIT: eadd3d4 (pycache), df6d9ed (guarda do reload), 7319f66 (SF3–SF6), fa37d68 (Lote A), af5e3bc (Lote B), c703c5f (Lote C), f827abe (Lote D), ad0fb3e (Lote E)
- RESULT (após ad0fb3e, medido): desktop "100% tests passed out of 64", exit 0; web "100% tests passed out of 1", exit 0
- COMMAND (Passo 0): ctest --test-dir build/desktop -R "^(shader_header|hdr_dissolve|shader|layer_end|vfx_json)$" → 5/5, exit 0
</verbatim_residue>
