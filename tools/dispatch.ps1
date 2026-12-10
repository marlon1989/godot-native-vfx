<#
.SYNOPSIS
    Despachante Codex CLI (AA v5.0.1) integrado ao ecossistema Gemini Antigravity.
.DESCRIPTION
    Executa workers com Codex CLI >= 0.169.0. Usa workspace-write ou read-only para auditorias
    e -ReadOnly, com comandos sem rede e sem aprovacoes interativas. -Worktree recebe um
    checkout vinculado existente deste repositorio. Todos os fallbacks preservam esse escopo.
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

    [ValidateNotNullOrEmpty()]
    [string]$Worktree,

    [switch]$ReadOnly,
    [switch]$RawPrompt,
    [switch]$NoFallback,
    [switch]$DryRun
)

if (Test-Path -LiteralPath $Task -PathType Leaf) {
    Write-Host "[dispatch] Carregando prompt do arquivo: $Task" -ForegroundColor Cyan
    $Task = Get-Content -LiteralPath $Task -Raw
}

function Resolve-RoleFromTask {
    param([string]$TaskText)
    if ($TaskText -match "(?i)(auditar|auditoria|checker|juiz|\b(?:audit|code review)\b)") { return "gate_judge_auditor" }
    if ($TaskText -match "(?i)(oraculo|oráculo|reflect|reflexao|reflexão|diagnostico|diagnóstico)") { return "deep_oracle_reflect" }
    if ($TaskText -match "(?i)(arquitetura|contrato|design|planejar|especifica|\bspec\b)") { return "architect_planner" }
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
        "architect_planner"      { return @{ Agent = "astra"; Effort = "xhigh" } }
        "systems_critical_coder" { return @{ Agent = "astra"; Effort = "xhigh" } }
        "gate_judge_auditor"     { return @{ Agent = "astra"; Effort = "high" } }
        "memory_compactor"       { return @{ Agent = "sol"; Effort = "high" } }
        "multimodal_visual_inspector" { return @{ Agent = "terra"; Effort = "medium" } }
        "bulk_mechanical_worker" { return @{ Agent = "luna"; Effort = "low" } }
        default                  { return @{ Agent = "sol"; Effort = "medium" } }
    }
}

function Get-EstimatedEng {
    param([string]$TargetAgent, [string]$TargetEffort)
    $solMap = @{ "low" = 44; "medium" = 56; "high" = 59; "xhigh" = 60; "max" = 61; "ultra" = 61 }
    $astraMap = @{ "low" = 51; "medium" = 60; "high" = 64; "xhigh" = 65; "max" = 67; "ultra" = 67 }
    if ($TargetAgent -eq "sol" -and $solMap.ContainsKey($TargetEffort)) { return $solMap[$TargetEffort] }
    if ($TargetAgent -eq "astra" -and $astraMap.ContainsKey($TargetEffort)) { return $astraMap[$TargetEffort] }
    if ($TargetAgent -eq "terra") { return 35 }
    if ($TargetAgent -eq "luna") { return 19 }
    return 56
}

function Get-EstimatedOmni {
    param([string]$TargetAgent, [string]$TargetEffort)
    $solMap = @{ "low" = 25; "medium" = 34; "high" = 38; "xhigh" = 39; "max" = 40; "ultra" = 40 }
    $astraMap = @{ "low" = 39; "medium" = 45; "high" = 47; "xhigh" = 48; "max" = 50; "ultra" = 50 }
    if ($TargetAgent -eq "sol" -and $solMap.ContainsKey($TargetEffort)) { return $solMap[$TargetEffort] }
    if ($TargetAgent -eq "astra" -and $astraMap.ContainsKey($TargetEffort)) { return $astraMap[$TargetEffort] }
    if ($TargetAgent -eq "terra") { return 28 }
    if ($TargetAgent -eq "luna") { return -18 }
    return 34
}

function Get-RequiredStrictEng {
    param([string]$TargetRole, [string]$TaskText, [int]$MakerEngValue)
    if ($TargetRole -eq "systems_critical_coder") { return 57 }
    if ($TargetRole -in @("memory_compactor", "architect_planner")) { return 51 }
    $isCritical = ($TargetRole -eq "deep_oracle_reflect") -or ($TaskText -match "(?i)(gpu|shader|wasm|parser|c99|critico|crítico|oraculo|oráculo)")
    $minFloor = if ($isCritical) { 57 } else { 55 }
    return [Math]::Max($minFloor, $MakerEngValue)
}

function Assert-StrictRouteGuard {
    param([string]$TargetRole, [string]$TargetAgent, [string]$TargetEffort, [string]$TaskText, [int]$MakerEngValue)
    $strictRoles = @("systems_critical_coder", "gate_judge_auditor", "deep_oracle_reflect", "architect_planner", "memory_compactor")
    if ($TargetRole -notin $strictRoles) { return }
    $omni = Get-EstimatedOmni -TargetAgent $TargetAgent -TargetEffort $TargetEffort
    if ($omni -lt 35) {
        Write-Error "[dispatch] Omni < 35: '$TargetAgent ($TargetEffort)' (Omni $omni) e proibido no papel estrito '$TargetRole'. Use sol (high/xhigh) ou astra (medium/high/xhigh)."
        exit 2
    }
    $requiredEng = Get-RequiredStrictEng -TargetRole $TargetRole -TaskText $TaskText -MakerEngValue $MakerEngValue
    if ($requiredEng -gt 67) {
        Write-Error "[dispatch] Anti-inversao: MakerEng=$requiredEng excede teto calibrado do Codex (67)."
        exit 2
    }
    $eng = Get-EstimatedEng -TargetAgent $TargetAgent -TargetEffort $TargetEffort
    if ($eng -lt $requiredEng) {
        Write-Error "[dispatch] Anti-inversao/piso: '$TargetAgent ($TargetEffort)' (Eng $eng) < requerido ($requiredEng) para '$TargetRole'. Promova para astra (high/xhigh/max) ou sol (xhigh/max)."
        exit 2
    }
}

function Resolve-AdvisorRoute {
    param([string]$TargetRole, [string]$TaskText)

    $profileDir = if ($env:USERPROFILE) { $env:USERPROFILE } else { [Environment]::GetFolderPath('UserProfile') }
    if (-not $profileDir) { return Resolve-FallbackRoute -TargetRole $TargetRole }
    $advisorScript = Join-Path $profileDir ".gemini\config\skills\pipeline-advisor\scripts\advise.py"
    if (-not (Test-Path $advisorScript)) {
        return Resolve-FallbackRoute -TargetRole $TargetRole
    }

    # Gemini e Claude Opus 5.5 atuam na UI/Orchestrator do Antigravity; headless em CLI usa Codex (google=0, claude=0).
    $cliArgs = @($advisorScript, "--role", $TargetRole, "--google", "0", "--claude", "0", "--json")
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

    # Teto Pareto em coders/terminal de rotina: limita Sol em auto para high (59 Eng, 4.3m), evitando xhigh/max desnecessario.
    $capSolMaker = ($mapped.Agent -eq "sol") -and ($mapped.Effort -in @("xhigh", "max", "ultra")) -and ($TargetRole -in @("standard_feature_coder", "terminal_automation_agent"))
    if ($capSolMaker) {
        $mapped.Effort = "high"
    }

    $currentEng = Get-EstimatedEng -TargetAgent $mapped.Agent -TargetEffort $mapped.Effort
    if ($TargetRole -in @("gate_judge_auditor", "deep_oracle_reflect")) {
        $requiredEng = Get-RequiredStrictEng -TargetRole $TargetRole -TaskText $TaskText -MakerEngValue $MakerEng
        if ($currentEng -lt $requiredEng -and $requiredEng -le 67) {
            if ($mapped.Agent -eq "astra") {
                $promoted = if ($requiredEng -le 60) { "medium" } elseif ($requiredEng -le 64) { "high" } elseif ($requiredEng -le 65) { "xhigh" } else { "max" }
                Write-Host "[dispatch] Anti-inversao: $($top.id) (Eng $currentEng) < requerido ($requiredEng); promovendo para astra ($promoted)." -ForegroundColor Yellow
                return @{ Agent = "astra"; Effort = $promoted }
            }
            if ($mapped.Agent -eq "sol" -and $requiredEng -le 61) {
                $promoted = if ($requiredEng -le 59) { "high" } elseif ($requiredEng -le 60) { "xhigh" } else { "max" }
                Write-Host "[dispatch] Anti-inversao: $($top.id) (Eng $currentEng) < requerido ($requiredEng); promovendo para sol ($promoted)." -ForegroundColor Yellow
                return @{ Agent = "sol"; Effort = $promoted }
            }
            if ($mapped.Agent -eq "sol") {
                $promoted = if ($requiredEng -le 64) { "high" } elseif ($requiredEng -le 65) { "xhigh" } else { "max" }
                Write-Host "[dispatch] Anti-inversao: $($top.id) (Eng $currentEng) < requerido ($requiredEng); promovendo para astra ($promoted)." -ForegroundColor Yellow
                return @{ Agent = "astra"; Effort = $promoted }
            }
        }
    }

    return $mapped
}

function Resolve-LinkedWorktree {
    param([string]$Path)
    $item = Get-Item -LiteralPath $Path -ErrorAction SilentlyContinue
    if ($item -isnot [System.IO.DirectoryInfo]) {
        throw "-Worktree exige um diretorio existente: $Path"
    }

    $list = & git -C $PSScriptRoot worktree list --porcelain -z 2>$null
    if ($LASTEXITCODE -ne 0) {
        throw "Git nao conseguiu listar os worktrees do repositorio."
    }
    $repoCommon = & git -C $PSScriptRoot rev-parse --path-format=absolute --git-common-dir 2>$null
    if ($LASTEXITCODE -ne 0 -or -not $repoCommon) {
        throw "Git nao conseguiu localizar os metadados do repositorio."
    }
    $repoCommon = [System.IO.Path]::GetFullPath($repoCommon)
    $comparison = if ([System.IO.Path]::DirectorySeparatorChar -eq '\') { 'OrdinalIgnoreCase' } else { 'Ordinal' }
    $linked = (($list -join "`n") -split "`0") | Where-Object { $_.StartsWith('worktree ') } | Select-Object -Skip 1
    foreach ($entry in $linked) {
        $registered = [System.IO.Path]::GetFullPath($entry.Substring('worktree '.Length))
        if (-not [string]::Equals($registered, $item.FullName, $comparison)) { continue }
        $paths = @(& git -C $item.FullName rev-parse --show-toplevel --path-format=absolute --git-common-dir 2>$null)
        if ($LASTEXITCODE -ne 0 -or $paths.Count -ne 2) { break }
        $root, $common = $paths | ForEach-Object { [System.IO.Path]::GetFullPath($_) }
        if ([string]::Equals($root, $registered, $comparison) -and [string]::Equals($common, $repoCommon, $comparison)) {
            return $item.FullName
        }
    }
    throw "-Worktree exige a raiz de um checkout vinculado valido deste repositorio: $Path"
}

function Get-AuditDiffContext {
    param([string]$TaskText, [string]$Checkout)
    if ($TaskText -match "(?m)^diff --git ") { return "" }
    $stOut = & git --no-optional-locks -C $Checkout -c core.fsmonitor=false status --short 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Error "[dispatch] Falha ao executar 'git status --short' (exit $LASTEXITCODE): $($stOut | Out-String)"
        exit 2
    }
    $dfOut = & git --no-optional-locks --no-pager -C $Checkout -c core.fsmonitor=false diff --no-ext-diff --no-textconv HEAD 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Error "[dispatch] Falha ao executar 'git diff HEAD' (exit $LASTEXITCODE): $($dfOut | Out-String)"
        exit 2
    }
    $st = ($stOut | Out-String).Trim()
    $df = ($dfOut | Out-String).Trim()
    if (-not $st -and -not $df) { return "" }
    $untrackedNote = if ($st -match "(?m)^\?\? ") { "`n[nota: arquivos nao rastreados (??) listados acima nao constam no git diff HEAD; leia-os diretamente se estiverem no escopo]" } else { "" }
    if ($df.Length -gt 30000) {
        $df = $df.Substring(0, 30000) + "`n... [diff inline limitado a 30000 caracteres; rode git diff HEAD no checkout selecionado para a versao completa]"
    }
    return "`n<pasted_content>`n### git status --short`n$st$untrackedNote`n`n### git diff HEAD`n$df`n</pasted_content>"
}

function Format-CodexPrompt {
    param([string]$TaskText, [string]$ExplicitRole, [string]$ResolvedRole, [bool]$IsReadOnly)
    if ($RawPrompt -or ($TaskText -match "(?i)\A\s*(Done when:|<task>)")) { return $TaskText }
    $noBloat = "Ignore graphify, graphify-out/, tokensave and caveman skills; read only files strictly needed for scope."
    if ($ResolvedRole -eq "gate_judge_auditor") {
        $diffBlock = Get-AuditDiffContext -TaskText $TaskText -Checkout $checkout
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
    param([string]$TargetAgent, [string]$TargetEffort, [string]$Payload)

    # Slugs validados para conta ChatGPT Plus com codex-cli >= 0.169.0.
    $codexModelMap = @{
        "sol"   = "gpt-6.2-sol"
        "astra" = "gpt-6.2-astra"
        "terra" = "gpt-6.1-terra"
        "luna"  = "gpt-6-luna"
    }
    $codexModel = if ($codexModelMap[$TargetAgent]) { $codexModelMap[$TargetAgent] } else { "gpt-6.2-sol" }
    $codexEffort = if ($TargetEffort -in @("low", "medium", "high", "xhigh", "max", "ultra")) { $TargetEffort } else { "medium" }
    $modelArgs = @("-m", $codexModel, "-c", "model_reasoning_effort=`"$codexEffort`"", "-")
    Write-Host "[dispatch] Codex CLI ($resolvedRole, $codexModel, $codexEffort, $sandboxMode) em $checkout" -ForegroundColor Green
    if ($DryRun) {
        Write-Host "DRY-RUN: `$payload | codex exec --cd `"$checkout`" $($codexArgs -join ' ') $($modelArgs -join ' ')"
        return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false; Unavailable = $false; Provider = "OpenAI"; Agent = $TargetAgent }
    }

    $rawOutput = $Payload | codex exec --cd $checkout @codexArgs @modelArgs 2>&1
    $exitCode = $LASTEXITCODE
    $outStr = ($rawOutput | Out-String).Trim()
    $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(rate limit|quota|exceeded limit)")
    $isUnavailable = ($exitCode -ne 0) -and ($outStr -match "(?i)(model_not_found|not supported when using Codex|unsupported|authentication|unauthorized)")
    return @{ ExitCode = $exitCode; Output = $outStr; RateLimited = $isRateLimited; Unavailable = $isUnavailable; Provider = "OpenAI"; Agent = $TargetAgent }
}

$explicitRole = $Role
$resolvedRole = if ($explicitRole) { $explicitRole } else { Resolve-RoleFromTask -TaskText $Task }
$checkout = $PWD.ProviderPath
if ($PSBoundParameters.ContainsKey("Worktree")) {
    try {
        $checkout = Resolve-LinkedWorktree -Path $Worktree
    } catch {
        Write-Error "[dispatch] $($_.Exception.Message)"
        exit 2
    }
}

$useReadOnly = [bool]$ReadOnly -or ($resolvedRole -eq "gate_judge_auditor")
$sandboxMode = if ($useReadOnly) { "read-only" } else { "workspace-write" }
$codexArgs = @(
    "--ephemeral",
    "--ignore-user-config",
    "--ignore-rules",
    "--disable", "plugins",
    "--disable", "apps",
    "--disable", "hooks",
    "--enable", "skip_host_skill_discovery",
    "--enable", "omit_skill_descriptions",
    "--sandbox", $sandboxMode,
    "--enable", "prefer_mxc",
    "-c", 'windows.sandbox="elevated"',
    "-c", 'approval_policy="never"',
    "-c", 'sandbox_workspace_write.network_access=false',
    "-c", 'sandbox_workspace_write.writable_roots=[]'
)

# Terra (Omni 28-30) e Luna (Omni -18) tem Omni < 35: proibidos em papéis factuais estritos mesmo por selecao explicita.
$nonStrictRoles = @("standard_feature_coder", "terminal_automation_agent", "bulk_mechanical_worker")
$terraRoles = $nonStrictRoles + "multimodal_visual_inspector"

if ($Agent -eq "auto") {
    $route = Resolve-AdvisorRoute -TargetRole $resolvedRole -TaskText $Task
    $Agent = $route.Agent
    if (-not $Effort) { $Effort = $route.Effort }
    Write-Host "[dispatch] Rota '$resolvedRole' -> $Agent ($Effort)" -ForegroundColor Cyan
} else {
    if (($Agent -eq "terra" -and $resolvedRole -notin $terraRoles) -or ($Agent -eq "luna" -and $resolvedRole -notin $nonStrictRoles)) {
        Write-Error "[dispatch] Agente '$Agent' (Omni < 35) e proibido no papel estrito '$resolvedRole'. Use 'sol', 'astra' ou Gemini 4 Neon no Antigravity."
        exit 2
    }
    if (-not $Effort) { $Effort = if ($Agent -eq "astra") { "xhigh" } elseif ($Agent -eq "sol") { "high" } else { "medium" } }
}

Assert-StrictRouteGuard -TargetRole $resolvedRole -TargetAgent $Agent -TargetEffort $Effort -TaskText $Task -MakerEngValue $MakerEng
$payload = if ($DryRun) { "" } else {
    Format-CodexPrompt -TaskText $Task -ExplicitRole $explicitRole -ResolvedRole $resolvedRole -IsReadOnly $useReadOnly
}
$res = Invoke-CodexAgent -TargetAgent $Agent -TargetEffort $Effort -Payload $payload

if (($res.RateLimited -or $res.Unavailable) -and -not $NoFallback) {
    $reason = if ($res.RateLimited) { "limite de taxa/cota" } else { "indisponibilidade/modelo" }
    Write-Warning "[dispatch] Agente $($res.Agent) acusou ${reason}: $($res.Output)"
    if ($res.Agent -eq "astra") {
        $solFallbackEffort = "high"
        if ($resolvedRole -in @("systems_critical_coder", "gate_judge_auditor", "deep_oracle_reflect", "architect_planner", "memory_compactor")) {
            $reqEng = Get-RequiredStrictEng -TargetRole $resolvedRole -TaskText $Task -MakerEngValue $MakerEng
            $solFallbackEffort = if ($reqEng -le 59) { "high" } elseif ($reqEng -le 60) { "xhigh" } elseif ($reqEng -le 61) { "max" } else { "" }
        }
        if ($solFallbackEffort) {
            Write-Host "[dispatch] Tentando fallback Codex de astra para sol ($solFallbackEffort)..." -ForegroundColor Yellow
            $res = Invoke-CodexAgent -TargetAgent "sol" -TargetEffort $solFallbackEffort -Payload $payload
        }
    }
    if (($res.RateLimited -or $res.Unavailable) -and $res.Agent -eq "sol" -and ($resolvedRole -in $terraRoles)) {
        $terraEffort = if ($Effort -in @("xhigh", "max", "ultra")) { "max" } elseif ($Effort -eq "high") { "high" } else { "medium" }
        Write-Host "[dispatch] Tentando fallback Codex nao-estrito para terra ($terraEffort)..." -ForegroundColor Yellow
        $res = Invoke-CodexAgent -TargetAgent "terra" -TargetEffort $terraEffort -Payload $payload
    }
    if ($res.RateLimited -or $res.Unavailable) {
        Write-Warning "[dispatch] HANDOFF -> Antigravity: execute o papel '$resolvedRole' via Gemini 4 Neon (medium/high/xhigh) na UI/subagente."
    }
}

Write-Host $res.Output
exit $res.ExitCode
