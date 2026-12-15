#requires -Version 5.1
<#
.SYNOPSIS
Builds both plugin DLLs (Qt 5 for MO2 2.4.4 and Qt 6 for MO2 2.5.0+) and runs
the automated test suite.

.DESCRIPTION
Outputs:
  build-qt5\Release\NoDeletePrefix-qt5.dll
  build-qt6\Release\NoDeletePrefix-qt6.dll
  dist\NoDeletePrefix-1.1.0\... (unless -NoDist is passed)

Qt 6 is deliberately built against Qt 6.5.0 so the resulting DLL also loads in
MO2 2.5.2, which ships Qt 6.7.1. The optional Qt 6.7 install is used only to
build a cross-runtime test host that loads the Qt 6.5-built plugin under Qt 6.7.
#>
[CmdletBinding()]
param(
  [string]$Qt5Prefix = 'C:\Qt\5.15.2\msvc2019_64',
  [string]$Qt6Prefix = 'C:\Qt\6.5.0\msvc2019_64',
  [string]$Qt67Prefix = 'C:\Qt\6.7.1\msvc2019_64',
  [switch]$SkipTests,
  [switch]$NoDist
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

function Invoke-Checked {
  param(
    [Parameter(Mandatory = $true)][string]$Label,
    [Parameter(Mandatory = $true)][scriptblock]$Command
  )
  & $Command
  if ($LASTEXITCODE -ne 0) {
    throw "$Label failed with exit code $LASTEXITCODE"
  }
}

Push-Location -LiteralPath $root
try {
  Write-Host '== Configure Qt 5 / MO2 2.4.4 build =='
  Invoke-Checked 'configure qt5' {
    cmake -S . -B build-qt5 -DBUILD_QT6=OFF "-DCMAKE_PREFIX_PATH=$Qt5Prefix"
  }

  Write-Host '== Build Qt 5 plugin and tests =='
  Invoke-Checked 'build qt5' {
    cmake --build build-qt5 --config Release --parallel
  }

  Write-Host '== Configure Qt 6 / MO2 2.5.0+ build =='
  Invoke-Checked 'configure qt6' {
    cmake -S . -B build-qt6 -DBUILD_QT6=ON "-DCMAKE_PREFIX_PATH=$Qt6Prefix"
  }

  Write-Host '== Build Qt 6 plugin and tests =='
  Invoke-Checked 'build qt6' {
    cmake --build build-qt6 --config Release --parallel
  }

  $crossHostBuilt = $false
  if (Test-Path -LiteralPath (Join-Path $Qt67Prefix 'bin\Qt6Core.dll')) {
    Write-Host '== Build Qt 6.7 cross-runtime test host =='
    Invoke-Checked 'configure qt6.7 host' {
      cmake -S . -B build-qt6-host-67 -DBUILD_QT6=ON "-DCMAKE_PREFIX_PATH=$Qt67Prefix"
    }
    Invoke-Checked 'build qt6.7 host' {
      cmake --build build-qt6-host-67 --config Release --target nodelete_dialog_host --parallel
    }
    $crossHostBuilt = $true
  } else {
    Write-Warning "Qt 6.7 not found at $Qt67Prefix; skipping the cross-runtime host test."
  }

  if (-not $SkipTests) {
    $testArgs = @{
      Qt5Prefix  = $Qt5Prefix
      Qt6Prefix  = $Qt6Prefix
      Qt67Prefix = $Qt67Prefix
    }
    if (-not $crossHostBuilt) {
      $testArgs.SkipCrossRuntime = $true
    }
    & (Join-Path $PSScriptRoot 'test-all.ps1') @testArgs
    if ($LASTEXITCODE -ne 0) {
      throw "Automated tests failed with exit code $LASTEXITCODE"
    }
  }

  if (-not $NoDist) {
    Write-Host '== Stage release packages =='
    $dist = Join-Path $root 'dist\NoDeletePrefix-1.1.0'
    $qt5Dir = Join-Path $dist 'qt5'
    $qt6Dir = Join-Path $dist 'qt6'
    New-Item -ItemType Directory -Force -Path $qt5Dir, $qt6Dir | Out-Null

    $qt5Dll = Join-Path $root 'build-qt5\Release\NoDeletePrefix-qt5.dll'
    $qt6Dll = Join-Path $root 'build-qt6\Release\NoDeletePrefix-qt6.dll'
    Copy-Item -LiteralPath $qt5Dll -Destination (Join-Path $qt5Dir 'NoDeletePrefix-qt5.dll') -Force
    Copy-Item -LiteralPath $qt6Dll -Destination (Join-Path $qt6Dir 'NoDeletePrefix-qt6.dll') -Force

    $docs = @('README.md', 'LICENSE')
    foreach ($doc in $docs) {
      $source = Join-Path $root $doc
      if (Test-Path -LiteralPath $source) {
        Copy-Item -LiteralPath $source -Destination (Join-Path $dist $doc) -Force
      }
    }

    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $stage = Join-Path $root 'build-package-stage'
    foreach ($variant in @('qt5', 'qt6')) {
      if (Test-Path -LiteralPath $stage) {
        Remove-Item -LiteralPath $stage -Recurse -Force
      }
      New-Item -ItemType Directory -Force -Path $stage | Out-Null
      Copy-Item -LiteralPath (Join-Path $dist "$variant\NoDeletePrefix-$variant.dll") `
        -Destination (Join-Path $stage "NoDeletePrefix-$variant.dll") -Force
      foreach ($doc in $docs) {
        $source = Join-Path $root $doc
        if (Test-Path -LiteralPath $source) {
          Copy-Item -LiteralPath $source -Destination (Join-Path $stage $doc) -Force
        }
      }
      $zipPath = Join-Path $dist "NoDeletePrefix-1.1.0-$variant.zip"
      if (Test-Path -LiteralPath $zipPath) {
        Remove-Item -LiteralPath $zipPath -Force
      }
      [IO.Compression.ZipFile]::CreateFromDirectory($stage, $zipPath)
    }
    if (Test-Path -LiteralPath $stage) {
      Remove-Item -LiteralPath $stage -Recurse -Force
    }

    Write-Host "Release staged in: $dist"
  }
} finally {
  Pop-Location
}
