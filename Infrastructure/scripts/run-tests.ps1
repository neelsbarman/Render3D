# Runs all automated tests. Build the engine first (build-engine.ps1).
#
#   ./Infrastructure/scripts/run-tests.ps1
#   ./Infrastructure/scripts/run-tests.ps1 -SkipGraphics    for computers without a GPU or display
#
# The backend tests need a PostgreSQL server where they can create a temporary database:
#   $env:RENDERCORE_TEST_DB = "Host=127.0.0.1;Port=5432;Username=rendercore;Password=..."

param([switch]$SkipGraphics)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$script:failures = @()

function Invoke-Check([string]$name, [scriptblock]$command) {
    Write-Host "`n=== $name" -ForegroundColor Cyan
    & $command
    if ($LASTEXITCODE -ne 0) { $script:failures += $name }
}

$python = & "$PSScriptRoot/python-environment.ps1"

$programs = "$root/Engine/build/bin/Release"
if (-not (Test-Path "$programs/RenderCoreUnitTests.exe")) {
    throw "The engine tests are not built. Run ./Infrastructure/scripts/build-engine.ps1 first."
}

Invoke-Check "Engine unit tests" { & "$programs/RenderCoreUnitTests.exe" --gtest_brief=1 }
Invoke-Check "Engine integration tests" { & "$programs/RenderCoreIntegrationTests.exe" --gtest_brief=1 }
if (-not $SkipGraphics) {
    Invoke-Check "Engine graphics tests" { & "$programs/RenderCoreGraphicsTests.exe" --gtest_brief=1 }
}
Invoke-Check "QA tests" { & $python -m pytest "$root/QA" -q }
Invoke-Check "Agent tests" { dotnet test "$root/Agent/RenderCore.Agent.sln" --nologo --verbosity quiet }

if (-not $env:RENDERCORE_TEST_DB) {
    Write-Warning "RENDERCORE_TEST_DB is not set, so the backend tests will be skipped."
}
Invoke-Check "Backend tests" { dotnet test "$root/Backend/RenderCore.Backend.sln" --nologo --verbosity quiet }

if (-not (Test-Path "$root/Frontend/node_modules")) {
    npm.cmd ci --prefix "$root/Frontend" --no-fund --no-audit
}
Invoke-Check "Dashboard lint" { npm.cmd run lint --prefix "$root/Frontend" }
Invoke-Check "Dashboard tests" { npm.cmd test --prefix "$root/Frontend" }
Invoke-Check "Dashboard build" { npm.cmd run build --prefix "$root/Frontend" }

if ($script:failures) {
    Write-Host "`nFailed: $($script:failures -join ', ')" -ForegroundColor Red
    exit 1
}
Write-Host "`nAll tests passed." -ForegroundColor Green
