[CmdletBinding()]
param(
  [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
  [string]$Configuration = "Release",

  [switch]$Clean,
  [switch]$SkipTests
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

function Invoke-NativeCommand {
  param(
    [Parameter(Mandatory)]
    [string]$FilePath,
    [Parameter(Mandatory)]
    [string[]]$ArgumentList
  )

  & $FilePath @ArgumentList
  if ($LASTEXITCODE -ne 0) {
    throw "'$FilePath' failed with exit code $LASTEXITCODE."
  }
}

$projectDir = $PSScriptRoot
$repoDir = [System.IO.Path]::GetFullPath((Join-Path $projectDir "..\.."))
$buildDir = Join-Path $projectDir "build"
$iplugDir = Join-Path $repoDir "IPlug\iPlug2"
$vstSdkDir = Join-Path $iplugDir "Dependencies\IPlug\VST3_SDK"
$vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"

if (-not (Test-Path -LiteralPath $vswhere)) {
  throw "Visual Studio Installer's vswhere.exe was not found."
}

$vsJson = & $vswhere `
  -latest `
  -products * `
  -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
  -format json
if ($LASTEXITCODE -ne 0 -or -not $vsJson) {
  throw "Visual Studio with the 'Desktop development with C++' workload was not found."
}

$vs = ($vsJson | ConvertFrom-Json)[0]
$vsMajor = [int]($vs.installationVersion.Split(".")[0])
$generator = switch ($vsMajor) {
  18 { "Visual Studio 18 2026"; break }
  17 { "Visual Studio 17 2022"; break }
  default { throw "Unsupported Visual Studio major version $vsMajor." }
}

$cmake = Join-Path $vs.installationPath "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
$ctest = Join-Path $vs.installationPath "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"
if (-not (Test-Path -LiteralPath $cmake)) {
  $cmake = (Get-Command cmake -ErrorAction Stop).Source
  $ctest = (Get-Command ctest -ErrorAction Stop).Source
}

Push-Location $repoDir
try {
  Write-Host "Initializing iPlug2 submodules..." -ForegroundColor Cyan
  Invoke-NativeCommand git @("submodule", "update", "--init", "--recursive")

  $vstSdkReady = Test-Path -LiteralPath (Join-Path $vstSdkDir "base\source\baseiids.cpp")
  if (-not $vstSdkReady) {
    Write-Host "Downloading the VST3 SDK..." -ForegroundColor Cyan
    $gitBash = Join-Path $env:ProgramFiles "Git\bin\bash.exe"
    if (-not (Test-Path -LiteralPath $gitBash)) {
      $gitBash = (Get-Command bash -ErrorAction Stop).Source
    }

    $sdkScriptDir = Split-Path $vstSdkDir -Parent
    $bashDir = $sdkScriptDir.Replace("\", "/").Replace("'", "'\''")
    Invoke-NativeCommand $gitBash @("-lc", "cd '$bashDir' && ./download-vst3-sdk.sh")
  }

  if ($Clean -and (Test-Path -LiteralPath $buildDir)) {
    Write-Host "Removing the existing build directory..." -ForegroundColor Cyan
    Remove-Item -LiteralPath $buildDir -Recurse -Force
  }

  $outputDir = Join-Path $buildDir "out"
  if (Test-Path -LiteralPath $outputDir) {
    Write-Host "Removing prior Rebow VST3 builds when possible..." -ForegroundColor Cyan
    Get-ChildItem -LiteralPath $outputDir -Directory -Filter "Rebow-*.vst3" -ErrorAction SilentlyContinue |
      ForEach-Object {
        $bundle = $_
        try {
          Remove-Item -LiteralPath $bundle.FullName -Recurse -Force -ErrorAction Stop
          Write-Host "Deleted previous build: $($bundle.Name)" -ForegroundColor Yellow
        }
        catch {
          Write-Host "Could not delete previous build: $($bundle.Name) (may be locked by the DAW)" -ForegroundColor DarkYellow
        }
      }
  }

  Write-Host "Configuring Rebow with $generator..." -ForegroundColor Cyan
  Invoke-NativeCommand $cmake @(
    "-S", $projectDir,
    "-B", $buildDir,
    "-G", $generator,
    "-A", "x64"
  )

  Write-Host "Building Rebow VST3 ($Configuration)..." -ForegroundColor Cyan
  $targets = @("Rebow-vst3")
  if (-not $SkipTests) {
    $targets += "RebowEngineTests"
  }
  $buildArgs = @(
    "--build", $buildDir,
    "--config", $Configuration,
    "--target"
  ) + $targets
  Invoke-NativeCommand $cmake $buildArgs

  if (-not $SkipTests) {
    Write-Host "Running Rebow tests..." -ForegroundColor Cyan
    Invoke-NativeCommand $ctest @(
      "--test-dir", $buildDir,
      "-C", $Configuration,
      "--output-on-failure"
    )
  }

  $latest = Get-ChildItem -LiteralPath $outputDir -Directory -Filter "Rebow-*.vst3" |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1

  if (-not $latest) {
    throw "The build completed, but no versioned VST3 bundle was found."
  }

  Write-Host ""
  Write-Host "Build complete: $($latest.FullName)" -ForegroundColor Green
  Write-Host "REAPER VST scan path: $outputDir" -ForegroundColor Green
}
finally {
  Pop-Location
}
