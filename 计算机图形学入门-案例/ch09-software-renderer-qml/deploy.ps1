<# Copy this demo's QML modules and resolve their PE DLL dependencies.
   This avoids windeployqt's platform-plugin detection issue in the local Qt kit.
   Only generated files under build-ascii are written. #>
param(
    [Parameter(Mandatory=$true)][string]$QtPrefix,
    [Parameter(Mandatory=$true)][string]$CompilerBin,
    [ValidateSet("Release", "Debug")][string]$Configuration = "Release"
)
$ErrorActionPreference = 'Stop'
$destinationRoot = Join-Path $PSScriptRoot 'build-ascii'
$objdump = Join-Path $CompilerBin 'objdump.exe'
if (-not (Test-Path -LiteralPath $objdump)) { throw "Required dependency inspector not found: $objdump" }
if ($Configuration -eq 'Debug') { throw "Runtime deployment supports Release. For Debug, use -SkipDeploy and a Qt environment." }
$pending = [System.Collections.Generic.Queue[string]]::new()
$visited = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
$pending.Enqueue((Join-Path $destinationRoot 'ch09_renderer.exe'))

# QtQuick and QtQml are the only imported module trees. Copy runtime assets,
# omitting separate debug symbol files; relative module paths stay intact.
foreach ($module in @('QtQuick', 'QtQml')) {
    $sourceRoot = Join-Path $QtPrefix ("qml\" + $module)
    foreach ($file in Get-ChildItem -LiteralPath $sourceRoot -Recurse -File) {
        if ($file.Extension -in @('.debug', '.pdb', '.lib', '.a')) { continue }
        $relative = $file.FullName.Substring($sourceRoot.Length).TrimStart('\')
        $target = Join-Path $destinationRoot ("qml\" + $module + "\" + $relative)
        New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $target
        if ($file.Extension -eq '.dll') { $pending.Enqueue($file.FullName) }
    }
}
New-Item -ItemType Directory -Path (Join-Path $destinationRoot 'platforms') -Force | Out-Null
foreach ($platformName in @('qwindows.dll', 'qoffscreen.dll')) {
    $platform = Join-Path $QtPrefix ('plugins\platforms\' + $platformName)
    Copy-Item -LiteralPath $platform -Destination (Join-Path $destinationRoot ('platforms\' + $platformName))
    $pending.Enqueue($platform)
}

# Traverse dependencies rather than maintaining a hand-written Qt DLL list.
# Windows system libraries are supplied by the OS and are never copied.
while ($pending.Count -gt 0) {
    $binary = $pending.Dequeue()
    if (-not $visited.Add($binary)) { continue }
    $headers = & $objdump -p $binary
    if ($LASTEXITCODE -ne 0) { throw "Cannot inspect DLL dependencies: $binary" }
    foreach ($line in $headers) {
        if ($line -notmatch 'DLL Name:\s*(.+\.dll)\s*$') { continue }
        $dllName = $Matches[1].Trim()
        $source = @((Join-Path $QtPrefix ("bin\" + $dllName)), (Join-Path $CompilerBin $dllName)) |
            Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
        if ($source) {
            Copy-Item -LiteralPath $source -Destination (Join-Path $destinationRoot $dllName)
            if (-not $visited.Contains($source)) { $pending.Enqueue($source) }
        } elseif ($dllName -match '^(Qt6|libgcc|libstdc|libwinpthread)') {
            throw "Runtime dependency not found in the selected kit: $dllName"
        }
    }
}
# Keep plugin/module lookup relative to the executable after the drive alias is removed.
@('[Paths]', 'Prefix=.', 'Plugins=.', 'QmlImports=qml') | Set-Content -LiteralPath (Join-Path $destinationRoot 'qt.conf') -Encoding Ascii
Write-Host "Deployed QML modules, Windows backend and DLL dependencies ($($visited.Count) binaries inspected)."
