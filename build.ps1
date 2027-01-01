# SPDX-License-Identifier: MIT
[CmdletBinding()]
param([switch]$Test, [switch]$LocalSettings, [switch]$Community)

$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    # Keep outputs separate from sources and any installed copy of MyCat.
    $build = Join-Path $PSScriptRoot 'build'
    New-Item -ItemType Directory -Force -Path $build | Out-Null
    $exe = Join-Path $build 'MyCat.exe'
    $target = & g++ -dumpmachine
    if ($LASTEXITCODE -or $target -notmatch '^x86_64-.*mingw') {
        throw 'Use the 64-bit MinGW-w64 C++ compiler.'
    }

    # Compile the resources before linking the single translation unit.
    $defines = @()
    if ($Community) { $defines += '-DMYCAT_COMMUNITY' }
    & windres @defines cat.rc -O coff -o build/cat.res
    if ($LASTEXITCODE) { throw 'Resource compilation failed.' }
    # A modern subsystem version and an application manifest both keep Windows
    # from reading the executable as an unpacked XP-era binary.
    $options = @('-std=c++20', '-O2', '-s', '-static', '-municode', '-mwindows',
                 '-finput-charset=UTF-8', '-Wl,--no-insert-timestamp',
                 '-Wl,--major-os-version,6', '-Wl,--minor-os-version,1',
                 '-Wl,--major-subsystem-version,6', '-Wl,--minor-subsystem-version,1',
                 '-Wl,--major-image-version,2', '-Wl,--minor-image-version,1',
                 '-Wl,--dynamicbase', '-Wl,--nxcompat', '-Wl,--high-entropy-va')
    if (!$LocalSettings) { $options += '-DMYCAT_SINGLE' }
    $libs = @('-lgdiplus', '-lgdi32', '-lcomdlg32', '-lshell32', '-lole32', '-loleaut32',
              '-luuid', '-lwinmm', '-lxinput9_1_0')
    & g++ src/MyCat.cpp build/cat.res @options @defines -o $exe @libs
    if ($LASTEXITCODE) { throw 'C++ build failed.' }
    Write-Output "Built $exe"

    if ($Test) {
        # Run diagnostics in a fresh directory. The GUI executable exits before
        # registering its hotkeys, tray icon or background input devices.
        $out = Join-Path $build ('tests-' + [guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $out | Out-Null
        foreach ($mode in '--test', '--motion-test', '--feature-test', '--gui-test', '--preview', '--icon', '--collection') {
            $process = Start-Process -FilePath $exe -WorkingDirectory $out -ArgumentList $mode -WindowStyle Hidden -Wait -PassThru
            if ($process.ExitCode -ne 0) { throw "$mode failed with exit code $($process.ExitCode)" }
            Write-Output "$mode passed"
        }
        $images = Get-ChildItem -LiteralPath $out -Filter '*.png' -File
        $expected = if ($Community) { 26 } else { 29 }
        if ($images.Count -ne $expected) { throw "Expected $expected generated images." }
        Write-Output "Rendered previews in $out"
    }
} finally {
    Pop-Location
}


