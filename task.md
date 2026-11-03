---
workstream_id: fase-5-rastros-tela
terminal_state: completed
from_agent: claude-haiku-5-5
updated_at: 2026-11-03T18:00:00Z
claim_policy: offer_not_claim
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fase-5-rastros-tela" policy="offer_not_claim" terminal_state="completed">
Notice (`offer_not_claim`): este bastão pertence à workstream `fase-5-rastros-tela` (encerrada). Sessões paralelas, revisões avulsas, subagentes ou perguntas rápidas NÃO devem reivindicar nem sobrescrever este arquivo sem confirmação explícita do usuário.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais
- **Terminal State:** `completed`. Fase 5 entregue; o usuário aprovou os três efeitos de referência ("estão aprovados"). Todas as fases do `PLANO_VFX.md` (0 a 5) estão entregues.
- **Entregue (Fase 5):**
  - [measured] Etapas A–D, cada uma com checker em APPROVE: `cc7fdbc` (editor amigável: timeline, painel, atalhos, desfazer), `85dec7f` (rastro), `5113923` (camada screen: shake e pós), `70c7cf0` (efeitos impacto, aura e projétil).
  - [measured] Correções depois da revisão do usuário (sem checker): `a4fff14` (tira legível, fundo xadrez), `a7ac0e1` (`aberracao.fs`: alfa = máximo das três amostras), `26c2d25` (`vfx_capture_strip(every, on_stage)`: tira sobre o palco; `vfxcore` agora linka `stage`).
  - [measured] `3f9fc45`: `vfx/impacto.json` e `vfx/projetil.json` ajustados pelo usuário e aprovados.
  - [measured] Portão `exit 0`; ctest `100% tests passed out of 24`.
  - [measured] Navegador: a tira do `impacto` sobre o palco escuro mostra partículas laranja e anel limpo, sem franja verde nem borda preta.

## 2. Trabalho In-Flight & Métricas
- **Processos pendentes:** preview `vfx-web` (porta 8765) rodando.
- **Árvore de trabalho:** sem código pendente; só os arquivos de memória atualizados por este `/compact`.

## 3. Próximos Passos & Instruções Condicionais
- [ ] **Condicional:** o próximo trabalho é decisão do usuário; todas as fases do plano estão entregues. Para qualquer fase ou recurso novo, apresentar o plano e esperar aprovação antes de codar.
- [ ] Limitações conhecidas do runtime: toda camada nasce no centro do palco (falta origem por camada; afeta o projétil); partículas não seguem o rastro; o flash só tinge o sprite alvo; as partículas da aura piscam na volta do loop; o flipbook ainda usa o placeholder `fx_teste` (falta spritesheet real).
- [ ] Gatilhos de extração: `src/vfx_json.c` com 450 linhas e `tests/test_screen.c` com 468 linhas (limite 500).
- [ ] Achados LOW da Fase 5: Ctrl+Z segurado pula passos; a seleção depois de desfazer uma reordenação fica no índice, não na camada; Ctrl+S pode salvar valor que o runtime recusa; os testes `efeito_*` não pegam nome de uniform errado; ordem canônica de chaves para uniforms chamados `width`, `x` ou `y`; culling não reativado sem teste; render textures `pp` nunca liberadas; `get_int_range` com 5 parâmetros.
- [ ] Achados LOW anteriores (Fases 1, 3 e 4): ver `.ai/sessions/2026-11-03-01-fases-2-a-4.md` e o protótipo duplicado em `vfx_shader.h`.
- [ ] Validar a spritesheet no load de `vfx_load_json` (hoje o erro só aparece no desenho).
- [ ] Configurar remoto e enviar os commits quando o usuário indicar o destino (nenhum remoto configurado).
- [ ] Commitar os arquivos de memória quando o usuário pedir.

## 4. Acesso e Verificação
- **Comando de verificação:** `cmake --workflow --preset desktop && cmake --workflow --preset web`
- **Preview web:** `.claude/launch.json`, configuração `vfx-web` (`python server/serve.py --port 8765`). Mudança em `web/shell.html` exige o build web; mudança em `shaders/*.fs` só exige recarregar a página.
- **Testes de GPU:** `vfx_load_json` mantém o frame atual; chame `vfx_seek(0)` depois do load (ver `.ai/gotchas/load-json-mantem-frame.md`).
- **Credenciais:** nenhuma.

## 5. Verbatim Residue
<verbatim_residue>
- PATH: src/vfx.c, src/vfx.h, src/vfx_screen.c, src/vfx_screen.h, src/vfx_trail.c, src/vfx_trail.h, src/vfx_json.c, src/vfx_params.c, src/stage.c, src/stage.h, src/main.c, shaders/aberracao.fs, shaders/aura.fs, vfx/impacto.json, vfx/aura.json, vfx/projetil.json, web/app.js, web/painel.js, web/timeline.js, web/efeito.js, web/shell.html, CMakeLists.txt, PLANO_VFX.md, tests/test_screen.c, tests/test_strip.c, tests/test_shader.c, tests/test_trail.c, tests/test_trail_draw.c, tests/test_stage_bg.c, tests/test_editor.js
- COMMIT: 3f9fc45 (branch master; anteriores 26c2d25, a7ac0e1, a4fff14, 70c7cf0, 5113923, 85dec7f, cc7fdbc, f2066b5)
- COMMAND: cmake --workflow --preset desktop && cmake --workflow --preset web
- RESULT: 100% tests passed out of 24; exit 0
- ERROR_LINE (Red, resolvido): FAIL franja vermelha opaca
- ERROR_LINE (Red, resolvido): FAIL franja vermelha: esperado (255,0,0), obtido (0,0,0)  [causa: frame 22 herdado do teste anterior; corrigido com vfx_seek(0)]
- ERROR_LINE (Red, resolvido): FAIL centro: sprite do palco: esperado (255,140,0), obtido (255,255,255)  [partículas no centro no quadro 0; checar no quadro 1]
- NOTA: a tira transparente encolhia para 304x43 px sobre fundo #000 e parecia preta; a captura estava certa (2560x360).
- NOTA: aberração cromática sobre fundo transparente deixa só a cópia verde (alfa do centro) ou borda preta (alfa máximo); por isso o editor captura a tira sobre o palco (on_stage = 1).
</verbatim_residue>
