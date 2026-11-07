---
type: Rule
title: Roteamento de Modelo e Esforço por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo do plano leva um rótulo `rota:`; o manager passa model e effort na chamada do maker e do checker conforme a tabela, e o oráculo fica um nível acima do implementador."
summary: "Tabela rota -> modelo/esforço do maker e do checker. Medida em 2026-11-07-04 a -08 (5 lotes: média de 1,4 rodada até APPROVE; nos 4 lotes `js` o checker rodou Sonnet high, nunca o medium da tabela antiga)."
evidence_count: 8
supporting_sessions: [2026-11-04-03, 2026-11-04-04, 2026-11-07-01, 2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08]
generated:
  by: agent:claude-sonnet-5-5
  at: 2026-11-04T00:00:00Z
valid_from: 2026-11-04T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - _rules/test-policy.md
cited_by: []
---

# Roteamento de Modelo e Esforço por Tarefa

<routing_mechanism>
- Esta regra é a instrução que autoriza o `@manager` a passar `model` e `effort` na chamada do subagente (Agent). Esses valores vencem o frontmatter de `~/.claude/agents/*.md`, que vira só o padrão para chamadas sem rótulo.
- O `/model` da conversa não muda subagentes.
- `CLAUDE.md > <model_routing_pro_plan>` continua sendo o padrão de cada papel; esta tabela o refina por tarefa. Instrução explícita do usuário na mensagem atual vence ambos.
</routing_mechanism>

<routing_table>
Todo passo de plano ou contrato recebe `rota: <nome>`. Sem rótulo, o manager escolhe uma e a escreve no plano antes de despachar.

| rota | Quando | maker | checker |
|---|---|---|---|
| `leitura` | `/add`, ler `task.md`, `git status`, "onde paramos" | Haiku, low | nenhum |
| `busca` | `@scout`: achar onde algo vive | Haiku, low | nenhum |
| `git` | commit, mensagem, `.gitattributes`, registrar teste no CMake | Haiku, low | o portão |
| `memoria` | `/compact`, `PROJECT_MEMORY.md`, sessão | Haiku, medium | nenhum |
| `js` | JS/painel/importador com teste vermelho pronto | Haiku, high | Sonnet, high |
| `refator` | refatoração local coberta pelo portão (ex.: lotes do `check_rules`) | Haiku, high | Sonnet, medium |
| `gpu-cor` | C de GPU, shader, cor, partículas 3D, glow, linear/HDR | Sonnet, high | Sonnet, high |
| `critico` | cor vs Godot, memória do wasm, servidor/protocolo, parser | Sonnet, high | Sonnet, xhigh (`checker-critical`) |
| `oraculo` | escrever teste ou fixture de referência, definir método e tolerância | Opus, high | Sonnet, high |
| `contrato` | planejar fase, escrever contrato (C-xx/T-xx), decidir escopo | Opus, medium (`@manager`) | n/a |
| `diagnostico` | divergência de cor ou forma contra o Godot | Opus, high | n/a |
| `reflexao` | `/reflect` | Opus, high | n/a |
| `bootstrap` | `/bootstrap-memory` | Sonnet, medium | n/a |
</routing_table>

<routing_rules>
1. **Oráculo acima do implementador:** quem escreve o teste ou a fixture de referência roda pelo menos um nível acima de quem implementa, para o implementador não "acertar" um oráculo errado.
2. **Subir um nível** (modelo ou esforço) quando o resultado só aparece medindo pixel ou cor, quando o checker der REJECT duas vezes seguidas na mesma tarefa, quando não houver teste que defina o alvo, ou quando o lote anterior no mesmo caminho de código tiver gerado achado causado pela correção (Lote G -> Lote H, `2026-11-07-06`/`-07`).
3. **Descer um nível** quando existe teste vermelho pronto e a mudança fica num arquivo só, ou quando é texto, memória ou git.
4. **Nunca descer o checker** de `critico` nem de uma mudança em `src/` com GPU para pagar economia do maker.
5. **Registro:** ao fechar cada tarefa, a sessão em `.ai/sessions/` anota `rota`, modelo/esforço do maker e do checker e o número de rodadas até o APPROVE. O `/reflect` usa esses números para revisar a tabela. [measured] `2026-11-07-04` a `-08`: 5 lotes, 7 rodadas, média 1,4 até APPROVE; o checker rodou Sonnet high em todos. Não medido: o que o Sonnet medium teria produzido na linha `js`; a linha subiu para high por descrever a prática, não por falha observada do medium.
6. **Aviso, não correção:** divergência entre esta tabela e o `effort` do frontmatter dos agentes (hoje `checker` em medium e `scout` sem `effort`) não é consertada por tarefa; o manager apenas passa o valor da tabela na chamada.
</routing_rules>
