param(
    [string]$QtPrefix = 'C:\Qt\6.5.3\mingw_64',
    [string]$CompilerBin,
    [switch]$BuildOnly,
    [switch]$Test
)

$ErrorActionPreference = 'Stop'
$QtPrefix = (Resolve-Path -LiteralPath $QtPrefix).Path
$tools = Join-Path (Split-Path (Split-Path $QtPrefix -Parent) -Parent) 'Tools'
$qtBin = Join-Path $QtPrefix 'bin'
$cmake = Join-Path $tools 'CMake_64\bin\cmake.exe'
$ctest = Join-Path $tools 'CMake_64\bin\ctest.exe'
$ninja = Join-Path $tools 'Ninja\ninja.exe'
if (-not $CompilerBin) {
    $kits = @(Get-ChildItem -LiteralPath $tools -Directory -Filter 'mingw*' |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'bin\g++.exe') })
    if ($kits.Count -ne 1) { throw 'Choose a matching MinGW kit with -CompilerBin.' }
    $CompilerBin = Join-Path $kits[0].FullName 'bin'
}
$compiler = Join-Path $CompilerBin 'g++.exe'
$deploy = Join-Path $PSScriptRoot 'Deploy.ps1'
foreach ($file in @($compiler, $deploy, $cmake, $ninja)) {
    if (-not (Test-Path -LiteralPath $file)) { throw "Missing tool: $file" }
}

# Give MinGW an ASCII source path. Only remove the mapping created by this invocation.
$drive = 'V:'
if (Test-Path -LiteralPath "$drive\") { throw "Drive $drive is occupied." }
$oldPath = $env:Path
& subst.exe $drive $PSScriptRoot
if ($LASTEXITCODE) { throw "Cannot map drive $drive." }
try {
    $env:Path = "$qtBin;$CompilerBin;$oldPath"
    $build = "$drive\build-ascii"
    $tests = if ($Test) { 'ON' } else { 'OFF' }

    # Find the notes next to the examples. Windows PowerShell 5 also reads this ASCII script.
    $repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
    $notes = Join-Path $build 'book'
    New-Item -ItemType Directory -Force -Path "$notes\assets" | Out-Null
    $book = Get-ChildItem -LiteralPath $repo -Directory |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'assets\Chapter03.svg') }
    foreach ($number in 2..16) {
        $id = $number.ToString('00')
        $page = Get-ChildItem -LiteralPath $book.FullName -Filter "*$id*.md"
        $image = Join-Path $book.FullName "assets\Chapter$id.svg"
        if (-not $page -or -not (Test-Path -LiteralPath $image)) {
            throw "Missing source note or diagram for chapter $number."
        }
        Copy-Item -LiteralPath $page.FullName -Destination "$notes\Chapter$id.md"
        Copy-Item -LiteralPath $image -Destination "$notes\assets"
    }

    & $cmake -S "$drive\" -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DLAB_TESTS=$tests" `
        ("-DLAB_NOTES=" + $notes.Replace('\', '/')) ("-DCMAKE_PREFIX_PATH=" + $QtPrefix.Replace('\', '/')) `
        ("-DCMAKE_CXX_COMPILER=" + $compiler.Replace('\', '/')) ("-DCMAKE_MAKE_PROGRAM=" + $ninja.Replace('\', '/'))
    if ($LASTEXITCODE) { throw 'CMake configuration failed.' }
    & $cmake --build $build --parallel 6
    if ($LASTEXITCODE) { throw 'Compilation failed.' }
    # Keep the portable bundle separate from build products and optional test runners.
    $bundle = "$drive\artifacts\GraphicsLab-02-16"
    New-Item -ItemType Directory -Force -Path $bundle | Out-Null
    Copy-Item -LiteralPath "$build\GraphicsLab.exe" -Destination $bundle
    & $deploy -QtPrefix $QtPrefix -CompilerBin $CompilerBin -Target $bundle
    if ($Test) {
        & $ctest --test-dir $build --output-on-failure
        if ($LASTEXITCODE) { throw 'Tests failed.' }
    }
}
finally {
    & subst.exe $drive /D | Out-Null
    $env:Path = $oldPath
}

$exe = Join-Path $PSScriptRoot 'artifacts\GraphicsLab-02-16\GraphicsLab.exe'
Write-Host "Ready: $exe"
if (-not $BuildOnly) {
    # This is the interactive application the user requested.
    Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe -Parent)
}
