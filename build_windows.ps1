#Requires -Version 5.1
param(
    [ValidateSet("Debug", "Release")]
    [string]$Config = "Debug",
    [string]$QtRoot = "",
    [string]$BoostRoot = "",
    [switch]$Run
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $RepoRoot "build"

function Find-VsDevCmd {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) {
        throw "vswhere.exe not found. Install Visual Studio 2022 with the Desktop development with C++ workload."
    }
    $installPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $installPath) {
        throw "Visual Studio C++ toolset not found."
    }
    $vsDevCmd = Join-Path $installPath "Common7\Tools\VsDevCmd.bat"
    if (-not (Test-Path $vsDevCmd)) {
        throw "VsDevCmd.bat not found in $installPath"
    }
    return $vsDevCmd
}

function Find-QtRoot {
    param([string]$Hint)
    $candidates = @()
    if ($Hint) { $candidates += $Hint }
    if ($env:QTDIR) { $candidates += $env:QTDIR }
    if ($env:CMAKE_PREFIX_PATH) { $candidates += ($env:CMAKE_PREFIX_PATH -split ";") }
    $candidates += @(
        "C:\tools\Qt\5.15.2\msvc2019_64",
        "C:\Qt\5.15.2\msvc2019_64",
        (Join-Path $env:USERPROFILE "Qt\5.15.2\msvc2019_64")
    )
    foreach ($root in @("C:\tools\Qt", "C:\Qt", (Join-Path $env:USERPROFILE "Qt"))) {
        if (Test-Path $root) {
            $candidates += Get-ChildItem $root -Directory -ErrorAction SilentlyContinue |
                ForEach-Object { Get-ChildItem $_.FullName -Directory -Filter "msvc*_64" -ErrorAction SilentlyContinue } |
                ForEach-Object { $_.FullName }
        }
    }
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path (Join-Path $candidate "lib\cmake\Qt5\Qt5Config.cmake"))) {
            return (Resolve-Path $candidate).Path
        }
    }
    throw "Qt 5 MSVC 64-bit kit not found. Install Qt 5.15.2 (msvc2019_64) and pass -QtRoot, or set QTDIR."
}

function Test-BoostRootX64 {
    param([string]$Candidate)
    $headerPaths = @(
        (Join-Path $Candidate "boost\version.hpp"),
        (Join-Path $Candidate "include\boost-1_93\boost\version.hpp")
    )
    $hasHeaders = $false
    foreach ($header in $headerPaths) {
        if (Test-Path $header) { $hasHeaders = $true; break }
    }
    if (-not $hasHeaders) {
        $versioned = Get-ChildItem (Join-Path $Candidate "include") -Directory -Filter "boost-*" -ErrorAction SilentlyContinue |
            Where-Object { Test-Path (Join-Path $_.FullName "boost\version.hpp") }
        if ($versioned) { $hasHeaders = $true }
    }
    if (-not $hasHeaders) { return $false }

    foreach ($libDir in @((Join-Path $Candidate "lib"), (Join-Path $Candidate "stage\lib"))) {
        if (-not (Test-Path $libDir)) { continue }
        $x64 = Get-ChildItem $libDir -Filter "*x64*" -ErrorAction SilentlyContinue
        $x32 = Get-ChildItem $libDir -Filter "*x32*" -ErrorAction SilentlyContinue
        if ($x64) { return $true }
        if ($x32) { return $false }
        if (Get-ChildItem $libDir -Filter "*boost_log*" -ErrorAction SilentlyContinue) { return $true }
    }
    return $false
}

function Find-BoostRoot {
    param([string]$Hint)
    $candidates = @()
    if ($Hint) { $candidates += $Hint }
    $candidates += "C:\tools\boost-1.93.0-msvc-x64"
    if ($env:BOOST_ROOT) { $candidates += $env:BOOST_ROOT }
    $candidates += @(
        "C:\tools\boost_1_93_0",
        "C:\local\boost"
    )
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate) -and (Test-BoostRootX64 $candidate)) {
            return (Resolve-Path $candidate).Path
        }
    }
    throw "Boost x64 not found. Build Boost for MSVC x64 and pass -BoostRoot, or set BOOST_ROOT."
}

$vsDevCmd = Find-VsDevCmd
$qt = Find-QtRoot -Hint $QtRoot
$boost = Find-BoostRoot -Hint $BoostRoot

Write-Host "Qt:    $qt"
Write-Host "Boost: $boost"
Write-Host "Config: $Config"

New-Item -ItemType Directory -Force -Path $BuildDir | Out-Null

$cmakePrefix = "$qt;$boost"
$configure = @(
    "cmake",
    "-S", "`"$RepoRoot`"",
    "-B", "`"$BuildDir`"",
    "-G", "Ninja",
    "-DCMAKE_BUILD_TYPE=$Config",
    "-DCMAKE_PREFIX_PATH=`"$cmakePrefix`"",
    "-DBOOST_ROOT=`"$boost`"",
    "-DBoost_ROOT=`"$boost`""
) -join " "

$build = "cmake --build `"$BuildDir`" --config $Config"
$command = "`"$vsDevCmd`" -arch=amd64 -host_arch=amd64 && $configure && $build"

cmd /c $command
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

$exe = Join-Path $BuildDir "src\loft.exe"
if (-not (Test-Path $exe)) {
    $exe = Join-Path $BuildDir "src\$Config\loft.exe"
}
Write-Host "Built: $exe"

if ($Run) {
    & $exe
}
