param([string]$QtPrefix, [string]$CompilerBin, [string]$Target)
$ErrorActionPreference = 'Stop'

# The Qt 6.5.3 kit here fails to detect qwindows.dll in windeployqt.
# Copy QML imports, then follow each binary's PE import table using the matching MinGW.
$pending = [System.Collections.Generic.Queue[string]]::new()
$visited = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
$pending.Enqueue((Join-Path $Target 'GraphicsLab.exe'))

# Modules imported by the Basic controls style. Preserve qmldir and relative plugin paths.
$modules = @('QtQml', 'QtQml\Models', 'QtQml\WorkerScript', 'QtQuick', 'QtQuick\Window',
    'QtQuick\Layouts', 'QtQuick\Templates', 'QtQuick\Controls', 'QtQuick\Controls\Basic',
    'QtQuick\Controls\Basic\impl', 'QtQuick\Controls\impl')
foreach ($module in $modules) {
    $source = Join-Path $QtPrefix "qml\$module"
    $dest = Join-Path $Target "qml\$module"
    if (-not (Test-Path -LiteralPath $source)) { continue }
    New-Item -ItemType Directory -Path $dest -Force | Out-Null
    foreach ($file in Get-ChildItem -LiteralPath $source -File) {
        if ($file.Extension -in @('.debug', '.a', '.lib', '.pdb')) { continue }
        Copy-Item -LiteralPath $file.FullName -Destination $dest
        if ($file.Extension -eq '.dll') { $pending.Enqueue($file.FullName) }
    }
}
foreach ($plugin in @('platforms\qwindows.dll', 'imageformats\qsvg.dll')) {
    $source = Join-Path $QtPrefix "plugins\$plugin"
    $dest = Join-Path $Target $plugin
    New-Item -ItemType Directory -Path (Split-Path $dest -Parent) -Force | Out-Null
    Copy-Item -LiteralPath $source -Destination $dest
    $pending.Enqueue($source)
}

# Only deploy Qt and compiler runtime libraries. Windows provides system DLLs.
while ($pending.Count) {
    $binary = $pending.Dequeue()
    if (-not $visited.Add($binary)) { continue }
    $headers = & (Join-Path $CompilerBin 'objdump.exe') -p $binary
    if ($LASTEXITCODE) { throw "Cannot inspect $binary." }
    foreach ($line in $headers) {
        if ($line -notmatch 'DLL Name:\s*(.+\.dll)\s*$') { continue }
        $name = $Matches[1].Trim()
        $dll = @("$QtPrefix\bin\$name", "$CompilerBin\$name") |
            Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
        if ($dll -and -not $visited.Contains($dll)) {
            Copy-Item -LiteralPath $dll -Destination $Target
            $pending.Enqueue($dll)
        } elseif (-not $dll -and $name -match '^(Qt6|libgcc|libstdc|libwinpthread)') {
            throw "Missing runtime library: $name"
        }
    }
}

# Let the executable locate these modules even after removing the temporary drive.
@('[Paths]', 'Prefix=.', 'Plugins=.', 'QmlImports=qml') |
    Set-Content -LiteralPath (Join-Path $Target 'qt.conf') -Encoding Ascii
