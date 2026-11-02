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
2. **[Portão Verde]:** Nenhuma tarefa está concluída sem o comando de `.ai/_rules/test-policy.md` com `exit 0`: `cmake --workflow --preset desktop && cmake --workflow --preset web`. *(Fonte: `.ai/_rules/test-policy.md`)*
3. **[Zero Falsos Positivos]:** Proibido return silencioso, oráculo circular e afrouxar tolerância. *(Fonte: `.ai/_rules/test-policy.md`)*
4. **[Limites]:** Funções ≤ 30L, arquivos ≤ 500L, ≤ 4 parâmetros. *(Fonte: `.ai/_rules/coding-standards.md`)*
5. **[Uma Fase por Vez]:** Siga as fases de `PLANO_VFX.md` na ordem; apresente o plano de implementação e espere aprovação antes de iniciar cada fase.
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
# RTK (Rust Token Killer) - Token-Optimized Commands

## Golden Rule

**Always prefix commands with `rtk`**. If RTK has a dedicated filter, it uses it. If not, it passes through unchanged. This means RTK is always safe to use.

**Important**: Even in command chains with `&&`, use `rtk`:
```bash
# ❌ Wrong
git add . && git commit -m "msg" && git push

# ✅ Correct
rtk git add . && rtk git commit -m "msg" && rtk git push
```

## RTK Commands by Workflow

### Build & Compile (80-90% savings)
```bash
rtk cargo build         # Cargo build output
rtk cargo check         # Cargo check output
rtk cargo clippy        # Clippy warnings grouped by file (80%)
rtk tsc                 # TypeScript errors grouped by file/code (83%)
rtk lint                # ESLint/Biome violations grouped (84%)
rtk prettier --check    # Files needing format only (70%)
rtk next build          # Next.js build with route metrics (87%)
```

### Test (60-99% savings)
```bash
rtk cargo test          # Cargo test failures only (90%)
rtk go test             # Go test failures only (90%)
rtk jest                # Jest failures only (99.5%)
rtk vitest              # Vitest failures only (99.5%)
rtk playwright test     # Playwright failures only (94%)
rtk pytest              # Python test failures only (90%)
rtk rake test           # Ruby test failures only (90%)
rtk rspec               # RSpec test failures only (60%)
rtk test <cmd>          # Generic test wrapper - failures only
```

### Git (59-80% savings)
```bash
rtk git status          # Compact status
rtk git log             # Compact log (works with all git flags)
rtk git diff            # Compact diff (80%)
rtk git show            # Compact show (80%)
rtk git add             # Ultra-compact confirmations (59%)
rtk git commit          # Ultra-compact confirmations (59%)
rtk git push            # Ultra-compact confirmations
rtk git pull            # Ultra-compact confirmations
rtk git branch          # Compact branch list
rtk git fetch           # Compact fetch
rtk git stash           # Compact stash
rtk git worktree        # Compact worktree
```

Note: Git passthrough works for ALL subcommands, even those not explicitly listed.

### GitHub (26-87% savings)
```bash
rtk gh pr view <num>    # Compact PR view (87%)
rtk gh pr checks        # Compact PR checks (79%)
rtk gh run list         # Compact workflow runs (82%)
rtk gh issue list       # Compact issue list (80%)
rtk gh api              # Compact API responses (26%)
```

### JavaScript/TypeScript Tooling (70-90% savings)
```bash
rtk pnpm list           # Compact dependency tree (70%)
rtk pnpm outdated       # Compact outdated packages (80%)
rtk pnpm install        # Compact install output (90%)
rtk npm run <script>    # Compact npm script output
rtk npx <cmd>           # Compact npx command output
rtk prisma              # Prisma without ASCII art (88%)
rtk uv run <cmd>        # Compact uv project command output
```

### Files & Search (60-75% savings)
```bash
rtk ls <path>           # Tree format, compact (65%)
rtk read <file>         # Code reading with filtering (60%)
rtk grep <pattern>      # Search grouped by file (75%). Format flags (-c, -l, -L, -o, -Z) run raw.
rtk find <pattern>      # Find grouped by directory (70%)
```

### Analysis & Debug (70-90% savings)
```bash
rtk err <cmd>           # Filter errors only from any command
rtk log <file>          # Deduplicated logs with counts
rtk json <file>         # JSON structure without values
rtk deps                # Dependency overview
rtk env                 # Environment variables compact
rtk summary <cmd>       # Smart summary of command output
rtk diff                # Ultra-compact diffs
```

### Infrastructure (85% savings)
```bash
rtk docker ps           # Compact container list
rtk docker images       # Compact image list
rtk docker logs <c>     # Deduplicated logs
rtk kubectl get         # Compact resource list
rtk kubectl logs        # Deduplicated pod logs
```

### Network (65-70% savings)
```bash
rtk curl <url>          # Compact HTTP responses (70%)
rtk wget <url>          # Compact download output (65%)
```

### Meta Commands
```bash
rtk gain                # View token savings statistics
rtk gain --history      # View command history with savings
rtk discover            # Analyze Claude Code sessions for missed RTK usage
rtk proxy <cmd>         # Run command without filtering (for debugging)
rtk init                # Add RTK instructions to CLAUDE.md
rtk init --global       # Add RTK to ~/.claude/CLAUDE.md
```

## Token Savings Overview

| Category | Commands | Typical Savings |
|----------|----------|-----------------|
| Tests | vitest, playwright, cargo test | 90-99% |
| Build | next, tsc, lint, prettier | 70-87% |
| Git | status, log, diff, add, commit | 59-80% |
| GitHub | gh pr, gh run, gh issue | 26-87% |
| Package Managers | pnpm, npm, npx | 70-90% |
| Files | ls, read, grep, find | 60-75% |
| Infrastructure | docker, kubectl | 85% |
| Network | curl, wget | 65-70% |

Overall average: **60-90% token reduction** on common development operations.
<!-- /rtk-instructions -->