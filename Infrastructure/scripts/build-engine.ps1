# Builds the C++ engine and installs it to Engine/builds/<version>, where the QA agent finds it.
#
#   ./Infrastructure/scripts/build-engine.ps1
#   ./Infrastructure/scripts/build-engine.ps1 -Version 1.1.0
#   ./Infrastructure/scripts/build-engine.ps1 -Configuration Debug

param(
    [string]$Version = "1.0.0",
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
if ($Version -notmatch '^\d+\.\d+\.\d+$') {
    throw "The version must look like 1.2.3, got '$Version'."
}
$engine = Resolve-Path "$PSScriptRoot/../../Engine"

# Visual Studio brings its own CMake, which is usually not on the PATH.
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        # Other products (e.g. SQL Server Management Studio) are listed too, so ask for the C++ tools.
        $cmake = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
            -find "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" |
            Select-Object -First 1
    }
}
if (-not $cmake) {
    throw "CMake was not found. Install CMake or the 'Desktop development with C++' workload of Visual Studio."
}

& $cmake -S $engine -B "$engine/build" "-DRENDERCORE_VERSION=$Version"
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }

& $cmake --build "$engine/build" --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) { throw "The build failed." }

& $cmake --install "$engine/build" --config $Configuration --prefix "$engine/builds/$Version"
if ($LASTEXITCODE -ne 0) { throw "The installation failed." }

Write-Host "RenderCore $Version is ready in Engine/builds/$Version"
