$ErrorActionPreference = "Stop"
$estado = @{ Chamadas = [System.Collections.Generic.List[hashtable]]::new(); SimularCota = $false }

Set-Item Function:codex ({
    $chamada = @{ Argumentos = @($args); Prompt = ($input | Out-String) }
    $estado.Chamadas.Add($chamada)
    if ($estado.SimularCota -and $chamada.Argumentos -contains 'gpt-6.2-astra') {
        $global:LASTEXITCODE = 1
        return 'quota esgotada'
    }
    $global:LASTEXITCODE = 0
    return 'sucesso simulado'
}.GetNewClosure())

function Assert-Que {
    param([bool]$Condicao, [string]$Mensagem)
    if (-not $Condicao) { throw $Mensagem }
}

function Assert-Confinamento {
    param([hashtable]$Chamada, [string]$Sandbox, [string]$Checkout)
    $argumentos = $Chamada.Argumentos
    $indiceSandbox = [Array]::IndexOf($argumentos, '--sandbox')
    $indiceCheckout = [Array]::IndexOf($argumentos, '--cd')
    Assert-Que ($indiceSandbox -ge 0 -and $argumentos[$indiceSandbox + 1] -eq $Sandbox) "Sandbox esperado: $Sandbox"
    Assert-Que ($indiceCheckout -ge 0 -and $argumentos[$indiceCheckout + 1] -eq $Checkout) "Checkout esperado: $Checkout"
    foreach ($argumento in @('approval_policy="never"', 'sandbox_workspace_write.network_access=false',
            'sandbox_workspace_write.writable_roots=[]', '--ignore-rules', 'prefer_mxc')) {
        Assert-Que ($argumentos -contains $argumento) "Argumento de confinamento ausente: $argumento"
    }
    Assert-Que (-not ($argumentos -match 'bypass|danger-full-access|add-dir')) "A chamada ampliou as permissoes"
}

function Invoke-GitFixture {
    & git @args | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Git falhou na fixture: $args" }
}

$tmp = [System.IO.Path]::GetFullPath([System.IO.Path]::GetTempPath()).TrimEnd([char[]]@('/', '\'))
$fixture = Join-Path $tmp "vfx-dispatch-test-$([Guid]::NewGuid())"
$principal = Join-Path $fixture 'repo principal'
$vinculado = Join-Path $fixture 'checkout vinculado'
$perfilAnterior = $env:USERPROFILE
New-Item -ItemType Directory -Path (Join-Path $principal tools) | Out-Null
try {
    $env:USERPROFILE = $fixture
    $dispatcher = Join-Path $principal 'tools/dispatch.ps1'
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../tools/dispatch.ps1') -Destination $dispatcher
    'conteudo base' | Set-Content -LiteralPath (Join-Path $principal 'efeito.txt')
    Invoke-GitFixture -C $principal init -q
    Invoke-GitFixture -C $principal config core.hooksPath (Join-Path $fixture 'sem-hooks')
    Invoke-GitFixture -C $principal add .
    Invoke-GitFixture -C $principal -c user.name=Fixture -c user.email=fixture@localhost -c commit.gpgsign=false commit -qm base
    Invoke-GitFixture -C $principal worktree add -q --detach $vinculado HEAD
    'conteudo exclusivo do vinculado' | Set-Content -LiteralPath (Join-Path $vinculado 'efeito.txt')

    Push-Location -LiteralPath $principal
    try {
        & $dispatcher 'Corrigir um bug' *> $null
        Assert-Confinamento $estado.Chamadas[0] 'workspace-write' $principal
        Assert-Que ($estado.Chamadas[0].Argumentos -contains 'model_reasoning_effort="medium"') 'Esforco padrao do Sol'

        $estado.SimularCota = $true
        & $dispatcher 'Auditar o contrato WASM' -Worktree $vinculado *> $null
        Assert-Que ($estado.Chamadas.Count -eq 3) 'Esperava auditoria com fallback controlado'
        foreach ($chamada in @($estado.Chamadas[1], $estado.Chamadas[2])) {
            Assert-Confinamento $chamada 'read-only' $vinculado
            Assert-Que ($chamada.Prompt -match 'conteudo exclusivo do vinculado') 'O diff veio do checkout incorreto'
        }
        Assert-Que ($estado.Chamadas[2].Argumentos -contains 'gpt-6.2-sol') 'Fallback esperado para Sol'

        & $dispatcher 'Inspecionar screenshot' -Agent terra -ReadOnly -RawPrompt *> $null
        Assert-Confinamento $estado.Chamadas[3] 'read-only' $principal
        Assert-Que ($estado.Chamadas[3].Prompt.Trim() -eq 'Inspecionar screenshot') 'RawPrompt foi modificado'

        & $dispatcher 'Corrigir um bug' -Worktree $vinculado -DryRun *> $null
        Assert-Que ($estado.Chamadas.Count -eq 4) 'DryRun invocou Codex'
        $ErrorActionPreference = 'Continue'
        & $dispatcher 'Corrigir um bug' -Worktree $principal *> $null
        Assert-Que ($LASTEXITCODE -eq 2 -and $estado.Chamadas.Count -eq 4) 'Checkout principal aceito em -Worktree'

        Move-Item -LiteralPath (Join-Path $vinculado '.git') -Destination (Join-Path $vinculado 'git-vinculado.original')
        Invoke-GitFixture -C $vinculado init -q
        & $dispatcher 'Corrigir um bug' -Worktree $vinculado -DryRun *> $null
        Assert-Que ($LASTEXITCODE -eq 2 -and $estado.Chamadas.Count -eq 4) 'Repo independente aceito em -Worktree'
    } finally {
        Pop-Location
    }
} finally {
    $env:USERPROFILE = $perfilAnterior
    if ([System.IO.Path]::GetDirectoryName($fixture) -eq $tmp -and
        [System.IO.Path]::GetFileName($fixture).StartsWith('vfx-dispatch-test-')) {
        Remove-Item -LiteralPath $fixture -Recurse -Force
    }
}
Write-Output 'Dispatch: sandbox, fallback, worktree e dry run verificados.'
