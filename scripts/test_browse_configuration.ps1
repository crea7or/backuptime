Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$repository = Split-Path $PSScriptRoot -Parent
$checker = Join-Path $PSScriptRoot 'check_browse_configuration.ps1'
$fixture = Join-Path $repository ('build\browse-policy-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($fixture)
$path = Join-Path $fixture 'BackUp.vcxproj'

foreach ($scenario in @('Debug', 'Release', 'PerFile', 'ExplicitFlag')) {
    [xml]$project = Get-Content -Raw (Join-Path $repository 'BackUp.vcxproj')
    $namespace = New-Object Xml.XmlNamespaceManager($project.NameTable)
    $namespace.AddNamespace('m', $project.DocumentElement.NamespaceURI)
    if ($scenario -in @('Debug', 'Release')) {
        $setting = $project.SelectSingleNode("//m:ItemDefinitionGroup[contains(@Condition,'$scenario')]/m:ClCompile/m:BrowseInformation", $namespace)
        $setting.InnerText = 'true'
    } else {
        $group = $project.CreateElement('ItemGroup', $project.DocumentElement.NamespaceURI)
        $compile = $project.CreateElement('ClCompile', $project.DocumentElement.NamespaceURI)
        $compile.SetAttribute('Update', 'schedule_runner.cpp')
        $settingName = if ($scenario -eq 'PerFile') { 'BrowseInformation' } else { 'AdditionalOptions' }
        $setting = $project.CreateElement($settingName, $project.DocumentElement.NamespaceURI)
        $setting.InnerText = if ($scenario -eq 'PerFile') { 'true' } else { '/FR' }
        [void]$compile.AppendChild($setting)
        [void]$group.AppendChild($compile)
        [void]$project.DocumentElement.AppendChild($group)
    }
    $project.Save($path)
    $rejected = $false
    try { & $checker -ProjectPath $path | Out-Null }
    catch {
        if ($_.Exception.Message -notmatch 'Legacy browse information enabled|Explicit browse compiler flag') { throw }
        $rejected = $true
    }
    if (-not $rejected) { throw "Browse policy regression accepted: $scenario" }
}
Write-Output 'All four browse-policy regression fixtures rejected as expected.'
