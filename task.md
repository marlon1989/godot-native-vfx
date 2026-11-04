---
workstream_id: fase-6-demo-godot-3d
terminal_state: completed
from_agent: claude-opus-5-5
updated_at: 2026-11-04T18:00:00-03:00
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-6-demo-godot-3d" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): este bastão pertence à workstream `fase-6-demo-godot-3d`. Sessões paralelas, revisões avulsas, subagentes ou perguntas rápidas NÃO devem reivindicar nem sobrescrever este arquivo sem confirmação explícita do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- **Terminal State:** `completed`. Fase 6H (fidelidade de cor ao Godot) entregue em três lotes, cada um com checker APPROVE. Último commit: `360c7a9`.
- **Fase 6H (referência: Godot 4.7.2 em C:\Users\marli\OneDrive\Documentos\Godot_v4.7.2-stable_win64, modo filme; driver em `tools/godot_ref/`):**
  - [measured] H1 `ee73e18`: `color_space: "linear"` (albedo e cor do vértice em linear, encode sRGB no `compose`, palco linearizado); importador emite `color_space`, `material.vertex_srgb` e `camera` (current). srgb byte a byte igual (baseline `tests/fixtures/6h/`).
  - [measured] H2 `5009a31`: glow do Godot 4.7.2 (reduções + gaussiano 9 taps em RGBA16F, smoothstep depois do borrão, soma bicúbica); `levels` de 7; padrões 4.7.2 no importador (`web/godot_glow.js`). Oráculo `tests/fixtures/6h2/` validado no Godot real (campo 0,25: 137/180/144 vs 137,0/180,5/144,5).
  - [measured] H3 `360c7a9`: dupla conversão da cor da partícula (`color_value : source_color` no ParticleProcessMaterial + `vertex_color_is_srgb`): `u_hdr = s2l(clamp(cor,0,8))`, vértice só com a rampa.
  - [measured] Aceite (referência sem cenário: chão/névoa/céu fora, fundo 24,24,32, glow on; câmera current de VFX_AoE.tscn colada à mão; pico média 7×7; posição = centroide de luma ≥ máx−2): AoE01 q70 (255,255,255)/(343,227) = Godot (255,255,255)/(343,228); q90 (132,255,255)/(342,227) = Godot igual. q25 FALHA: nosso (60,240,248)/(348,222) vs Godot (188,255,255)/(377,233), porque o pico do Godot cai numa faísca e as nossas faíscas são finas (diferença de forma, fora da 6H).
  - [measured] Portão final: desktop 55/55 (testes JS separados em `js_*`), web exit 0.
  - Política de testes nova do usuário em `d0a95f4`; macro `add_vfx_test` corrigida (endif; 77 só com `VFX_ALLOW_GL_SKIP`).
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
- Nenhum maker ou checker em andamento. Contratos 6H-H1..H3 ficaram no scratchpad da sessão (não versionados); oráculos versionados em `tests/fixtures/6h*/`.
- Quadros de referência do Godot copiados para `build/web/__ref/` (ignorado pelo git; pode apagar).
- [reported] Memória de 6G: `VfxEffect` 108376 → 216856 B; `.bss` de `vfx.c.obj` 2.4 → 4.8 MB; sem novo `ALLOW_MEMORY_GROWTH` (já existia).

## 3. Próximos Passos & Instruções Condicionais
- [ ] Plano de testes T1–T4 (extraído de akitaonrails/rea-launcher-sdk, docs/STANDARDS.md L477/L518/L537) aguarda aprovação do usuário: T1 sem skip silencioso de Node (`FATAL_ERROR` salvo `VFX_ALLOW_SKIP`); T2 `tools/regen_fixtures.js` + `VFX_UPDATE_BASELINE=1` + `.gitattributes` (fixtures eol=lf, png binary); T3 `tools/check_rules.py` (func-len, params, file-len) com `--explain` e `.vfx-check-waivers` (só o usuário adiciona); T4 `tests/test_godot_ref.c` contra números de `tests/fixtures/godot_ref/aoe.json` gerados pelo Godot (q70/q90 de AoE01 e AoE02).
- [ ] Forma das faíscas 3D: as do Godot são traços grossos, as nossas agulhas finas (curva de escala XYZ / align_y?); explica o q25 do AoE01 e a explosão do AoE02 mais amarela. Investigar com camada isolada (`Run2.gd -- AoE noglow ImpactParticles`).
- [ ] Projectile sem referência: a cena VFX_Projectile empilha os 6 prefabs na origem; precisa de driver que dispare o projétil contra a parede (SpawnProjectile). trail3d continua sem linearização (shortcut em `vfx_3d.c`).
- [ ] Importador não segue `instance=` (AoE01 sem câmera nem glow: a medição cola os da cena à mão).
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
- COMMIT: f6cc6be (CLAUDE.md com bloco RTK enxuto; ce831d2 memória da 6H)
- NOTA: hook global do rtk instalado com `rtk init -g --hook-only --auto-patch` (backups `~/.claude/settings.json.bak-rtk` e `.bak`); vale após reiniciar o Claude Code. [measured] `rtk gain --project`: 226 comandos, 17,1K tokens salvos (32,9%).
- COMMIT 6H: 360c7a9 (6H: ee73e18 H1, 5009a31 H2, d0a95f4 política, 360c7a9 H3)
- RESULT (6H-H3, medido): 100% tests passed out of 55; GATE_EXIT=0
- NOTA: Godot converte a cor da partícula duas vezes (source_color + vertex_color_is_srgb); a névoa volumétrica escurecia o render de referência e foi tirada da comparação.
- COMMIT anterior: 1b16858 (lotes LOW: ab662a8, 86814ad, 77b30f9, 1b16858; 6G 4dc6449; anteriores 70b42ef, 9906e53, b8a7f5f, b5d8ef0, 262fbb1, 83d369e, 71cadf2)
- RESULT (lote D, medido): 100% tests passed out of 40; GATE_EXIT=0
- NOTA: contratos LOW-A..D ficaram no scratchpad da sessão (não versionados).
- NOTA: Fase 1 LOWs (#10 erro da raiz, #11 flash ímpar) corrigidos no lote B; #12 recargas concorrentes no lote C.
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT (6G, reportado): 38/38 ctest; web exit 0; JS 99/99 com VFX_PARSE_CHECK=build/desktop/parse_check.exe
- NOTA: o `9906e53` foi reprovado pela auditoria por contrato (REJECT na rodada 1 e 2) e corrigido com patch; não foi revertido.
- NOTA: a cor HDR das partículas 3D divide por 8 no vértice (decisão do usuário); cores LDR perdem até 4/255.
- NOTA: git avisou CRLF/LF em vários arquivos da 6G (warning, não erro).
</verbatim_residue>
