param(
    [string]$PlatformToolset = 'v143',
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [switch]$ActionsOnly,
    [switch]$EventsOnly,
    [switch]$SchedulingOnly
)
$ErrorActionPreference = 'Stop'
if (($ActionsOnly -and $EventsOnly) -or ($SchedulingOnly -and ($ActionsOnly -or $EventsOnly))) {
    throw 'Choose only one of -ActionsOnly, -EventsOnly or -SchedulingOnly.'
}
$repoPath = Split-Path $PSScriptRoot -Parent
& (Join-Path $PSScriptRoot 'build.ps1') -Configuration $Configuration -PlatformToolset $PlatformToolset
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
[xml]$project = Get-Content -Raw (Join-Path $repoPath 'BackUp.vcxproj')
$namespaceManager = New-Object Xml.XmlNamespaceManager($project.NameTable)
$namespaceManager.AddNamespace('m', 'http://schemas.microsoft.com/developer/msbuild/2003')
$objectItems = foreach ($source in $project.SelectNodes('//m:ClCompile[@Include]', $namespaceManager)) {
    $objectName = [IO.Path]::GetFileNameWithoutExtension($source.Include)
    if ($objectName -eq 'BackUp') { continue }
    $objectPath = Join-Path $repoPath "build\obj\x64\$Configuration\$objectName.obj"
    if (-not (Test-Path -LiteralPath $objectPath)) { throw "Application object missing: $objectPath" }
    '<Link Include="' + [Security.SecurityElement]::Escape($objectPath) + '" />'
}
$props = '<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003"><ItemGroup>' + ($objectItems -join "`n") + '</ItemGroup></Project>'
[IO.File]::WriteAllText((Join-Path $repoPath "build\test-objects-$Configuration.props"), $props)
$vswherePath = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuildPath = & $vswherePath -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
& $msbuildPath (Join-Path $repoPath 'tests\regression.vcxproj') /m /nologo /verbosity:minimal "/p:Configuration=$Configuration" /p:Platform=x64 "/p:PlatformToolset=$PlatformToolset"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Push-Location (Join-Path $repoPath "build\x64\$Configuration")
try {
    $testArguments = @()
    if ($ActionsOnly) { $testArguments += '--actions' }
    if ($EventsOnly) { $testArguments += '--events' }
    if ($SchedulingOnly) { $testArguments += '--scheduling' }
    & (Join-Path $repoPath "build\tests\$Configuration\regression.exe") @testArguments
    $testResult = $LASTEXITCODE
} finally { Pop-Location }
exit $testResult
