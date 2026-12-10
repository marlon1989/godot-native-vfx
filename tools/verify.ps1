$ErrorActionPreference = "Stop"
Push-Location -LiteralPath (Join-Path $PSScriptRoot "..")
try {
    $fingerprint = python tools/verify_stop.py --begin
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & (Join-Path $PSScriptRoot "../tests/test_dispatch.ps1")
    foreach ($preset in "desktop", "web") {
        cmake --workflow --preset $preset
        if ($LASTEXITCODE -ne 0) {
            exit $LASTEXITCODE
        }
    }
    git diff --check HEAD
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    python tools/verify_stop.py --record $fingerprint
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} finally {
    Pop-Location
}
