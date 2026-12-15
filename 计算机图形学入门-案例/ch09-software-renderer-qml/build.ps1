<# Builds, deploys and tests the standalone software rasterization demo. #>
param(
    [string]$QtPrefix = "",
    [string]$CompilerBin = "",
    [string]$CMake = "",
    [string]$Ninja = "",
    [ValidateSet("Release", "Debug")][string]$Configuration = "Release",
    [switch]$SkipDeploy
)
$ErrorActionPreference = "Stop"

if (-not $QtPrefix) {
    $QtPrefix = @("C:\Qt\6.5.3\mingw_64", "D:\Qt\6.9.3\mingw_64") |
        Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
}
if (-not $QtPrefix -or -not (Test-Path -LiteralPath (Join-Path $QtPrefix "bin\Qt6Core.dll"))) {
    throw "Qt MinGW kit not found. Supply -QtPrefix explicitly."
}
$qtRoot = Split-Path (Split-Path $QtPrefix -Parent) -Parent
if (-not $CMake) { $CMake = Join-Path $qtRoot "Tools\CMake_64\bin\cmake.exe" }
if (-not $Ninja) { $Ninja = Join-Path $qtRoot "Tools\Ninja\ninja.exe" }
if (-not $CompilerBin) {
    $candidates = @(Get-ChildItem -LiteralPath (Join-Path $qtRoot "Tools") -Directory -Filter "mingw*" |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName "bin\g++.exe") })
    if ($candidates.Count -ne 1) { throw "Supply -CompilerBin for the MinGW version matching your Qt kit." }
    $CompilerBin = Join-Path $candidates[0].FullName "bin"
}
foreach ($toolPath in @($CMake, $Ninja, (Join-Path $CompilerBin "g++.exe"))) {
    if (-not (Test-Path -LiteralPath $toolPath)) { throw "Required tool not found: $toolPath" }
}

$originalPath = $env:PATH
$projectRoot = (Resolve-Path -LiteralPath $PSScriptRoot).Path
# This project uses T:; the existing ray tracer uses R:.
$buildDrive = "T:"
$mapped = $false
if (Test-Path -LiteralPath ($buildDrive + "\")) { throw "T: is already in use. Free that letter before building." }
try {
    $env:PATH = "$CompilerBin;$(Join-Path $QtPrefix 'bin');$originalPath"
    & subst.exe $buildDrive $projectRoot
    if ($LASTEXITCODE -ne 0) { throw "Could not map project to T:." }
    $mapped = $true
    & $CMake -S 'T:\' -B 'T:\build-ascii' -G Ninja `
        ("-DCMAKE_PREFIX_PATH=" + $QtPrefix.Replace('\', '/')) `
        ("-DCMAKE_MAKE_PROGRAM=" + $Ninja.Replace('\', '/')) `
        ("-DCMAKE_CXX_COMPILER=" + (Join-Path $CompilerBin 'g++.exe').Replace('\', '/')) `
        ("-DCMAKE_BUILD_TYPE=" + $Configuration) -DBUILD_TESTING=ON
    if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }
    & $CMake --build 'T:\build-ascii' --parallel
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed." }

    if (-not $SkipDeploy) {
        & (Join-Path $PSScriptRoot 'deploy.ps1') -QtPrefix $QtPrefix -CompilerBin $CompilerBin -Configuration $Configuration
    }
    $ctest = Join-Path (Split-Path $CMake -Parent) 'ctest.exe'
    & $ctest --test-dir 'T:\build-ascii' --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "Tests failed." }
    Write-Host "Ready: $projectRoot\build-ascii\ch09_renderer.exe"
}
finally {
    if ($mapped) { & subst.exe $buildDrive /D | Out-Null }
    $env:PATH = $originalPath
}
