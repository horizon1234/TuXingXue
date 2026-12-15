param([switch]$NoBuild)
$ErrorActionPreference = "Stop"
if (-not $NoBuild) {
    Get-Process ch06_rasterization -ErrorAction SilentlyContinue | Stop-Process
    & (Join-Path $PSScriptRoot 'build.ps1')
}
$executable = Join-Path $PSScriptRoot 'build-ascii\ch06_rasterization.exe'
if (-not (Test-Path -LiteralPath $executable)) { throw "Build first: powershell -ExecutionPolicy Bypass -File .\build.ps1" }
& $executable
exit $LASTEXITCODE
