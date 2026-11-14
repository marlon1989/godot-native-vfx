<#
.SYNOPSIS
    Despachante unificado Claude + Codex com roteamento AA v5.0.1 e failover automático.
.DESCRIPTION
    Despacha instruções headless exclusivamente para Claude Code CLI (Fable/Haiku/Sonnet) e
    Codex CLI (gpt-6.1-sol/gpt-6.1-terra/gpt-6-luna; requer codex-cli >= 0.169.0), mantendo
    Gemini 4 Hydrogen restrito ao orquestrador/UI do Antigravity. Consulta pipeline-advisor
    (advise.py --google 0) por papel e cotas, aplica guarda anti-inversão no juiz, modo
    read-only explícito (-Role gate_judge_auditor ou -ReadOnly) em Claude (--tools Read,Grep,Glob)
    e Codex (-s read-only), envelopes calibrados (Claude / GPT-6) e failover em rate limit, auth ou model_not_found.
#>
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Task,

    [Parameter(Position = 1)]
    [ValidateSet("auto", "fable", "sonnet", "haiku", "sol", "terra", "luna")]
    [string]$Agent = "auto",

    [Parameter(Position = 2)]
    [ValidateSet("", "low", "medium", "high", "xhigh", "max")]
    [string]$Effort = "",

    [ValidateSet(
        "",
        "orchestrator_dispatcher",
        "architect_planner",
        "systems_critical_coder",
        "standard_feature_coder",
        "terminal_automation_agent",
        "gate_judge_auditor",
        "deep_oracle_reflect",
        "memory_compactor",
        "multimodal_visual_inspector",
        "bulk_mechanical_worker"
    )]
    [string]$Role = "",

    [string]$OpenAIQuota = "",
    [string]$ClaudeQuota = "",
    [string]$FableUsed = "",

    [switch]$ReadOnly,
    [switch]$RawPrompt,
    [switch]$NoFallback,
    [switch]$DryRun
)

if (Test-Path $Task -PathType Leaf) {
    Write-Host "[dispatch] Carregando prompt do arquivo: $Task" -ForegroundColor Cyan
    $Task = Get-Content $Task -Raw
}

function Resolve-RoleFromTask {
    param([string]$TaskText)
    if ($TaskText -match "(?i)(oraculo|oráculo|reflect|reflexao|reflexão|diagnostico|diagnóstico)") { return "deep_oracle_reflect" }
    if ($TaskText -match "(?i)(arquitetura|contrato|design|planejar|spec)") { return "architect_planner" }
    if ($TaskText -match "(?i)(auditar|auditoria|checker|juiz)") { return "gate_judge_auditor" }
    if ($TaskText -match "(?i)(gpu|shader|particulas3d|particles3d|trail3d|wasm|parser|c99|critico|crítico|runtime-comparador)") { return "systems_critical_coder" }
    if ($TaskText -match "(?i)(compact|memoria|memória|task\.md|PROJECT_MEMORY)") { return "memory_compactor" }
    if ($TaskText -match "(?i)(visual|png|screenshot|palco|tira|shell\.html)") { return "multimodal_visual_inspector" }
    if ($TaskText -match "(?i)(cmake|ctest|portao|portão|check_rules|test_git_check|git commit|git status)") { return "terminal_automation_agent" }
    if ($TaskText -match "(?i)(busca|scout|grep)") { return "bulk_mechanical_worker" }
    return "standard_feature_coder"
}

function ConvertFrom-AdvisorId {
    param([string]$ModelId)
    $parts = $ModelId -split "-"
    $parsedEffort = $parts[-1]
    if ($ModelId -like "claude-fable-*") { return @{ Agent = "fable"; Effort = $parsedEffort } }
    if ($ModelId -like "claude-haiku-*") { return @{ Agent = "haiku"; Effort = $parsedEffort } }
    if ($ModelId -like "claude-sonnet-*") { return @{ Agent = "sonnet"; Effort = $parsedEffort } }
    if ($ModelId -like "gpt-*-sol-*") { return @{ Agent = "sol"; Effort = $parsedEffort } }
    if ($ModelId -like "gpt-*-terra-*") { return @{ Agent = "terra"; Effort = $parsedEffort } }
    if ($ModelId -like "gpt-*-luna-*") { return @{ Agent = "luna"; Effort = $parsedEffort } }
    return $null
}

function Resolve-FallbackRoute {
    param([string]$TargetRole)
    switch ($TargetRole) {
        "deep_oracle_reflect"    { return @{ Agent = "fable"; Effort = "high" } }
        "architect_planner"      { return @{ Agent = "fable"; Effort = "medium" } }
        "systems_critical_coder" { return @{ Agent = "fable"; Effort = "medium" } }
        "gate_judge_auditor"     { return @{ Agent = "fable"; Effort = "low" } }
        "memory_compactor"       { return @{ Agent = "sol"; Effort = "medium" } }
        "bulk_mechanical_worker" { return @{ Agent = "haiku"; Effort = "low" } }
        default                  { return @{ Agent = "sol"; Effort = "high" } }
    }
}

function Resolve-AdvisorRoute {
    param([string]$TargetRole, [string]$TaskText)

    $advisorScript = Join-Path $env:USERPROFILE ".gemini\config\skills\pipeline-advisor\scripts\advise.py"
    if (-not (Test-Path $advisorScript)) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    # Google/Hydrogen fica restrito ao orquestrador/UI do Antigravity; headless usa apenas Claude + Codex.
    $cliArgs = @($advisorScript, "--role", $TargetRole, "--google", "0", "--json")
    if ($OpenAIQuota) { $cliArgs += @("--openai", $OpenAIQuota) }
    if ($ClaudeQuota) { $cliArgs += @("--claude", $ClaudeQuota) }
    if ($FableUsed)   { $cliArgs += @("--fable-used", $FableUsed) }

    $rawJson = & python @cliArgs 2>$null
    if ($LASTEXITCODE -ne 0 -or -not $rawJson) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    $data = ($rawJson -join "`n") | ConvertFrom-Json
    $candidates = $data.recommendations.$TargetRole
    if (-not $candidates -or $candidates.Count -eq 0) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    $top = $candidates[0]
    $mapped = ConvertFrom-AdvisorId -ModelId $top.id
    if (-not $mapped) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    # Anti-over-testing / cota OpenAI: limita coder/terminal Sol em auto para no maximo high (auditor preserva xhigh).
    $capSolMaker = ($mapped.Agent -eq "sol") -and ($mapped.Effort -in @("xhigh", "max")) -and ($TargetRole -in @("standard_feature_coder", "terminal_automation_agent"))
    if ($capSolMaker) {
        $mapped.Effort = "high"
    }

    # Anti-inversao: nao usar Sol medium (Eng < 57) como juiz se Claude estiver saudavel.
    $claudeHealthy = (-not $ClaudeQuota) -or ($ClaudeQuota -notin @("red", "empty"))
    if ($TargetRole -eq "gate_judge_auditor" -and $top.eng -lt 57 -and $claudeHealthy) {
        $judgeEffort = if ($TaskText -match "(?i)(gpu|shader|wasm|parser|c99|critico|crítico)") { "medium" } else { "low" }
        Write-Host "[dispatch] Anti-inversao: promovendo auditor ($($top.id), Eng $($top.eng)) para fable ($judgeEffort)." -ForegroundColor Yellow
        return @{ Agent = "fable"; Effort = $judgeEffort }
    }

    return $mapped
}

function Test-ReadOnlyMode {
    param([string]$ExplicitRole)
    return [bool]$ReadOnly -or ($ExplicitRole -eq "gate_judge_auditor")
}

function Get-AuditDiffContext {
    param([string]$TaskText)
    if ($TaskText -match "(?m)^diff --git ") { return "" }
    $st = (& git status --short 2>$null | Out-String).Trim()
    $df = (& git --no-pager diff HEAD 2>$null | Out-String).Trim()
    if (-not $st -and -not $df) { return "" }
    if ($df.Length -gt 40000) {
        $patchPath = Join-Path ([System.IO.Path]::GetTempPath()) "dispatch_audit_$PID.patch"
        Set-Content -Path $patchPath -Value $df -Encoding UTF8
        $df = $df.Substring(0, 40000) + "`n... [diff inline limitado a 40000 chars; diff completo em $patchPath]"
    }
    return "`n<pasted_content>`n### git status --short`n$st`n`n### git diff HEAD`n$df`n</pasted_content>"
}

function Format-ClaudePrompt {
    param([string]$TaskText, [string]$ExplicitRole, [bool]$IsReadOnly)
    if ($RawPrompt -or ($TaskText -match "(?i)\A\s*(Done when:|<task>|<context>)")) { return $TaskText }
    if ($ExplicitRole -eq "gate_judge_auditor") {
        $diffBlock = Get-AuditDiffContext -TaskText $TaskText
        return "<context>`n$TaskText`n</context>$diffBlock`nAudite estaticamente o git diff e a evidência literal do portão em 1 único turno read-only, sem editar arquivos nem recompilar.`nAbra a resposta com APPROVE ou BLOCK na primeira linha, seguida da tabela de achados (Severidade | Escopo | Arquivo:Linha | Problema | Correção) e um resumo curto (found / verified / next) legível sem contexto prévio."
    }
    if ($IsReadOnly) {
        return "<context>`n$TaskText`n</context>`nFaça busca e leitura sob demanda apenas no escopo necessário (sem varreduras amplas desnecessárias e sem editar arquivos).`nConclua todos os itens pedidos antes de encerrar e entregue apenas caminhos exatos, símbolos, linhas e fatos verificados."
    }
    if (-not $ExplicitRole) { return $TaskText }
    return "<context>`n$TaskText`n</context>`nAssuma responsabilidade completa apenas dentro do escopo e arquivos solicitados, preservando código adjacente sem overengineering.`nContinue sequencialmente até concluir tudo sem parar por premissas menores; se editar código, rode os testes/portão exigidos antes de reportar conclusão e abra a resposta com um resumo curto e autossuficiente (found / done / verified / next) com saídas literais medidas."
}

function Format-CodexPrompt {
    param([string]$TaskText, [string]$ExplicitRole, [bool]$IsReadOnly)
    if ($RawPrompt -or ($TaskText -match "(?i)\A\s*(Done when:|<task>)")) { return $TaskText }
    if ($ExplicitRole -eq "gate_judge_auditor") {
        return "Goal: $TaskText`nConstraints: Static read-only audit of git diff and provided gate outputs in 1 pass; do not recompile, run extra tests, or edit files; act without pausing to ask.`nDone when: Return APPROVE or BLOCK followed by the findings table (Severidade | Escopo | Arquivo:Linha | Problema | Correcao)."
    }
    if ($IsReadOnly) {
        return "Goal: $TaskText`nConstraints: Read-only lookup via rg and direct file reads; do not edit files or pause to ask.`nDone when: Return exact file paths, symbol names, line numbers, and observed facts only."
    }
    if (-not $ExplicitRole) { return $TaskText }
    if ($ExplicitRole -in @("standard_feature_coder", "systems_critical_coder")) {
        return "Goal: $TaskText`nConstraints: Act autonomously within requested scope without pausing for minor assumptions; limit testing to direct changes and the required gate (no redundant over-testing); no commit or push.`nDone when: Edits applied, targeted red-green check and required gate pass (exit 0), returning only touched files and measured results."
    }
    return "Goal: $TaskText`nConstraints: Act autonomously within requested scope without overengineering; only run tests/gate if code files were edited.`nDone when: Requested task completed cleanly, returning only touched files and measured results."
}

function Invoke-ClaudeAgent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText, [string]$ExplicitRole)

    $useReadOnly = Test-ReadOnlyMode -ExplicitRole $ExplicitRole
    [string[]]$toolArgs = if ($useReadOnly) { @("--tools", "Read,Grep,Glob", "--strict-mcp-config", "--disallowedTools", "Write,Edit,NotebookEdit,Bash,PowerShell") } else { @() }
    $payload = Format-ClaudePrompt -TaskText $TaskText -ExplicitRole $ExplicitRole -IsReadOnly $useReadOnly
    $toolLabel = if ($useReadOnly) { "read-only (--tools Read,Grep,Glob --strict-mcp-config)" } else { "read-write" }

    Write-Host "[dispatch] Executando Claude Code CLI (modelo: $TargetAgent, esforço: $TargetEffort, modo: $toolLabel)..." -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$payload | claude --model $TargetAgent --effort $TargetEffort -p - --dangerously-skip-permissions $($toolArgs -join ' ')"
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Unavailable = $false; Provider = "Anthropic"; Agent = $TargetAgent }
    }

    $rawOutput = $payload | claude --model $TargetAgent --effort $TargetEffort -p - --dangerously-skip-permissions @toolArgs 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(5-hour limit|rate limit|quota|overloaded|resets)")
    $isUnavailable = ($exitCode -ne 0) -and ($outStr -match "(?i)(not logged in|authentication|unauthorized|model.*not found|unsupported)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Unavailable = $isUnavailable; Provider = "Anthropic"; Agent = $TargetAgent }
}

function Invoke-CodexAgent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText, [string]$ExplicitRole)

    # Slugs validados para conta ChatGPT Plus com codex-cli >= 0.169.0.
    $codexModelMap = @{
        "sol"   = "gpt-6.1-sol"
        "terra" = "gpt-6.1-terra"
        "luna"  = "gpt-6-luna"
    }
    $codexModel = if ($codexModelMap[$TargetAgent]) { $codexModelMap[$TargetAgent] } else { "gpt-6.1-sol" }
    $codexEffort = if ($TargetEffort -in @("low", "medium", "high", "xhigh", "max")) { $TargetEffort } else { "medium" }
    $useReadOnly = Test-ReadOnlyMode -ExplicitRole $ExplicitRole
    [string[]]$sandboxArgs = if ($useReadOnly) { @("-s", "read-only") } else { @("--dangerously-bypass-approvals-and-sandbox") }
    $payload = Format-CodexPrompt -TaskText $TaskText -ExplicitRole $ExplicitRole -IsReadOnly $useReadOnly

    Write-Host "[dispatch] Executando Codex CLI (modelo: $codexModel, esforço: $codexEffort, sandbox: $($sandboxArgs -join ' '))..." -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$payload | codex exec $($sandboxArgs -join ' ') -m $codexModel -c model_reasoning_effort=`"$codexEffort`" -"
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Unavailable = $false; Provider = "OpenAI"; Agent = $TargetAgent }
    }

    $rawOutput = $payload | codex exec @sandboxArgs -m $codexModel -c model_reasoning_effort="$codexEffort" - 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(rate limit|quota|exceeded limit)")
    $isUnavailable = ($exitCode -ne 0) -and ($outStr -match "(?i)(model_not_found|not supported when using Codex|unsupported|authentication|unauthorized)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Unavailable = $isUnavailable; Provider = "OpenAI"; Agent = $TargetAgent }
}

function Invoke-Agent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText, [string]$ExplicitRole)
    if ($TargetAgent -in @("fable", "sonnet", "haiku")) {
        return Invoke-ClaudeAgent -TargetAgent $TargetAgent -TargetEffort $TargetEffort -TaskText $TaskText -ExplicitRole $ExplicitRole
    }
    return Invoke-CodexAgent -TargetAgent $TargetAgent -TargetEffort $TargetEffort -TaskText $TaskText -ExplicitRole $ExplicitRole
}

$explicitRole = $Role
if ($Agent -eq "auto") {
    $resolvedRole = if ($explicitRole) { $explicitRole } else { Resolve-RoleFromTask -TaskText $Task }
    $route = Resolve-AdvisorRoute -TargetRole $resolvedRole -TaskText $Task
    $Agent = $route.Agent
    if (-not $Effort) { $Effort = $route.Effort }
    Write-Host "[dispatch] Rota '$resolvedRole' -> $Agent ($Effort)" -ForegroundColor Cyan
} elseif (-not $Effort) {
    $Effort = "medium"
}

$res = Invoke-Agent -TargetAgent $Agent -TargetEffort $Effort -TaskText $Task -ExplicitRole $explicitRole

function Get-FailoverEffort {
    param([string]$FallbackAgent, [string]$RequestedEffort)
    if ($FallbackAgent -eq "fable" -and $RequestedEffort -in @("xhigh", "max")) { return "high" }
    if ($FallbackAgent -eq "haiku" -and $RequestedEffort -in @("high", "xhigh", "max")) { return "medium" }
    return $RequestedEffort
}

if (($res.RateLimited -or $res.Unavailable) -and -not $NoFallback) {
    $fallbacks = switch ($res.Agent) {
        "fable"  { @("sol", "haiku") }
        "haiku"  { @("fable", "sol") }
        "sonnet" { @("fable", "sol") }
        default  { @("fable", "haiku") }
    }
    foreach ($fb in $fallbacks) {
        $reason = if ($res.RateLimited) { "limite de taxa/cota" } else { "indisponibilidade/modelo" }
        $fbEffort = Get-FailoverEffort -FallbackAgent $fb -RequestedEffort $Effort
        Write-Warning "[dispatch] Agente $($res.Agent) acusou ${reason}: $($res.Output)"
        Write-Host "[dispatch] Acionando failover automático para $fb ($fbEffort)..." -ForegroundColor Yellow
        $res = Invoke-Agent -TargetAgent $fb -TargetEffort $fbEffort -TaskText $Task -ExplicitRole $explicitRole
        if (-not ($res.RateLimited -or $res.Unavailable)) { break }
    }
}

Write-Host $res.Output
exit $res.ExitCode
