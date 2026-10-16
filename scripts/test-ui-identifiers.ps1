$ErrorActionPreference = 'Stop'
$repoPath = Split-Path $PSScriptRoot -Parent
$fixturePath = Join-Path $repoPath ('build\tests\ui-identifiers-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($fixturePath)
$sourcePath = Join-Path $fixturePath 'fixture.cpp'
$checkerPath = Join-Path $PSScriptRoot 'check-ui-identifiers.ps1'
$cases = @('GetDlgItem(5900)', 'if (id == 5901)', 'menu.AppendMenu(MF_STRING, 1, title)',
    'menu.EnableMenuItem(2, MF_GRAYED)', 'SetTimer(0, 250, nullptr)',
    'button.Create(title, style, rectangle, &host, 123)')
foreach ($source in $cases) {
    [IO.File]::WriteAllText($sourcePath, $source)
    $rejected = $false
    try { & $checkerPath -RepositoryPath $fixturePath | Out-Null }
    catch { if ($_.Exception.Message -notlike 'Numeric UI identifier:*') { throw }; $rejected = $true }
    if (-not $rejected) { throw "Identifier audit accepted $source" }
}
[IO.File]::WriteAllText($sourcePath, 'GetDlgItem(IDC_SERVICE_OWNER_FILTER); SetTimer(IDT_MAIN_REFRESH, 250, nullptr); menu.AppendMenu(MF_STRING, ID_SERVICE_NEW_SCHEDULE, title); SetDlgItemInt(IDC_VALUE, 17);')
& $checkerPath -RepositoryPath $fixturePath | Out-Null
Write-Output 'UI identifier audit: 7 positive/negative cases passed.'
