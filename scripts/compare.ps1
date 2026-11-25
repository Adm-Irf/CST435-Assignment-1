# One native command: compile, compare, calculate speedup/efficiency and plot.
# The small Python environment is isolated under build/; no Docker is used.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
Set-Location $projectRoot
$executable = Join-Path $projectRoot 'build/kmeans.exe'
$needsBuild = -not (Test-Path -LiteralPath $executable)
if (-not $needsBuild) {
    $builtAt = (Get-Item -LiteralPath $executable).LastWriteTimeUtc
    $needsBuild = @(Get-ChildItem src, include -File | Where-Object {
        $_.LastWriteTimeUtc -gt $builtAt
    }).Count -gt 0
}
if ($needsBuild) {
    & "$PSScriptRoot\build.bat"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
$python = Join-Path $projectRoot 'build/venv/Scripts/python.exe'
if (-not (Test-Path -LiteralPath $python)) {
    Write-Host 'Creating the graph environment (first run only)...'
    python -m venv build/venv
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& $python -c "import importlib.util; raise SystemExit(0 if importlib.util.find_spec('matplotlib') else 1)"
if ($LASTEXITCODE -ne 0) {
    & $python -m pip install --quiet --disable-pip-version-check -r requirements.txt
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& $python -B "$PSScriptRoot\compare.py" @args
exit $LASTEXITCODE
