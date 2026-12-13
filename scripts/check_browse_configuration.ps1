param(
    [string]$ProjectPath = (Join-Path (Split-Path $PSScriptRoot -Parent) 'BackUp.vcxproj')
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'MSBuild was not found.' }

foreach ($configuration in @('Debug', 'Release')) {
    $output = & $msbuild $ProjectPath /nologo /v:quiet "/p:Configuration=$configuration" /p:Platform=x64 /p:PlatformToolset=v143 /getItem:ClCompile
    if ($LASTEXITCODE -ne 0) { throw "Cannot evaluate $configuration compiler settings." }
    $items = @((($output -join "`n") | ConvertFrom-Json).Items.ClCompile)
    if ($items.Count -eq 0) { throw "No $configuration compiler inputs were evaluated." }
    foreach ($item in $items) {
        if ($item.BrowseInformation -ne 'false') {
            throw "Legacy browse information enabled for $configuration input $($item.Identity)."
        }
        $options = $item.PSObject.Properties['AdditionalOptions']
        if ($options -and $options.Value -match '(?i)(?:^|\s)[/-]FR') {
            throw "Explicit browse compiler flag for $configuration input $($item.Identity)."
        }
    }
    Write-Output "$configuration x64: browse output disabled for all $($items.Count) compiler inputs."
}
