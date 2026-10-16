param(
    [string]$PlatformToolset = 'v143',
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
    [switch]$ActionsOnly,
    [switch]$EventsOnly,
    [switch]$SchedulingOnly,
    [switch]$FoldersOnly,
    [switch]$ServicesOnly,
    [switch]$EditorsOnly,
    [switch]$ApplicationOnly,
    [switch]$ServiceBoundariesOnly,
    [switch]$DomainOnly,
    [switch]$EngineOnly,
    [switch]$CoordinatorOnly,
    [switch]$IpcOnly,
    [switch]$ClientOnly,
    [switch]$HostOnly
)
$ErrorActionPreference = 'Stop'
$focusedSuites = @()
if ($ActionsOnly) { $focusedSuites += '--actions' }
if ($EventsOnly) { $focusedSuites += '--events' }
if ($SchedulingOnly) { $focusedSuites += '--scheduling' }
if ($FoldersOnly) { $focusedSuites += '--folders' }
if ($ServicesOnly) { $focusedSuites += '--services' }
if ($EditorsOnly) { $focusedSuites += '--editors' }
if ($ApplicationOnly) { $focusedSuites += '--application' }
if ($ServiceBoundariesOnly) { $focusedSuites += '--service-boundaries' }
if ($DomainOnly) { $focusedSuites += '--domain' }
if ($EngineOnly) { $focusedSuites += '--engine' }
if ($CoordinatorOnly) { $focusedSuites += '--coordinator' }
if ($IpcOnly) { $focusedSuites += '--ipc' }
if ($HostOnly) { $focusedSuites += '--host' }
if ($ClientOnly) { $focusedSuites += '--client' }
if ($focusedSuites.Count -gt 1) {
    throw 'Choose only one focused-only switch.'
}
$repoPath = Split-Path $PSScriptRoot -Parent
& (Join-Path $PSScriptRoot 'test-ui-identifiers.ps1')
& (Join-Path $PSScriptRoot 'check-ui-identifiers.ps1')
& (Join-Path $PSScriptRoot 'test-language-identifiers.ps1')
& (Join-Path $PSScriptRoot 'test-resources.ps1')
& (Join-Path $PSScriptRoot 'check-resources.ps1')
& (Join-Path $PSScriptRoot 'build.ps1') -Configuration $Configuration -PlatformToolset $PlatformToolset
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& (Join-Path $PSScriptRoot 'test-migration-cli.ps1') -Configuration $Configuration
& (Join-Path $PSScriptRoot 'test-deployment.ps1') -Configuration $Configuration
& (Join-Path $PSScriptRoot 'test-release-qualification.ps1')
if ($HostOnly -or $focusedSuites.Count -eq 0) {
    & (Join-Path $PSScriptRoot 'test-host.ps1') -Configuration $Configuration -SkipBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if ($HostOnly) { exit 0 }
if ($IpcOnly -or $focusedSuites.Count -eq 0) {
    & (Join-Path $PSScriptRoot 'test-ipc.ps1') -Configuration $Configuration -SkipBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if ($IpcOnly) { exit 0 }
if ($CoordinatorOnly -or $focusedSuites.Count -eq 0) {
    & (Join-Path $PSScriptRoot 'test-coordinator.ps1') -Configuration $Configuration -SkipBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if ($CoordinatorOnly) { exit 0 }
if ($EngineOnly -or $focusedSuites.Count -eq 0) {
    & (Join-Path $PSScriptRoot 'test-engine.ps1') -Configuration $Configuration -SkipBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if ($EngineOnly) { exit 0 }
if ($DomainOnly -or $focusedSuites.Count -eq 0) {
    & (Join-Path $PSScriptRoot 'test-domain.ps1') -Configuration $Configuration -SkipBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
if ($DomainOnly) { exit 0 }
if ($ServiceBoundariesOnly -or $focusedSuites.Count -eq 0) {
    & (Join-Path $PSScriptRoot 'test-service-boundaries.ps1') -Configuration $Configuration -SkipBuild
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & (Join-Path $PSScriptRoot 'test-service-qualification.ps1') -Configuration $Configuration
}
if ($ServiceBoundariesOnly) { exit 0 }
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
    & (Join-Path $repoPath "build\tests\$Configuration\regression.exe") @focusedSuites
    $testResult = $LASTEXITCODE
} finally { Pop-Location }
exit $testResult
