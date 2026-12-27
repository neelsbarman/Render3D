# Creates QA/.venv with the packages for the image comparison and returns the path of its Python.
# The other scripts call this one, so it does not have to be started by hand.

$ErrorActionPreference = "Stop"
$qa = (Resolve-Path "$PSScriptRoot/../../QA").Path
$python = "$qa/.venv/Scripts/python.exe"

if (-not (Test-Path $python)) {
    Write-Host "Creating the Python environment in QA/.venv"
    python -m venv "$qa/.venv"
    if ($LASTEXITCODE -ne 0) { throw "The Python environment could not be created. Is Python 3.10 or newer installed?" }
}

& $python -m pip install --quiet --disable-pip-version-check -r "$qa/requirements.txt" | Out-Host
if ($LASTEXITCODE -ne 0) { throw "The Python packages could not be installed." }

return $python
