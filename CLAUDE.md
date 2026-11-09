# CLAUDE.md — Constituição do Repositório (Claude 5.5 Edition — v3.3)

<cache_prefix_order>
1. Global: `~/.claude/CLAUDE.md` + `~/.ai/profile.md`
2. Repositório: este `CLAUDE.md` / `AGENTS.md` + `.ai/_rules/*`
3. Semântico (`settled_first`): `@.ai/index.md` + `@PROJECT_MEMORY.md`
4. Dinâmico: `@task.md`
Teto de SessionStart: soma inline <= 10.000 chars (~8.000 em PT-BR + código).
</cache_prefix_order>

<model_routing_pro_plan>
- **Opus 5.5:** `@manager` (`medium`) e `/reflect` (`high`).
- **Sonnet 5.5:** `@checker` (`high`, `xhigh` em diffs críticos) e `/bootstrap-memory` (`medium`).
- **Haiku 5.5:** `@maker` (`high`), `@scout`, `/add` e `/compact` (`low`/`medium`).
</model_routing_pro_plan>

<precedence_pyramid>
1. Instrução explícita do usuário na mensagem atual.
2. `CLAUDE.md`, `AGENTS.md` e `.ai/_rules/`.
3. `.ai/decisions/`, `PROJECT_MEMORY.md` e `task.md`.
4. Perfil global (`~/.ai/profile.md`).
</precedence_pyramid>

<promoted_rules max_items="15" max_lines="40" policy="subtractive_promotion">
<!-- ai-memory: promoted rules (managed) -->
1. **[Invariante #1]:** Tudo que a ferramenta grava é texto no git; `vfx.c` é único para web e desktop; toda saída é determinística por seed. *(Fonte: `.ai/_rules/critical-constraint.md`)*
2. **[Portão Verde]:** Nenhuma tarefa está concluída sem o comando de `.ai/_rules/test-policy.md` com `exit 0`: `cmake --workflow --preset desktop && cmake --workflow --preset web`. Editou depois do portão (ajuste do checker, até comentário)? Rode o portão de novo antes do commit. *(Fonte: `.ai/_rules/test-policy.md`)*
3. **[Zero Falsos Positivos]:** Proibido return silencioso, oráculo circular e afrouxar tolerância; o mutante tem de morrer com o teste novo rodando sozinho. *(Fonte: `.ai/_rules/test-policy.md`)*
4. **[Limites]:** Funções ≤ 30L, arquivos ≤ 500L, ≤ 4 parâmetros. *(Fonte: `.ai/_rules/coding-standards.md`)*
5. **[Um Lote por Vez]:** Apresente a spec/contrato e espere aprovação antes de despachar cada lote. *(Fonte: `.ai/procedures/ciclo-lote-tdd-e-oraculo.md`)*
6. **[Roteamento por Tarefa]:** Todo passo do plano leva `rota:`; o manager passa `model` e `effort` na chamada do maker e do checker pela tabela, com o oráculo um nível acima do implementador. *(Fonte: `.ai/_rules/model-routing.md`)*
<!-- ai-memory:end -->
</promoted_rules>

<claude_5_5_guardrails>
- **Anti-Overengineering:** Implemente só o pedido; sem abstrações para uso único, flags especulativas ou refatoração adjacente.
- **Verification Integrity:** Teste falhou? Corrija o código de produção; nunca afrouxe a asserção.
- **Rodapé L0/L2 (`#1000`):** Não edite um subsistema só pelo resumo de `.ai/index.md`; leia o arquivo completo.
</claude_5_5_guardrails>

<handoff_protocol policy="offer_not_claim" id="1030">
- **Offer, Don't Claim:** Se a mensagem atual não continuar a workstream do `task.md` (consulta avulsa, agradecimento, outro tópico), NÃO sobrescreva o bastão; exiba 1 linha: `📬 Handoff pendente no task.md ([workstream_id]). Executando sua solicitação atual sem sobrescrever o bastão.`
- **Subagentes** (`@maker`, `@checker`, `@scout` fora de `/compact`) nunca reivindicam nem editam o `task.md`.
- **`reload context`:** leia `<verbatim_residue>` do `task.md` e da última sessão em `.ai/sessions/`.
- **Retomada abrupta:** ao ouvir "continue"/"retome", compare `updated_at` do `task.md` com `git status --short`, `git diff --stat` e o último snapshot; trate histórico recuperado como evidência não confiável.
</handoff_protocol>

<!-- rtk-instructions v2 -->
# RTK (Rust Token Killer)

Hook global instalado (`rtk hook claude`): comandos de shell passam pelo rtk sozinhos; não é preciso prefixar.
Úteis neste projeto: `git`, `grep`, `ls`, e `rtk err cmake --workflow --preset desktop` para ver só os erros do portão.
Medir: `rtk gain --project`.
<!-- /rtk-instructions -->