# Starts the database, the backend, the QA agent and the dashboard on this computer.
# Each program gets its own window. Close the window to stop the program.
#
#   ./Infrastructure/scripts/start.ps1
#   ./Infrastructure/scripts/start.ps1 -SkipDatabase    PostgreSQL is already running without Docker

param([switch]$SkipDatabase)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot/../..").Path

function New-Secret {
    $bytes = New-Object byte[] 24
    $generator = [Security.Cryptography.RandomNumberGenerator]::Create()
    $generator.GetBytes($bytes)
    $generator.Dispose()
    return -join ($bytes | ForEach-Object { $_.ToString("x2") })
}

function Read-Settings([string]$path) {
    $settings = @{}
    foreach ($line in Get-Content $path) {
        if ($line -match '^\s*([A-Z_]+)\s*=\s*(.*?)\s*$') {
            $settings[$Matches[1]] = $Matches[2]
        }
    }
    foreach ($name in "POSTGRES_PORT", "POSTGRES_PASSWORD", "AGENT_NAME", "AGENT_KEY") {
        if (-not $settings[$name]) { throw "$name is missing in $path." }
    }
    return $settings
}

function Wait-ForBackend([Diagnostics.Process]$process) {
    foreach ($attempt in 1..60) {
        if ($process.HasExited) { throw "The backend stopped. Check the database settings in .env." }
        try {
            Invoke-WebRequest "http://localhost:5080/api/test-suites" -UseBasicParsing -TimeoutSec 2 | Out-Null
            return
        }
        catch { Start-Sleep -Seconds 1 }
    }
    throw "The backend did not start within a minute."
}

# ---------------------------------------------------------------- preparation

if (-not (Test-Path "$root/Engine/builds/*/RenderCore.exe")) {
    throw "There is no engine build yet. Run ./Infrastructure/scripts/build-engine.ps1 first."
}

if (-not (Test-Path "$root/.env")) {
    Write-Host "Creating .env with random passwords"
    @("POSTGRES_PORT=5432", "POSTGRES_PASSWORD=$(New-Secret)", "AGENT_NAME=local-agent", "AGENT_KEY=$(New-Secret)") |
        Set-Content "$root/.env" -Encoding ascii
}
$settings = Read-Settings "$root/.env"

$python = & "$PSScriptRoot/python-environment.ps1"

if (-not (Test-Path "$root/Frontend/node_modules")) {
    Write-Host "Installing the packages of the dashboard"
    npm.cmd ci --prefix "$root/Frontend" --no-fund --no-audit
    if ($LASTEXITCODE -ne 0) { throw "The dashboard packages could not be installed." }
}

# ---------------------------------------------------------------------- start

if (-not $SkipDatabase) {
    if (-not (Get-Command docker -ErrorAction SilentlyContinue)) {
        throw "Docker was not found. Install it, or use your own PostgreSQL server with -SkipDatabase (see README.md)."
    }
    docker compose --project-directory $root up --detach --wait
    if ($LASTEXITCODE -ne 0) { throw "The database could not be started. Is Docker running?" }
}

# The programs inherit these variables, so the secrets are not visible in their command lines.
$env:ConnectionStrings__RenderCore = "Host=127.0.0.1;Port=$($settings.POSTGRES_PORT);Database=rendercore;" +
    "Username=rendercore;Password=$($settings.POSTGRES_PASSWORD)"
$env:AgentAuthentication__Agents__0__Name = $settings.AGENT_NAME
$env:AgentAuthentication__Agents__0__Key = $settings.AGENT_KEY
$env:Agent__Name = $settings.AGENT_NAME
$env:Agent__Key = $settings.AGENT_KEY
$env:Agent__PythonPath = $python

Write-Host "Starting the backend"
$backend = Start-Process dotnet "run --configuration Release" -WorkingDirectory "$root/Backend/RenderCore.Api" -PassThru
Wait-ForBackend $backend

Write-Host "Starting the QA agent and the dashboard"
Start-Process dotnet "run --configuration Release" -WorkingDirectory "$root/Agent/RenderCore.Agent"
Start-Process npm.cmd "run dev" -WorkingDirectory "$root/Frontend"

Write-Host "RenderCore is running. Open http://localhost:5173"
