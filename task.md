---
workstream_id: fase-6-demo-godot-3d
terminal_state: completed
from_agent: claude-opus-5-5
updated_at: 2026-11-04T03:00:00-03:00
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-6-demo-godot-3d" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): este bastão pertence à workstream `fase-6-demo-godot-3d`. Sessões paralelas, revisões avulsas, subagentes ou perguntas rápidas NÃO devem reivindicar nem sobrescrever este arquivo sem confirmação explícita do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- **Terminal State:** `completed`. Fase 6 entregue até a 6G; achados LOW corrigidos em quatro lotes (Contract-First, checker APPROVE em cada). Último commit: `1b16858`.
- **Correção dos LOWs (lotes A–D):**
  - [measured] A `ab662a8`: testes de `end` (flipbook, flash, screen, rastro 3D), fronteiras de start/end, `test_nan` na imagem inteira + `test_nan_com_halo`, `test_hdr_dissolve`. Só testes.
  - [measured] B `86814ad`: erro em campo da raiz cita a linha real (scanner de chave de nível 1); `draw_flash` centraliza sprite ímpar; `vfx_shader_error` mostra erro de slot interno `__`; `start` fracionário segue recusado (importador já arredonda: caracterização em `test_godot_quadros.js`).
  - [measured] C `77b30f9`: painel expõe `end` (vazio remove) e `follow` (só 3D; remarcar remove); contador de geração em `abrir`/`carregarShaders`; `fimDaCamada` com `!== undefined`. Roteiro manual M1–M5 conferido no navegador (rAF trocado por timer, pane oculto).
  - [measured] D `1b16858`: `sprites/testes` fora do pacote web (100→99 arquivos, −71 B), via `SHELL:--exclude-file`. #13 já estava resolvido.
  - [measured] Portão após o lote D: desktop 40/40, web exit 0 (`gate-low-d2.log`).
- **Entregue (Fase 6):**
  - [measured] 6A `71cadf2`: importador `.tscn` → JSON, 22 testes, `sprites/demo` no git (sem `.godot/`).
  - [measured] 6B `83d369e`: palco 3D com câmera, billboards, seletor "Importar Godot"; pacote web de 76 MB para 11 MB.
  - [measured] 6C `262fbb1`: partículas 3D em CPU com colisão no chão; checker APPROVE na segunda rodada; 27/27 no portão.
  - [measured] 6D `b5d8ef0`: materiais dos Visual Shaders portados e meshes `.obj`; checker APPROVE na terceira rodada; 29/29 no portão.
  - [measured] 6E `b8a7f5f`: movimento do efeito e rastro GPUTrail; checker APPROVE na segunda rodada; 32/32 no portão.
  - [measured] 6F `70b42ef`: glow e cor HDR; o commit `9906e53` foi reprovado pela auditoria por contrato e corrigido com patch; checker APPROVE na quarta rodada; 34/34 no portão desktop; web exit 0.
  - [reported] 6F, medido pelo checker na web: energia do halo E(1)=2.31 < E(2)=13.84 < E(4)=64.28; `vfx_last_error` vazio em GLSL ES 3.00.
  - [reported] 6G `4dc6449`: composição de muzzle e impacto no projétil; `end` e `follow` por camada; `VFX_MAX_LAYERS` 16→32; checker APPROVE na rodada 1; portão desktop 38/38 e web exit 0 (saída do maker e do checker, sobre a árvore do commit; não rerodado depois).
  - [measured] 6G na página: os 8 prefabs e `VFX_Sparks` importam, carregam e geram a tira sem erro; Projectile01 com 23 camadas e Projectile02 com 24, duração 300.
- **Verificação no navegador desta sessão:** [measured] AoE01 e VFX_Sparks importam sem erro; o AoE01 sai azulado após a 6F; o Projectile01 anda com `motion.velocity` [0,0,-14].

## 2. Trabalho In-Flight & Métricas
- Árvore com `task.md`, `PROJECT_MEMORY.md`, `.ai/index.md` e `.ai/sessions/` ainda sem commit (só memória; não é código).
- Nenhum maker ou checker em andamento.
- Servidor `vfx-web` (porta 8765) iniciado nesta sessão para verificação.
- [reported] Memória de 6G: `VfxEffect` 108376 → 216856 B; `.bss` de `vfx.c.obj` 2.4 → 4.8 MB; sem novo `ALLOW_MEMORY_GROWTH` (já existia).

## 3. Próximos Passos & Instruções Condicionais
- [ ] Conferir visualmente a barra da timeline cortada em `end` (a função `fimDaCamada` devolve 90 para o projétil; a captura não deixou ver).
- [ ] LOWs fora dos lotes (lote E, opcional): rastros do projétil cortam em seco no quadro 90; shader de usuário sem o `×8` sai escuro (nota no PLANO).
- [ ] Decidir se `start + life > 1e6` vira regra do parser (hoje não existe; `test_layer_end.c` só caracteriza).
- [ ] shortcut: `novo()`/`importarGodot()`/`irPara` não incrementam `geracao` (app.js); um `abrir` em voo pode sobrescrever o efeito recém-criado. Correção: `++geracao` antes de atribuir `efeito` + teste vm.
- [ ] LOWs novos aceitos: erro de shader interno fica em `vfx_last_error` até recarregar o slot (mesmo com glow desligado); protótipo duplicado de `vfx_shader_lacks_uniform` em `src/vfx_shader.h`; `soma` em `test_hdr_dissolve.c` não checa `img.data` nulo.
- [ ] Limitações conhecidas: nós `instance=` das cenas `VFX_AoE` e `VFX_Projectile` ainda não são seguidos pelo importador; colisão física real fora do escopo (tempo fixo de 90 quadros); comparação com capturas do Godot não feita.
- [ ] Configurar remoto e enviar os commits quando o usuário indicar o destino (nenhum remoto configurado).
- [ ] Licença dos assets do curso GAP_VFX_BeginnerCourse e do GPUTrail não verificada (`sprites/demo` está no git).
- [ ] Commitar os arquivos de memória quando o usuário pedir.

## 4. Acesso e Verificação
- **Comando de verificação:** `cmake --workflow --preset desktop && cmake --workflow --preset web`
- **Preview web:** `.claude/launch.json`, configuração `vfx-web` (`python server/serve.py --port 8765`). Mudança em `web/shell.html` exige o build web; mudança em `shaders/*.fs` só exige recarregar a página.
- **Testes de GPU:** `vfx_load_json` mantém o frame atual; chame `vfx_seek(0)` depois do load (ver `.ai/gotchas/load-json-mantem-frame.md`).
- **Grafo:** `graphify update` rodado nesta sessão, antes da 6G; não houve mudança relevante em `graphify-out/` na última atualização.
- **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- PATH: src/vfx_json_layer.c, src/vfx_layer.h, src/vfx.c, src/vfx.h, src/vfx_3d.c, src/vfx_particles3d.c, src/vfx_particles3d.h, src/vfx_trail3d.c, src/vfx_screen.c, src/vfx_json.c, src/vfx_json_int.h, web/godot_prefab.js, web/godot_import.js, web/timeline.js, web/efeito.js, web/shell.html, tests/test_godot_prefab.js, tests/test_layer_end.c, tests/test_layers32.c, tests/test_follow3d.c, tests/test_baseline6g.c, tests/test_web.js, tests/test_godot_import.js, tests/fixtures/6g/, CMakeLists.txt
- COMMIT: 1b16858 (lotes LOW: ab662a8, 86814ad, 77b30f9, 1b16858; 6G 4dc6449; anteriores 70b42ef, 9906e53, b8a7f5f, b5d8ef0, 262fbb1, 83d369e, 71cadf2)
- RESULT (lote D, medido): 100% tests passed out of 40; GATE_EXIT=0
- NOTA: contratos LOW-A..D ficaram no scratchpad da sessão (não versionados).
- NOTA: Fase 1 LOWs (#10 erro da raiz, #11 flash ímpar) corrigidos no lote B; #12 recargas concorrentes no lote C.
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT (6G, reportado): 38/38 ctest; web exit 0; JS 99/99 com VFX_PARSE_CHECK=build/desktop/parse_check.exe
- NOTA: o `9906e53` foi reprovado pela auditoria por contrato (REJECT na rodada 1 e 2) e corrigido com patch; não foi revertido.
- NOTA: a cor HDR das partículas 3D divide por 8 no vértice (decisão do usuário); cores LDR perdem até 4/255.
- NOTA: git avisou CRLF/LF em vários arquivos da 6G (warning, não erro).
</verbatim_residue>
