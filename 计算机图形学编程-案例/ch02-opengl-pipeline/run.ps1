param(
    [string]$QtPrefix = 'C:\Qt\6.5.3\mingw_64',
    [string]$CompilerBin,
    [switch]$BuildOnly
)

$ErrorActionPreference = 'Stop'
$QtPrefix = (Resolve-Path -LiteralPath $QtPrefix).Path
$qtBin = Join-Path $QtPrefix 'bin'
$tools = Join-Path (Split-Path (Split-Path $QtPrefix -Parent) -Parent) 'Tools'
$cmake = Join-Path $tools 'CMake_64\bin\cmake.exe'
$ninja = Join-Path $tools 'Ninja\ninja.exe'

if (-not $CompilerBin) {
    $kits = @(Get-ChildItem -LiteralPath $tools -Directory -Filter 'mingw*' |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'bin\g++.exe') })
    if ($kits.Count -ne 1) { throw 'Set -CompilerBin to the bin folder of the MinGW kit that matches Qt.' }
    $CompilerBin = Join-Path $kits[0].FullName 'bin'
}
$CompilerBin = (Resolve-Path -LiteralPath $CompilerBin).Path
$compiler = Join-Path $CompilerBin 'g++.exe'
$objdump = Join-Path $CompilerBin 'objdump.exe'
foreach ($tool in @($cmake, $ninja, $compiler, $objdump)) {
    if (-not (Test-Path -LiteralPath $tool)) { throw "Required tool missing: $tool" }
}

# Keep CMake and the Qt tools on a stable ASCII path, even inside a Chinese-named workspace.
$drive = 'V:'
$source = $drive + '\'
$build = $source + 'build-ascii'
if (Test-Path -LiteralPath $source) { throw "Drive $drive is already in use." }

$originalPath = $env:Path
& subst.exe $drive $PSScriptRoot
if ($LASTEXITCODE -ne 0) { throw "Could not map the project to drive $drive." }
try {
    $env:Path = "$qtBin;$CompilerBin;$originalPath"
    & $cmake -S $source -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release `
        ("-DCMAKE_PREFIX_PATH=" + $QtPrefix.Replace('\', '/')) `
        ("-DCMAKE_CXX_COMPILER=" + $compiler.Replace('\', '/')) `
        ("-DCMAKE_MAKE_PROGRAM=" + $ninja.Replace('\', '/'))
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }

    & $cmake --build $build --parallel
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }

    # Deploy the app's QML modules, Windows plugin, and their DLL dependencies
    # using the same approach as the rasterization examples in this repository.
    $pending = [System.Collections.Generic.Queue[string]]::new()
    $visited = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $pending.Enqueue((Join-Path $build 'ch02_pipeline.exe'))
    foreach ($module in @('QtQuick', 'QtQml')) {
        $moduleRoot = Join-Path $QtPrefix "qml\$module"
        foreach ($file in Get-ChildItem -LiteralPath $moduleRoot -Recurse -File) {
            if ($file.Extension -in @('.a', '.lib', '.pdb', '.debug')) { continue }
            $relative = $file.FullName.Substring($moduleRoot.Length).TrimStart('\')
            $target = Join-Path $build "qml\$module\$relative"
            New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force | Out-Null
            Copy-Item -LiteralPath $file.FullName -Destination $target
            if ($file.Extension -eq '.dll') { $pending.Enqueue($file.FullName) }
        }
    }
    $platform = Join-Path $QtPrefix 'plugins\platforms\qwindows.dll'
    $platformDir = Join-Path $build 'platforms'
    New-Item -ItemType Directory -Path $platformDir -Force | Out-Null
    Copy-Item -LiteralPath $platform -Destination $platformDir
    $pending.Enqueue($platform)

    while ($pending.Count -gt 0) {
        $binary = $pending.Dequeue()
        if (-not $visited.Add($binary)) { continue }
        $headers = & $objdump -p $binary
        if ($LASTEXITCODE -ne 0) { throw "Cannot inspect dependencies of $binary" }
        foreach ($line in $headers) {
            if ($line -notmatch 'DLL Name:\s*(.+\.dll)\s*$') { continue }
            $name = $Matches[1].Trim()
            $dll = @((Join-Path $qtBin $name), (Join-Path $CompilerBin $name)) |
                Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
            if ($dll) {
                Copy-Item -LiteralPath $dll -Destination $build
                $pending.Enqueue($dll)
            } elseif ($name -match '^(Qt6|libgcc|libstdc|libwinpthread)') {
                throw "Runtime dependency missing in the kit: $name"
            }
        }
    }
    @('[Paths]', 'Prefix=.', 'Plugins=.', 'QmlImports=qml') |
        Set-Content -LiteralPath (Join-Path $build 'qt.conf') -Encoding Ascii
}
finally {
    & subst.exe $drive /D | Out-Null
    $env:Path = $originalPath
}

$executable = Join-Path $PSScriptRoot 'build-ascii\ch02_pipeline.exe'
Write-Host "Ready: $executable"
if (-not $BuildOnly) { Start-Process -FilePath $executable -WorkingDirectory (Split-Path $executable -Parent) }
