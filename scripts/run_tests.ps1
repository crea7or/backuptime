# Builds the GoogleTest suite and runs it. Extra arguments go to the test executable,
# for example: scripts/run_tests.ps1 -Configuration Release --gtest_filter=ActionSync*
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$TestArguments
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent

& (Join-Path $PSScriptRoot 'check_browse_configuration.ps1')

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'MSBuild was not found; install Visual Studio 2022 with the C++ MFC workload.' }

& $msbuild (Join-Path $repository 'tests\backup_tests.vcxproj') /t:Build "/p:Configuration=$Configuration" /p:Platform=x64 /m /v:m /nologo
if ($LASTEXITCODE -ne 0) { throw "Test build failed ($LASTEXITCODE)." }

& (Join-Path $repository "x64\$Configuration\backup_tests.exe") @TestArguments
exit $LASTEXITCODE
