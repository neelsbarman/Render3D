# Renders every scene with every graphics API and compares the images with QA/Baselines.
# This does the visual part of the QA platform without the backend, for example in CI.
#
#   ./Infrastructure/scripts/check-images.ps1
#   ./Infrastructure/scripts/check-images.ps1 -UpdateBaselines    after an intended change; look at the images first

param(
    [string]$Version = "1.0.0",
    [switch]$UpdateBaselines
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$build = "$root/Engine/builds/$Version"
if (-not (Test-Path "$build/RenderCore.exe")) {
    throw "Engine $Version is not built. Run ./Infrastructure/scripts/build-engine.ps1 -Version $Version first."
}
$python = & "$PSScriptRoot/python-environment.ps1"
$failures = @()

foreach ($api in "OpenGL", "DirectX11") {
    foreach ($scene in Get-ChildItem "$build/scenes/*.json") {
        $name = $scene.BaseName
        $output = "$root/artifacts/check-images/$api/$name"

        & "$build/RenderCore.exe" --test-mode --api $api --scene $name --resolution 1280x720 --capture --output $output | Out-Null
        if ($LASTEXITCODE -ne 0) {
            Write-Host "FAILED  $api $name - the engine stopped with exit code $LASTEXITCODE, see $output/engine.log"
            $failures += "$api $name"
            continue
        }

        $arguments = @("$root/QA/VisualRegression/image_compare.py",
            "--baseline", "$root/QA/Baselines/$api/${name}_1280x720.png",
            "--actual", "$output/actual.png",
            "--output", $output)
        if ($UpdateBaselines) { $arguments += "--update-baseline" }

        $message = & $python $arguments
        if ($LASTEXITCODE -ne 0) { $failures += "$api $name" }
        Write-Host "$(if ($LASTEXITCODE -eq 0) { 'OK    ' } else { 'FAILED' })  $api $name - $message"
    }
}

if ($failures) { exit 1 }
