param(
    [Parameter(Mandatory = $true)][string]$Godot,
    [Parameter(Mandatory = $true)][string]$Project,
    [Parameter(Mandatory = $true)][string]$Output,
    [ValidateSet('reference', 'diagnostic')][string]$Mode = 'reference'
)

$ErrorActionPreference = 'Stop'
$prefabs = @('vfx_Projectile01_Impact', 'vfx_Projectile02_Impact')
$nodes = @{
    vfx_Projectile01_Impact = @('Flash', 'Shockwave', 'BeamDark', 'ImpactMarkBright',
        'ImpactMarkDark', 'ImpactParticlesBright', 'ImpactParticlesDark', 'Fire')
    vfx_Projectile02_Impact = @('Flash', 'Shockwave', 'BeamDark', 'ImpactMarkBright',
        'ImpactMarkDark', 'ImpactParticlesBright1', 'ImpactParticlesBright2',
        'ImpactParticlesDark', 'ImpactBeam')
}

function New-CaptureTasks {
    param([string]$CaptureMode)
    $seeds = if ($CaptureMode -eq 'reference') {
        1..144 | ForEach-Object { 100000 * $_ + 7 }
    } else {
        @(100007, 7200007, 14400007)
    }
    foreach ($prefab in $prefabs) {
        $selections = if ($CaptureMode -eq 'reference') { @('ALL') } else { $nodes[$prefab] }
        foreach ($selection in $selections) {
            foreach ($seed in $seeds) {
                [pscustomobject]@{ Prefab = $prefab; Selection = $selection; Seed = $seed }
            }
        }
    }
}

function Get-ProjectFingerprint {
    param([string]$Root)
    $lines = Get-ChildItem -LiteralPath $Root -Recurse -File |
        Where-Object { $_.FullName -notmatch '[\\/]\.godot[\\/]' } |
        Sort-Object FullName |
        ForEach-Object { '{0}={1}' -f $_.FullName.Substring($Root.Length),
            (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash }
    $bytes = [Text.Encoding]::UTF8.GetBytes($lines -join "`n")
    return [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
}

function Confirm-CaptureManifest {
    $version = (& $Godot --version).Trim()
    if ($LASTEXITCODE -ne 0 -or $version -notmatch '^4\.7\.2\.stable\.official\.') {
        throw "Godot 4.7.2 oficial obrigatorio; encontrado: $version"
    }
    $manifest = [ordered]@{ schema = 1; godot = $version; width = 640; height = 360;
        fps = 60; quit_after = 32; frames = @(20, 25, 30);
        project_sha256 = Get-ProjectFingerprint (Resolve-Path -LiteralPath $Project).Path }
    $expected = $manifest | ConvertTo-Json -Compress
    $path = Join-Path $Output 'capture_manifest.json'
    if (Test-Path -LiteralPath $path) {
        if ((Get-Content -Raw -LiteralPath $path).Trim() -ne $expected) {
            throw "manifesto de captura diverge: $path"
        }
        return
    }
    if (Get-ChildItem -LiteralPath $Output -Directory | Select-Object -First 1) {
        throw "capturas existentes sem manifesto confiavel: $Output"
    }
    Set-Content -LiteralPath $path -Value $expected -Encoding utf8NoBOM
}

if (-not (Test-Path -LiteralPath $Godot -PathType Leaf)) {
    throw "Godot nao encontrado: $Godot"
}
if (-not (Test-Path -LiteralPath $Project -PathType Container)) {
    throw "Projeto limpo nao encontrado: $Project"
}
New-Item -ItemType Directory -Path $Output -Force | Out-Null
Confirm-CaptureManifest
$tasks = @(New-CaptureTasks $Mode)
$done = 0
$tasks | ForEach-Object -Parallel {
    $task = $_
    $folder = '{0}_{1}_{2}' -f $task.Prefab, $task.Selection, $task.Seed
    $capture = Join-Path $using:Output $folder
    $kept = @(20, 25, 30 | ForEach-Object { Join-Path $capture ('f{0:d8}.png' -f $_) })
    if (($kept | Where-Object { -not (Test-Path -LiteralPath $_) }).Count -eq 0) {
        Write-Output "SKIP $folder"
        return
    }
    New-Item -ItemType Directory -Path $capture -Force | Out-Null
    $movie = Join-Path $capture 'f.png'
    $log = Join-Path $capture 'godot.log'
    & $using:Godot --path $using:Project --resolution 640x360 --fixed-fps 60 `
        --quit-after 32 --write-movie $movie res://RunProjectile.tscn -- `
        $task.Prefab $task.Selection $task.Seed *> $log
    if ($LASTEXITCODE -ne 0) {
        throw "Godot falhou em $folder (exit $LASTEXITCODE): $log"
    }
    Get-ChildItem -LiteralPath $capture -Filter 'f*.png' |
        Where-Object { $_.FullName -notin $kept } |
        ForEach-Object { Remove-Item -LiteralPath $_.FullName }
    Write-Output "OK $folder"
} -ThrottleLimit 4 | ForEach-Object {
    $done++
    Write-Progress -Activity "Capturas $Mode" -Status "$_" -PercentComplete (100 * $done / $tasks.Count)
    Write-Output "[$done/$($tasks.Count)] $_"
}
Write-Progress -Activity "Capturas $Mode" -Completed
