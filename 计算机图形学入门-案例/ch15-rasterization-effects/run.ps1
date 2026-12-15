param([switch]$NoBuild)
$ErrorActionPreference = "Stop"
if (-not $NoBuild) {
    Get-Process ch15_effects -ErrorAction SilentlyContinue | Stop-Process
    & (Join-Path $PSScriptRoot 'build.ps1')
}
$executable = Join-Path $PSScriptRoot 'build-ascii\ch15_effects.exe'
if (-not (Test-Path -LiteralPath $executable)) { throw "Build first: powershell -ExecutionPolicy Bypass -File .\build.ps1" }
& $executable
exit $LASTEXITCODE
