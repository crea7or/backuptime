param([string]$CheckerPath = (Join-Path $PSScriptRoot 'check-resources.ps1'))
$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$fixturePath = Join-Path $repoPath ('build\tests\help-checker-' + [Guid]::NewGuid().ToString('N'))
if (Test-Path -LiteralPath $fixturePath) { throw 'Help fixture already exists.' }
[void][IO.Directory]::CreateDirectory((Join-Path $fixturePath 'HtmlHelp\html'))
[void][IO.Directory]::CreateDirectory((Join-Path $fixturePath 'HtmlHelp\html-ru'))
$cases = 0

function Reset-Fixture {
    [IO.File]::WriteAllText((Join-Path $fixturePath 'routes.cpp'), '"ms-its:backuptime.chm::/html/first.html" "ms-its:backuptime.chm::/html/second.html"')
    foreach ($language in @('html', 'html-ru')) {
        foreach ($page in @('first.html', 'second.html')) {
            [IO.File]::WriteAllText((Join-Path $fixturePath "HtmlHelp\$language\$page"), '<html>fixture</html>')
        }
        $project = if ($language -eq 'html') { 'BackUpTime.hhp' } else { 'BackUpTime-ru.hhp' }
        [IO.File]::WriteAllLines((Join-Path $fixturePath "HtmlHelp\$project"), @('[FILES]', "$language\first.html", "$language\second.html"))
    }
}

function Expect-Rejection([scriptblock]$Mutation, [string]$Expected) {
    Reset-Fixture
    & $Mutation
    $rejected = $false
    try { & $CheckerPath -RepositoryPath $fixturePath | Out-Null }
    catch {
        if ($_.Exception.Message -notlike $Expected) { throw }
        $rejected = $true
    }
    if (-not $rejected) { throw "Help checker accepted malformed fixture: $Expected" }
    $script:cases++
}

Reset-Fixture
$result = & $CheckerPath -RepositoryPath $fixturePath
if ($result -ne 'Validated 2 application help references in English and Russian.') { throw 'Help checker failed valid bilingual routes.' }
$cases++

# Remove the second route, so accepting only the first route cannot pass.
Expect-Rejection { Remove-Item -LiteralPath (Join-Path $fixturePath 'HtmlHelp\html\second.html') } '*Broken help reference*html\second.html'
Expect-Rejection { Remove-Item -LiteralPath (Join-Path $fixturePath 'HtmlHelp\html-ru\second.html') } '*Broken help reference*html-ru\second.html'
Expect-Rejection { [IO.File]::WriteAllText((Join-Path $fixturePath 'HtmlHelp\BackUpTime.hhp'), "[FILES]`nhtml\first.html") } '*absent from BackUpTime.hhp*html\second.html'
Expect-Rejection { [IO.File]::WriteAllText((Join-Path $fixturePath 'HtmlHelp\BackUpTime-ru.hhp'), "[FILES]`nhtml-ru\first.html") } '*absent from BackUpTime-ru.hhp*html-ru\second.html'
Expect-Rejection { [IO.File]::WriteAllText((Join-Path $fixturePath 'routes.cpp'), '// no routes') } '*No application help references found*'
Write-Output "Help checker: $cases positive/negative regression cases passed."
