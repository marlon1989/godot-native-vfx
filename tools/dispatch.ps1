<#
.SYNOPSIS
    Despachante Codex CLI (AA v5.0.1) integrado ao ecossistema Gemini Antigravity.
.DESCRIPTION
    Executa workers headless via Codex CLI (gpt-6.2-sol/gpt-6.2-astra/gpt-6.1-terra/gpt-6-luna; requer
    codex-cli >= 0.169.0), enquanto Gemini 4 Hydrogen (e Argon medium / Orchestrator Argon condicionais)
    operam na UI e nos subagentes do Antigravity (gemini CLI em modo gemini-api-key sem chave).
    Consulta pipeline-advisor (advise.py --google 0 --json), promove sol 6.1 -> gpt-6.2-sol, reserva
    gpt-6.2-astra para deep_oracle_reflect ou -Agent astra explicito, aplica guarda anti-inversao no juiz,
    modo read-only (-s read-only) e handoff explicito para o Antigravity se a cota Codex falhar.
#>
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Task,

    [Parameter(Position = 1)]
    [ValidateSet("auto", "sol", "astra", "terra", "luna")]
    [string]$Agent = "auto",

    [Parameter(Position = 2)]
    [ValidateSet("", "low", "medium", "high", "xhigh", "max", "ultra")]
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
    [int]$MakerEng = 0,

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
    if ($ModelId -like "gpt-*-sol-*") { return @{ Agent = "sol"; Effort = $parsedEffort } }
    if ($ModelId -like "gpt-*-astra-*") { return @{ Agent = "astra"; Effort = $parsedEffort } }
    if ($ModelId -like "gpt-*-terra-*") { return @{ Agent = "terra"; Effort = $parsedEffort } }
    if ($ModelId -like "gpt-*-luna-*") { return @{ Agent = "luna"; Effort = $parsedEffort } }
    return $null
}

function Resolve-FallbackRoute {
    param([string]$TargetRole)
    switch ($TargetRole) {
        "deep_oracle_reflect"    { return @{ Agent = "astra"; Effort = "xhigh" } }
        "architect_planner"      { return @{ Agent = "sol"; Effort = "xhigh" } }
        "systems_critical_coder" { return @{ Agent = "sol"; Effort = "xhigh" } }
        "gate_judge_auditor"     { return @{ Agent = "sol"; Effort = "xhigh" } }
        "memory_compactor"       { return @{ Agent = "sol"; Effort = "medium" } }
        "bulk_mechanical_worker" { return @{ Agent = "luna"; Effort = "low" } }
        default                  { return @{ Agent = "sol"; Effort = "high" } }
    }
}

function Get-EstimatedEng {
    param([string]$TargetAgent, [string]$TargetEffort)
    $solMap = @{ "low" = 43; "medium" = 52; "high" = 55; "xhigh" = 57; "max" = 59; "ultra" = 59 }
    $astraMap = @{ "low" = 50; "medium" = 57; "high" = 58; "xhigh" = 59; "max" = 59; "ultra" = 59 }
    if ($TargetAgent -eq "sol" -and $solMap.ContainsKey($TargetEffort)) { return $solMap[$TargetEffort] }
    if ($TargetAgent -eq "astra" -and $astraMap.ContainsKey($TargetEffort)) { return $astraMap[$TargetEffort] }
    if ($TargetAgent -eq "terra") { return 35 }
    if ($TargetAgent -eq "luna") { return 19 }
    return 52
}

function Get-RequiredStrictEng {
    param([string]$TargetRole, [string]$TaskText, [int]$MakerEngValue)
    if ($TargetRole -eq "systems_critical_coder") { return 57 }
    $isCritical = ($TargetRole -eq "deep_oracle_reflect") -or ($TaskText -match "(?i)(gpu|shader|wasm|parser|c99|critico|crítico|oraculo|oráculo)")
    $minFloor = if ($isCritical) { 57 } else { 55 }
    return [Math]::Max($minFloor, $MakerEngValue)
}

function Assert-StrictRouteGuard {
    param([string]$TargetRole, [string]$TargetAgent, [string]$TargetEffort, [string]$TaskText, [int]$MakerEngValue)
    if ($TargetRole -notin @("systems_critical_coder", "gate_judge_auditor", "deep_oracle_reflect")) { return }
    $requiredEng = Get-RequiredStrictEng -TargetRole $TargetRole -TaskText $TaskText -MakerEngValue $MakerEngValue
    if ($requiredEng -gt 59) {
        Write-Error "[dispatch] Anti-inversao: MakerEng=$requiredEng excede teto calibrado do Codex (59). Execute/audite com Gemini 4 Hydrogen (xhigh, Eng 60) no Antigravity."
        exit 2
    }
    $eng = Get-EstimatedEng -TargetAgent $TargetAgent -TargetEffort $TargetEffort
    if ($eng -lt $requiredEng) {
        Write-Error "[dispatch] Anti-inversao/piso: '$TargetAgent ($TargetEffort)' (piso Eng $eng) < requerido ($requiredEng) para '$TargetRole'. Use xhigh/max ou Gemini 4 Hydrogen no Antigravity."
        exit 2
    }
}

function Resolve-AdvisorRoute {
    param([string]$TargetRole, [string]$TaskText)

    $advisorScript = Join-Path $env:USERPROFILE ".gemini\config\skills\pipeline-advisor\scripts\advise.py"
    if (-not (Test-Path $advisorScript)) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    # Gemini atua na UI/subagentes do Antigravity; headless em CLI usa Codex (google=0, Anthropic desabilitado no perfil).
    $cliArgs = @($advisorScript, "--role", $TargetRole, "--google", "0", "--json")
    if ($OpenAIQuota) { $cliArgs += @("--openai", $OpenAIQuota) }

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

    # Teto Pareto em coders/terminal: limita Sol maker em auto para high, preservando xhigh em critico/juiz;
    # deep_oracle_reflect em modo auto escala para Astra (xhigh) quando o advisor recomenda Sol >= 55 Eng.
    $capSolMaker = ($mapped.Agent -eq "sol") -and ($mapped.Effort -in @("xhigh", "max", "ultra")) -and ($TargetRole -in @("standard_feature_coder", "terminal_automation_agent"))
    if ($capSolMaker) {
        $mapped.Effort = "high"
    }
    $currentEng = Get-EstimatedEng -TargetAgent $mapped.Agent -TargetEffort $mapped.Effort

    if ($TargetRole -eq "deep_oracle_reflect" -and $mapped.Agent -eq "sol" -and $currentEng -ge 55) {
        $mapped = @{ Agent = "astra"; Effort = "xhigh" }
    }

    if ($TargetRole -in @("gate_judge_auditor", "deep_oracle_reflect")) {
        $requiredEng = Get-RequiredStrictEng -TargetRole $TargetRole -TaskText $TaskText -MakerEngValue $MakerEng
        if ($requiredEng -le 59 -and $currentEng -lt $requiredEng -and $mapped.Agent -eq "sol") {
            $promotedEffort = if ($requiredEng -le 55) { "high" } elseif ($requiredEng -le 57) { "xhigh" } else { "max" }
            Write-Host "[dispatch] Anti-inversao: $($top.id) (Eng $currentEng) < requerido ($requiredEng); promovendo para sol ($promotedEffort)." -ForegroundColor Yellow
            return @{ Agent = "sol"; Effort = $promotedEffort }
        }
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
    $stOut = & git status --short 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Error "[dispatch] Falha ao executar 'git status --short' (exit $LASTEXITCODE): $($stOut | Out-String)"
        exit 2
    }
    $dfOut = & git --no-pager diff HEAD 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Error "[dispatch] Falha ao executar 'git diff HEAD' (exit $LASTEXITCODE): $($dfOut | Out-String)"
        exit 2
    }
    $st = ($stOut | Out-String).Trim()
    $df = ($dfOut | Out-String).Trim()
    if (-not $st -and -not $df) { return "" }
    $untrackedNote = if ($st -match "(?m)^\?\? ") { "`n[nota: arquivos nao rastreados (??) listados acima nao constam no git diff HEAD; leia-os diretamente se estiverem no escopo]" } else { "" }
    if ($df.Length -gt 30000) {
        $patchPath = Join-Path ([System.IO.Path]::GetTempPath()) "dispatch_audit_$PID.patch"
        Set-Content -Path $patchPath -Value $df -Encoding UTF8
        $df = $df.Substring(0, 30000) + "`n... [diff inline limitado a 30000 chars; diff completo em $patchPath]"
    }
    return "`n<pasted_content>`n### git status --short`n$st$untrackedNote`n`n### git diff HEAD`n$df`n</pasted_content>"
}

function Format-CodexPrompt {
    param([string]$TaskText, [string]$ExplicitRole, [bool]$IsReadOnly)
    if ($RawPrompt -or ($TaskText -match "(?i)\A\s*(Done when:|<task>)")) { return $TaskText }
    $noBloat = "Ignore graphify, graphify-out/, tokensave and caveman skills; read only files strictly needed for scope."
    if ($ExplicitRole -eq "gate_judge_auditor") {
        $diffBlock = Get-AuditDiffContext -TaskText $TaskText
        return "Goal: $TaskText$diffBlock`nConstraints: Static read-only audit of the provided git diff and gate outputs in 1 pass; $noBloat Do not read full JSON catalogs (query advise.py if needed), do not recompile, run extra tests, or edit files; act without pausing to ask.`nDone when: Return APPROVE or BLOCK followed by the findings table (Severidade | Escopo | Arquivo:Linha | Problema | Correcao)."
    }
    if ($IsReadOnly) {
        return "Goal: $TaskText`nConstraints: Read-only lookup via rg and direct file reads; $noBloat Do not edit files or pause to ask.`nDone when: Return exact file paths, symbol names, line numbers, and observed facts only."
    }
    if (-not $ExplicitRole) { return $TaskText }
    if ($ExplicitRole -in @("standard_feature_coder", "systems_critical_coder")) {
        return "Goal: $TaskText`nConstraints: Act autonomously within requested scope without pausing for minor assumptions; $noBloat Limit testing to direct changes and the required gate (no redundant over-testing); no commit or push.`nDone when: Edits applied, targeted red-green check and required gate pass (exit 0), returning only touched files and measured results."
    }
    return "Goal: $TaskText`nConstraints: Act autonomously within requested scope without overengineering; $noBloat Only run tests/gate if code files were edited.`nDone when: Requested task completed cleanly, returning only touched files and measured results."
}

function Invoke-CodexAgent {
    param([string]$TargetAgent, [string]$TargetEffort, [string]$TaskText, [string]$ExplicitRole)

    # Slugs validados para conta ChatGPT Plus com codex-cli >= 0.169.0.
    $codexModelMap = @{
        "sol"   = "gpt-6.2-sol"
        "astra" = "gpt-6.2-astra"
        "terra" = "gpt-6.1-terra"
        "luna"  = "gpt-6-luna"
    }
    $codexModel = if ($codexModelMap[$TargetAgent]) { $codexModelMap[$TargetAgent] } else { "gpt-6.2-sol" }
    $codexEffort = if ($TargetEffort -in @("low", "medium", "high", "xhigh", "max", "ultra")) { $TargetEffort } else { "medium" }
    $useReadOnly = Test-ReadOnlyMode -ExplicitRole $ExplicitRole
    [string[]]$sandboxArgs = if ($useReadOnly) { @("-s", "read-only") } else { @("--dangerously-bypass-approvals-and-sandbox") }
    # Boot enxuto (~14.7k vs ~19.3k/turno no baseline): evita carregar 10 plugins, MCPs e skills globais em chamadas efemeras,
    # preservando windows.sandbox="elevated" necessario para comandos read-only no Windows.
    [string[]]$leanArgs = @(
        "--ephemeral",
        "--ignore-user-config",
        "--disable", "plugins",
        "--disable", "apps",
        "--enable", "skip_host_skill_discovery",
        "--enable", "omit_skill_descriptions",
        "-c", 'windows.sandbox="elevated"'
    )
    $payload = Format-CodexPrompt -TaskText $TaskText -ExplicitRole $ExplicitRole -IsReadOnly $useReadOnly

    Write-Host "[dispatch] Executando Codex CLI (modelo: $codexModel, esforço: $codexEffort, sandbox: $($sandboxArgs -join ' '), lean: on)..." -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$payload | codex exec $($leanArgs -join ' ') $($sandboxArgs -join ' ') -m $codexModel -c model_reasoning_effort=`"$codexEffort`" -"
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Unavailable = $false; Provider = "OpenAI"; Agent = $TargetAgent }
    }

    $rawOutput = $payload | codex exec @leanArgs @sandboxArgs -m $codexModel -c model_reasoning_effort="$codexEffort" - 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(rate limit|quota|exceeded limit)")
    $isUnavailable = ($exitCode -ne 0) -and ($outStr -match "(?i)(model_not_found|not supported when using Codex|unsupported|authentication|unauthorized)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Unavailable = $isUnavailable; Provider = "OpenAI"; Agent = $TargetAgent }
}

$explicitRole = $Role
$resolvedRole = if ($explicitRole) { $explicitRole } else { Resolve-RoleFromTask -TaskText $Task }
# Terra (Omni 28-30) e Luna (Omni -18) tem Omni < 35: proibidos em papéis factuais estritos mesmo por selecao explicita.
$nonStrictRoles = @("standard_feature_coder", "terminal_automation_agent", "bulk_mechanical_worker")

if ($Agent -eq "auto") {
    $route = Resolve-AdvisorRoute -TargetRole $resolvedRole -TaskText $Task
    $Agent = $route.Agent
    if (-not $Effort) { $Effort = $route.Effort }
    Write-Host "[dispatch] Rota '$resolvedRole' -> $Agent ($Effort)" -ForegroundColor Cyan
} else {
    if ($Agent -in @("terra", "luna") -and ($resolvedRole -notin $nonStrictRoles)) {
        Write-Error "[dispatch] Agente '$Agent' (Omni < 35) e proibido no papel estrito '$resolvedRole'. Use 'sol', 'astra' ou Gemini 4 Hydrogen no Antigravity."
        exit 2
    }
    if (-not $Effort) { $Effort = if ($Agent -eq "astra") { "xhigh" } else { "medium" } }
}

Assert-StrictRouteGuard -TargetRole $resolvedRole -TargetAgent $Agent -TargetEffort $Effort -TaskText $Task -MakerEngValue $MakerEng
$res = Invoke-CodexAgent -TargetAgent $Agent -TargetEffort $Effort -TaskText $Task -ExplicitRole $explicitRole

if (($res.RateLimited -or $res.Unavailable) -and -not $NoFallback) {
    $reason = if ($res.RateLimited) { "limite de taxa/cota" } else { "indisponibilidade/modelo" }
    Write-Warning "[dispatch] Agente $($res.Agent) acusou ${reason}: $($res.Output)"
    if ($res.Agent -eq "astra") {
        $solFallbackEffort = "high"
        if ($resolvedRole -in @("systems_critical_coder", "gate_judge_auditor", "deep_oracle_reflect")) {
            $reqEng = Get-RequiredStrictEng -TargetRole $resolvedRole -TaskText $Task -MakerEngValue $MakerEng
            $solFallbackEffort = if ($reqEng -le 55) { "high" } elseif ($reqEng -le 57) { "xhigh" } elseif ($reqEng -le 59) { "max" } else { "" }
        }
        if ($solFallbackEffort) {
            Write-Host "[dispatch] Tentando fallback Codex de astra para sol ($solFallbackEffort)..." -ForegroundColor Yellow
            $res = Invoke-CodexAgent -TargetAgent "sol" -TargetEffort $solFallbackEffort -TaskText $Task -ExplicitRole $explicitRole
        }
    }
    if (($res.RateLimited -or $res.Unavailable) -and $res.Agent -eq "sol" -and ($resolvedRole -in $nonStrictRoles)) {
        $terraEffort = if ($Effort -in @("xhigh", "max", "ultra")) { "max" } elseif ($Effort -eq "high") { "high" } else { "medium" }
        Write-Host "[dispatch] Tentando fallback Codex nao-estrito para terra ($terraEffort)..." -ForegroundColor Yellow
        $res = Invoke-CodexAgent -TargetAgent "terra" -TargetEffort $terraEffort -TaskText $Task -ExplicitRole $explicitRole
    }
    if ($res.RateLimited -or $res.Unavailable) {
        Write-Warning "[dispatch] HANDOFF -> Antigravity: execute o papel '$resolvedRole' via Gemini 4 Hydrogen (high/xhigh) na UI/subagente."
    }
}

Write-Host $res.Output
exit $res.ExitCode
