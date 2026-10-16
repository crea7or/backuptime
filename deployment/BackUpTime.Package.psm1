Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not ('BackUpTime.Deployment.PathPins' -as [type])) {
    Add-Type -Path @((Join-Path $PSScriptRoot 'ProtectedIo.cs'), (Join-Path $PSScriptRoot 'ServiceRegistration.cs'))
}

function Get-BackUpTimeHash([byte[]]$Bytes) {
    $hash = [Security.Cryptography.SHA256]::Create()
    try { ([BitConverter]::ToString($hash.ComputeHash($Bytes))).Replace('-', '').ToLowerInvariant() }
    finally { $hash.Dispose() }
}

function Assert-BackUpTimePe([byte[]]$Bytes) {
    if ($Bytes.Length -lt 256 -or [BitConverter]::ToUInt16($Bytes, 0) -ne 0x5a4d) { throw 'Missing PE header.' }
    $offset = [BitConverter]::ToInt32($Bytes, 0x3c)
    if ($offset -lt 64 -or $offset -gt $Bytes.Length - 96 -or [BitConverter]::ToUInt32($Bytes, $offset) -ne 0x4550 -or
        [BitConverter]::ToUInt16($Bytes, $offset + 4) -ne 0x8664 -or [BitConverter]::ToUInt16($Bytes, $offset + 24) -ne 0x20b) {
        throw 'Only AMD64 PE32+ components are accepted.'
    }
    $major = [BitConverter]::ToUInt16($Bytes, $offset + 72)
    if ($major -lt 6 -or $major -gt 10) { throw 'Invalid component Windows baseline.' }
}

function Read-BackUpTimePackage([string]$Directory) {
    $directoryPath = [BackUpTime.Deployment.PathPins]::Ordinary($Directory)
    $pins = New-Object BackUpTime.Deployment.PathPins
    try {
        $pins.Directory($directoryPath)
        $raw = [BackUpTime.Deployment.PathPins]::Read((Join-Path $directoryPath 'package.json'), 65536)
        $manifest = [Text.Encoding]::UTF8.GetString($raw) | ConvertFrom-Json
        if (@($manifest.PSObject.Properties).Count -ne 5 -or $manifest.schema_version -ne 1 -or $manifest.protocol_version -ne 1 -or
            $manifest.build -notmatch '^\d+\.\d+\.\d+\.1$' -or $manifest.archive -notin @('included', 'excluded')) { throw 'Package schema/version.' }
        $required = @('BackUp.exe', 'BackUp.Service.exe', 'BackUp.Worker.exe', 'BackUp.Session.exe', 'BackUp.Migrate.exe',
            'Languages\English.language', 'Languages\Russian.language', 'deployment\install.ps1',
            'deployment\BackUpTime.Deployment.psm1', 'deployment\BackUpTime.Native.psm1', 'deployment\BackUpTime.Package.psm1',
            'deployment\ProtectedIo.cs', 'deployment\ServiceRegistration.cs')
        if ($manifest.archive -eq 'included') { $required += '7z.dll' }
        $files = @($manifest.files)
        if ($files.Count -ne $required.Count) { throw 'Package membership.' }
        $records = @{}
        $total = 0L
        foreach ($file in $files) {
            if (@($file.PSObject.Properties).Count -ne 3 -or $file.name -cnotin $required -or $records.ContainsKey($file.name) -or
                $file.sha256 -cnotmatch '^[0-9a-f]{64}$' -or $file.size -le 0 -or $file.size -gt 268435456) { throw 'Package file record.' }
            $path = Join-Path $directoryPath $file.name
            $filePin = New-Object BackUpTime.Deployment.PathPins
            try {
                $filePin.File($path)
                $bytes = [BackUpTime.Deployment.PathPins]::Read($path, 268435456)
                $total += $bytes.Length
                if ($total -gt 536870912 -or $bytes.Length -ne $file.size -or (Get-BackUpTimeHash $bytes) -cne $file.sha256) { throw 'Package hash/length.' }
                if ($file.name -like '*.exe' -or $file.name -eq '7z.dll') { Assert-BackUpTimePe $bytes }
                if ($file.name -like '*.exe') {
                    $offset = [BitConverter]::ToInt32($bytes, 0x3c)
                    if ([BitConverter]::ToUInt16($bytes, $offset + 72) -ne 10 -or [BitConverter]::ToUInt16($bytes, $offset + 74) -ne 0) { throw 'Application subsystem must be Windows 10.00.' }
                    $version = [Diagnostics.FileVersionInfo]::GetVersionInfo($path)
                    $actual = '{0}.{1}.{2}.{3}' -f $version.FileMajorPart, $version.FileMinorPart, $version.FileBuildPart, $version.FilePrivatePart
                    if ($actual -cne $manifest.build) { throw 'Incompatible component build.' }
                }
                $records[$file.name] = $bytes
            } finally { $filePin.Dispose() }
        }
        [pscustomobject]@{ Build = [string]$manifest.build; Hash = Get-BackUpTimeHash $raw; Files = $records; Archive = $manifest.archive; Manifest = $raw }
    } finally { $pins.Dispose() }
}

Export-ModuleMember -Function Get-BackUpTimeHash, Assert-BackUpTimePe, Read-BackUpTimePackage
