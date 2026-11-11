<#
.SYNOPSIS
    Despachante unificado multi-provedor com escalação e fallback automático (Triunvirato).
.DESCRIPTION
    Despacha instruções headless para Claude Code CLI (Fable/Sonnet/Haiku) ou Codex CLI (Sol/Terra/Luna),
    com controle de esforço e failover automático em caso de rate limit (ex: janela de 5 horas).
#>
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Task,

    [Parameter(Position = 1)]
    [ValidateSet("auto", "fable", "sonnet", "haiku", "sol", "terra", "luna")]
    [string]$Agent = "auto",

    [Parameter(Position = 2)]
    [ValidateSet("low", "medium", "high", "xhigh", "max")]
    [string]$Effort = "medium",

    [switch]$NoFallback,
    [switch]$DryRun
)

# Se o prompt for um caminho para arquivo markdown existente, carrega o conteúdo
if (Test-Path $Task -PathType Leaf) {
    Write-Host "[dispatch] Carregando prompt do arquivo: $Task" -ForegroundColor Cyan
    $Task = Get-Content $Task -Raw
}

# Resolução de auto
if ($Agent -eq "auto") {
    # Por padrão, tarefas com palavras conceituais vão para Fable; demais para Sol
    if ($Task -match "(?i)(arquitetura|reflect|filosofia|design|refatoração ampla)") {
        $Agent = "fable"
    } else {
        $Agent = "sol"
    }
}

function Invoke-Agent {
    param(
        [string]$TargetAgent,
        [string]$TargetEffort,
        [string]$TaskText
    )

    $isClaude = $TargetAgent -in @("fable", "sonnet", "haiku")

    if ($isClaude) {
        $claudeModel = $TargetAgent
        $claudeEffort = $TargetEffort
        Write-Host "[dispatch] Executando Claude Code CLI (modelo: $claudeModel, esforço: $claudeEffort)..." -ForegroundColor Green

        if ($DryRun) {
            Write-Host "DRY-RUN: `"`" | claude --model $claudeModel --effort $claudeEffort -p `"...`" --dangerously-skip-permissions"
            return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false }
        }

        $rawOutput = "" | claude --model $claudeModel --effort $claudeEffort -p $TaskText --dangerously-skip-permissions 2>&1
        $exitCode = $LASTEXITCODE
        $outStr = ($rawOutput | Out-String).Trim()

        $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(5-hour limit|rate limit|quota|overloaded|resets)")
        return @{
            ExitCode    = $exitCode
            Output      = $outStr
            RateLimited = $isRateLimited
            Provider    = "Anthropic"
            Agent       = $TargetAgent
        }
    } else {
        $codexModelMap = @{
            "sol"   = "gpt-5.6-sol"
            "terra" = "gpt-5.6-terra"
            "luna"  = "gpt-5.6-luna"
        }
        $codexModel = $codexModelMap[$TargetAgent]
        if (-not $codexModel) { $codexModel = "gpt-5.6-sol" }

        # Mapeia esforço de raciocínio no Codex (low, medium, high)
        $codexEffort = switch ($TargetEffort) {
            "low"   { "low" }
            "high"  { "high" }
            "xhigh" { "high" }
            "max"   { "high" }
            default { "medium" }
        }

        Write-Host "[dispatch] Executando Codex CLI (modelo: $codexModel, esforço: $codexEffort)..." -ForegroundColor Green

        if ($DryRun) {
            Write-Host "DRY-RUN: `$null | codex exec --dangerously-bypass-approvals-and-sandbox -m $codexModel -c model_reasoning_effort=`"$codexEffort`" `"...`""
            return @{ ExitCode = 0; Output = "DRY-RUN SUCCESS"; RateLimited = $false }
        }

        $rawOutput = $null | codex exec --dangerously-bypass-approvals-and-sandbox -m $codexModel -c model_reasoning_effort="$codexEffort" "$TaskText" 2>&1
        $exitCode = $LASTEXITCODE
        $outStr = ($rawOutput | Out-String).Trim()

        $isRateLimited = ($exitCode -ne 0) -and ($outStr -match "(?i)(rate limit|quota|exceeded limit)")
        return @{
            ExitCode    = $exitCode
            Output      = $outStr
            RateLimited = $isRateLimited
            Provider    = "OpenAI"
            Agent       = $TargetAgent
        }
    }
}

# 1ª Tentativa
$res = Invoke-Agent -TargetAgent $Agent -TargetEffort $Effort -TaskText $Task

# Fallback automático se bater em rate limit
if ($res.RateLimited -and -not $NoFallback) {
    Write-Warning "[dispatch] Provedor $($res.Provider) acusou limite de taxa/cota: $($res.Output)"
    
    # Determina agente substituto
    $fallbackAgent = if ($res.Provider -eq "Anthropic") { "sol" } else { "fable" }
    Write-Host "[dispatch] Acionando failover automático para $fallbackAgent (modelo de segurança)..." -ForegroundColor Yellow

    $res = Invoke-Agent -TargetAgent $fallbackAgent -TargetEffort $Effort -TaskText $Task
}

# Exibe saída final
Write-Host $res.Output
exit $res.ExitCode
