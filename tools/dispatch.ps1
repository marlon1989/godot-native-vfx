<#
.SYNOPSIS
    Despachante unificado multi-provedor com roteamento AA v5.0.1 e failover automático.
.DESCRIPTION
    Despacha instruções headless para Claude Code CLI (Fable/Haiku/Sonnet), Codex CLI
    (gpt-6.1-sol/gpt-6.1-terra/gpt-6-luna) ou Gemini CLI (Hydrogen), integrando o
    pipeline-advisor (advise.py) por papel e cotas, guarda anti-inversão de juiz e
    failover automático em caso de rate limit.
#>
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Task,

    [Parameter(Position = 1)]
    [ValidateSet("auto", "fable", "sonnet", "haiku", "sol", "terra", "luna", "hydrogen")]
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

    [string]$GoogleQuota = "",
    [string]$OpenAIQuota = "",
    [string]$ClaudeQuota = "",
    [string]$FableUsed = "",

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
    if ($TaskText -match "(?i)(gpu|shader|particulas3d|particles3d|trail3d|wasm|parser|c99|critico|crítico|runtime-comparador)") { return "systems_critical_coder" }
    if ($TaskText -match "(?i)(auditoria|checker|juiz|gate|revisao|revisão)") { return "gate_judge_auditor" }
    if ($TaskText -match "(?i)(compact|memoria|memória|task\.md|PROJECT_MEMORY)") { return "memory_compactor" }
    if ($TaskText -match "(?i)(visual|png|screenshot|palco|tira|shell\.html)") { return "multimodal_visual_inspector" }
    if ($TaskText -match "(?i)(cmake|ctest|portao|portão|check_rules|test_git_check)") { return "terminal_automation_agent" }
    if ($TaskText -match "(?i)(busca|scout|grep|leitura)") { return "bulk_mechanical_worker" }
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
    if ($ModelId -like "gemini-*-hydrogen-*") { return @{ Agent = "hydrogen"; Effort = $parsedEffort } }
    return $null
}

function Resolve-FallbackRoute {
    param([string]$TargetRole)
    switch ($TargetRole) {
        "deep_oracle_reflect"         { return @{ Agent = "fable"; Effort = "high" } }
        "architect_planner"           { return @{ Agent = "fable"; Effort = "medium" } }
        "systems_critical_coder"      { return @{ Agent = "fable"; Effort = "medium" } }
        "gate_judge_auditor"          { return @{ Agent = "fable"; Effort = "low" } }
        "memory_compactor"            { return @{ Agent = "sol"; Effort = "medium" } }
        "bulk_mechanical_worker"      { return @{ Agent = "hydrogen"; Effort = "low" } }
        default                       { return @{ Agent = "hydrogen"; Effort = "high" } }
    }
}

function Resolve-AdvisorRoute {
    param([string]$TargetRole, [string]$TaskText)

    $advisorScript = Join-Path $env:USERPROFILE ".gemini\config\skills\pipeline-advisor\scripts\advise.py"
    if (-not (Test-Path $advisorScript)) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    $cliArgs = @($advisorScript, "--role", $TargetRole, "--json")
    if ($GoogleQuota) { $cliArgs += @("--google", $GoogleQuota) }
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

    # Anti-inversao: nao usar Sol medium (Eng < 57) como juiz se Claude estiver saudavel.
    $claudeHealthy = (-not $ClaudeQuota) -or ($ClaudeQuota -notin @("red", "empty"))
    if ($TargetRole -eq "gate_judge_auditor" -and $top.eng -lt 57 -and $claudeHealthy) {
        $judgeEffort = if ($TaskText -match "(?i)(gpu|shader|wasm|parser|c99|critico|crítico)") { "medium" } else { "low" }
        Write-Host "[dispatch] Anti-inversao: promovendo auditor ($($top.id), Eng $($top.eng)) para fable ($judgeEffort)." -ForegroundColor Yellow
        return @{ Agent = "fable"; Effort = $judgeEffort }
    }

    return $mapped
}

function Invoke-ClaudeAgent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText)

    Write-Host "[dispatch] Executando Claude Code CLI (modelo: $TargetAgent, esforço: $TargetEffort)..." -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$TaskText | claude --model $TargetAgent --effort $TargetEffort -p - --dangerously-skip-permissions"
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Provider = "Anthropic"; Agent = $TargetAgent }
    }

    $rawOutput = $TaskText | claude --model $TargetAgent --effort $TargetEffort -p - --dangerously-skip-permissions 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(5-hour limit|rate limit|quota|overloaded|resets)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Provider = "Anthropic"; Agent = $TargetAgent }
}

function Invoke-CodexAgent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText)

    $codexModelMap = @{
        "sol"   = "gpt-6.1-sol"
        "terra" = "gpt-6.1-terra"
        "luna"  = "gpt-6-luna"
    }
    $codexModel = if ($codexModelMap[$TargetAgent]) { $codexModelMap[$TargetAgent] } else { "gpt-6.1-sol" }
    $codexEffort = if ($TargetEffort -in @("low", "medium", "high", "xhigh", "max")) { $TargetEffort } else { "medium" }

    Write-Host "[dispatch] Executando Codex CLI (modelo: $codexModel, esforço: $codexEffort)..." -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$TaskText | codex exec --dangerously-bypass-approvals-and-sandbox -m $codexModel -c model_reasoning_effort=`"$codexEffort`" -"
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Provider = "OpenAI"; Agent = $TargetAgent }
    }

    $rawOutput = $TaskText | codex exec --dangerously-bypass-approvals-and-sandbox -m $codexModel -c model_reasoning_effort="$codexEffort" - 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(rate limit|quota|exceeded limit)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Provider = "OpenAI"; Agent = $TargetAgent }
}

function Invoke-GeminiAgent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText)

    Write-Host "[dispatch] Executando Gemini CLI (perfil: $TargetAgent, esforço alvo: $TargetEffort)..." -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$TaskText | gemini -y -p `" `""
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Provider = "Google"; Agent = $TargetAgent }
    }

    $rawOutput = $TaskText | gemini -y -p " " 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(rate limit|quota|resource_exhausted|429)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Provider = "Google"; Agent = $TargetAgent }
}

function Invoke-Agent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText)
    if ($TargetAgent -in @("fable", "sonnet", "haiku")) {
        return Invoke-ClaudeAgent -TargetAgent $TargetAgent -TargetEffort $TargetEffort -TaskText $TaskText
    }
    if ($TargetAgent -eq "hydrogen") {
        return Invoke-GeminiAgent -TargetAgent $TargetAgent -TargetEffort $TargetEffort -TaskText $TaskText
    }
    return Invoke-CodexAgent -TargetAgent $TargetAgent -TargetEffort $TargetEffort -TaskText $TaskText
}

if ($Agent -eq "auto") {
    $resolvedRole = if ($Role) { $Role } else { Resolve-RoleFromTask -TaskText $Task }
    $route = Resolve-AdvisorRoute -TargetRole $resolvedRole -TaskText $Task
    $Agent = $route.Agent
    if (-not $Effort) { $Effort = $route.Effort }
    Write-Host "[dispatch] Rota '$resolvedRole' -> $Agent ($Effort)" -ForegroundColor Cyan
} elseif (-not $Effort) {
    $Effort = "medium"
}

$res = Invoke-Agent -TargetAgent $Agent -TargetEffort $Effort -TaskText $Task

if ($res.RateLimited -and -not $NoFallback) {
    $fallbacks = switch ($res.Agent) {
        "fable"    { @("hydrogen", "sol") }
        "hydrogen" { @("fable", "sol") }
        "sol"      { @("hydrogen", "fable") }
        default    { @("hydrogen", "fable", "sol") }
    }
    foreach ($fb in $fallbacks) {
        Write-Warning "[dispatch] Agente $($res.Agent) acusou limite de taxa/cota: $($res.Output)"
        Write-Host "[dispatch] Acionando failover automático para $fb..." -ForegroundColor Yellow
        $res = Invoke-Agent -TargetAgent $fb -TargetEffort $Effort -TaskText $Task
        if (-not $res.RateLimited) { break }
    }
}

Write-Host $res.Output
exit $res.ExitCode
