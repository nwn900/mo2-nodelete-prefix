#requires -Version 5.1
<#
.SYNOPSIS
Runs the unit tests and the QPluginLoader dialog-host tests for the builds
created by build-all.ps1.

.DESCRIPTION
Runs headless with QT_QPA_PLATFORM=offscreen:
  1. Qt 5 build: pure prefix tests and the real Qt 5 plugin DLL in the host.
  2. Qt 6.5 build: pure prefix tests and the real Qt 6 plugin DLL in the host.
  3. Qt 6.7 host loading the Qt 6.5-built plugin (cross-runtime compatibility).
#>
[CmdletBinding()]
param(
  [string]$Qt5Prefix = 'C:\Qt\5.15.2\msvc2019_64',
  [string]$Qt6Prefix = 'C:\Qt\6.5.0\msvc2019_64',
  [string]$Qt67Prefix = 'C:\Qt\6.7.1\msvc2019_64',
  [switch]$SkipCrossRuntime
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

function Invoke-WithQt {
  param(
    [Parameter(Mandatory = $true)][string]$QtPrefix,
    [Parameter(Mandatory = $true)][string]$Executable,
    [string[]]$Arguments = @(),
    [Parameter(Mandatory = $true)][string]$Label
  )
  if (-not (Test-Path -LiteralPath $Executable)) {
    throw "Missing test executable for ${Label}: $Executable. Run scripts\build-all.ps1 first."
  }

  $oldPath = $env:PATH
  $oldPlatform = $env:QT_QPA_PLATFORM
  $oldPluginPath = $env:QT_PLUGIN_PATH
  try {
    $env:PATH = "$QtPrefix\bin;$oldPath"
    $env:QT_QPA_PLATFORM = 'offscreen'
    $env:QT_PLUGIN_PATH = "$QtPrefix\plugins"
    Write-Host "== $Label =="
    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) {
      throw "$Label failed with exit code $LASTEXITCODE"
    }
  } finally {
    $env:PATH = $oldPath
    $env:QT_QPA_PLATFORM = $oldPlatform
    $env:QT_PLUGIN_PATH = $oldPluginPath
  }
}

Push-Location -LiteralPath $root
try {
  $qt5Dir = Join-Path $root 'build-qt5\Release'
  $qt6Dir = Join-Path $root 'build-qt6\Release'

  Invoke-WithQt -QtPrefix $Qt5Prefix `
    -Executable (Join-Path $qt5Dir 'nodelete_prefix_tests.exe') `
    -Label 'Qt 5 prefix unit tests'
  Invoke-WithQt -QtPrefix $Qt5Prefix `
    -Executable (Join-Path $qt5Dir 'nodelete_dialog_host.exe') `
    -Arguments @((Join-Path $qt5Dir 'NoDeletePrefix-qt5.dll')) `
    -Label 'Qt 5 plugin host test'

  Invoke-WithQt -QtPrefix $Qt6Prefix `
    -Executable (Join-Path $qt6Dir 'nodelete_prefix_tests.exe') `
    -Label 'Qt 6.5 prefix unit tests'
  Invoke-WithQt -QtPrefix $Qt6Prefix `
    -Executable (Join-Path $qt6Dir 'nodelete_dialog_host.exe') `
    -Arguments @((Join-Path $qt6Dir 'NoDeletePrefix-qt6.dll')) `
    -Label 'Qt 6.5 plugin host test'

  if (-not $SkipCrossRuntime) {
    $crossHost = Join-Path $root 'build-qt6-host-67\Release\nodelete_dialog_host.exe'
    if (Test-Path -LiteralPath $crossHost) {
      Invoke-WithQt -QtPrefix $Qt67Prefix `
        -Executable $crossHost `
        -Arguments @((Join-Path $qt6Dir 'NoDeletePrefix-qt6.dll')) `
        -Label 'Qt 6.7 host loading the Qt 6.5-built plugin'
    } else {
      Write-Warning "Cross-runtime host not built; skipping: $crossHost"
    }
  }
} finally {
  Pop-Location
}
