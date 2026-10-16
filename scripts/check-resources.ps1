param([string]$RepositoryPath = (Split-Path $PSScriptRoot -Parent))
$ErrorActionPreference = 'Stop'
$repoPath = $RepositoryPath
$count = 0
foreach ($source in Get-ChildItem -LiteralPath $repoPath -Filter '*.cpp' -File) {
    $content = [IO.File]::ReadAllText($source.FullName)
    foreach ($reference in [regex]::Matches($content, 'ms-its:backuptime\.chm::/html/([^"]+)')) {
        $page = $reference.Groups[1].Value
        foreach ($language in @('html', 'html-ru')) {
            $relative = "HtmlHelp\$language\$page"
            if (-not (Test-Path -LiteralPath (Join-Path $repoPath $relative) -PathType Leaf)) {
                throw "Broken help reference in $($source.Name): $relative"
            }
            $projectName = if ($language -eq 'html') { 'BackUpTime.hhp' } else { 'BackUpTime-ru.hhp' }
            $manifest = Get-Content -LiteralPath (Join-Path $repoPath "HtmlHelp\$projectName")
            if ($manifest -notcontains "$language\$page") {
                throw "Help page absent from $projectName`: $language\$page"
            }
        }
        $count++
    }
}
if ($count -eq 0) { throw 'No application help references found.' }
Write-Output "Validated $count application help references in English and Russian."
