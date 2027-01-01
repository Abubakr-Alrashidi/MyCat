# SPDX-License-Identifier: MIT
# Build a synthetic CPU and render-time test in the ignored build directory.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    if (!(Test-Path -LiteralPath build/cat.res)) { & .\build.ps1 }
    $libs = @('-lgdiplus','-lgdi32','-lcomdlg32','-lshell32','-lole32','-loleaut32',
              '-luuid','-lwinmm','-lxinput9_1_0')
    & g++ src/bench.cpp build/cat.res -DUNICODE -std=c++20 -O2 -s -static -o build/measure.exe @libs
    if ($LASTEXITCODE) { throw 'Benchmark compilation failed.' }
    & .\build\measure.exe
    if ($LASTEXITCODE) { throw 'Benchmark failed.' }
} finally {
    Pop-Location
}