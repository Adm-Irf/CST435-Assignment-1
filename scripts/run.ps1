# Native Windows OpenMP execution. No Docker is required.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
Set-Location $projectRoot
$executable = Join-Path $projectRoot 'build/kmeans.exe'
$sources = Get-ChildItem src,include -File
$needsBuild = -not (Test-Path -LiteralPath $executable)
if (-not $needsBuild) {
    $buildTime = (Get-Item -LiteralPath $executable).LastWriteTimeUtc
    $needsBuild = @($sources | Where-Object LastWriteTimeUtc -gt $buildTime).Count -gt 0
}
if ($needsBuild) {
    & "$PSScriptRoot\build.bat"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
& $executable @args
exit $LASTEXITCODE
