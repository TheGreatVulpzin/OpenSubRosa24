# Makes OpenSubRosa-client-<version>.zip: the native client, the game data and the DLL files that it loads.
# The data comes from the zip of the "client-data-0.24" release (tools\release\make_client_data_zip.ps1).
[CmdletBinding()]
param([string]$Version, [Parameter(Mandatory = $true)][string]$DataZip, [Parameter(Mandatory = $true)][string]$DataChecksum)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
. (Join-Path $PSScriptRoot 'client_data.ps1')

function Read-Git([string[]]$Arguments) {
    $value = & git -C $repo @Arguments
    if ($LASTEXITCODE -ne 0) { throw 'Cannot read Git metadata.' }
    return ($value -join "`n").Trim()
}

if (-not $Version) {
    if ($env:GITHUB_REF_TYPE -eq 'tag') { $Version = $env:GITHUB_REF_NAME }
    else { $Version = Read-Git -Arguments @('describe', '--tags', '--exact-match', 'HEAD') }
}
if ($Version -notmatch '^v?\d+\.\d+\.\d+(?:-[0-9A-Za-z]+(?:[.-][0-9A-Za-z]+)*)?$') {
    throw 'Use a version such as v0.1.0 or v0.1.0-rc1.'
}
if (-not $Version.StartsWith('v')) { $Version = 'v' + $Version }
$commit = Read-Git -Arguments @('rev-parse', '--short=12', 'HEAD')
$date = [DateTime]::UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ')
$name = "OpenSubRosa-client-$Version"
$output = Join-Path $repo 'build\package'
$package = Join-Path $output $name
$zip = Join-Path $output "$name.zip"
$checksum = "$zip.sha256"
$exeSource = Join-Path $repo 'build\hook\opensubrosa_client_native.exe'
$readmeSource = Join-Path $repo 'tools\release\LEIA-ME-client.txt'
foreach ($path in @($exeSource, $readmeSource)) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Build or source file is missing: $path" }
    Assert-PlainPath $path
}

# The data zip: the checksum first, then the entries.
$line = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $DataChecksum)).Trim()
if ($line -cnotmatch '^([0-9a-fA-F]{64})  client-data-0\.24\.zip$') { throw 'Invalid SHA-256 file for client-data-0.24.zip.' }
if ((Get-FileHash -LiteralPath $DataZip -Algorithm SHA256).Hash -ine $Matches[1]) { throw 'SHA-256 mismatch for client-data-0.24.zip.' }
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $DataZip))
try {
    $seen = @{}
    foreach ($entry in $archive.Entries) {
        if (-not (Test-ClientDataEntry $entry.FullName) -or $seen.ContainsKey($entry.FullName)) {
            throw "Forbidden client data zip entry: $($entry.FullName)"
        }
        $seen[$entry.FullName] = $true
    }
} finally { $archive.Dispose() }
$dataNames = @($seen.Keys | Sort-Object)

if (Test-Path -LiteralPath $package) { throw "The package folder exists: $package. Use a new version or remove it." }
New-Item -ItemType Directory -Path $output -Force | Out-Null
[IO.Compression.ZipFile]::ExtractToDirectory((Resolve-Path -LiteralPath $DataZip), $package)
Assert-PlainPath $package
Copy-Item -LiteralPath $exeSource -Destination (Join-Path $package 'opensubrosa_client.exe')
Copy-Item -LiteralPath $readmeSource -Destination (Join-Path $package 'LEIA-ME.txt')
[IO.File]::WriteAllText((Join-Path $package 'version.txt'), "$Version`ncommit $commit`nbuilt $date`n", [Text.UTF8Encoding]::new($false))
$allowed = @($dataNames) + @('opensubrosa_client.exe', 'LEIA-ME.txt', 'version.txt')

# The executable: an x86 PE file that is not a file of the original game.
$gameHashes = @(Get-Content -LiteralPath (Join-Path $repo 'original\MANIFEST.sha256') |
    ForEach-Object { if ($_ -match '^([0-9a-fA-F]{64})\s') { $Matches[1] } })
$exe = Join-Path $package 'opensubrosa_client.exe'
if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -in $gameHashes) { throw 'A game executable cannot enter the package.' }
$bytes = [IO.File]::ReadAllBytes($exe)
$offset = [BitConverter]::ToInt32($bytes, 0x3c)
if ($bytes[0] -ne 0x4d -or $bytes[1] -ne 0x5a -or [BitConverter]::ToUInt32($bytes, $offset) -ne 0x4550 -or
    [BitConverter]::ToUInt16($bytes, $offset + 4) -ne 0x14c) {
    throw 'Expected an x86 PE executable: opensubrosa_client.exe'
}

# Each DLL that the executable needs is a system DLL or is in the package.
$dumpbin = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
if ($dumpbin) {
    $needed = @(& $dumpbin.Source /nologo /dependents $exe | ForEach-Object { if ($_ -match '^\s+(\S+\.dll)\s*$') { $Matches[1] } })
    foreach ($dll in $needed) {
        $inPackage = Test-Path -LiteralPath (Join-Path $package $dll)
        $system = Test-Path -LiteralPath (Join-Path $env:WINDIR "System32\$dll")
        if (-not $inPackage -and -not $system) { throw "The client needs $dll, which the package does not have." }
    }
    Write-Host "DLLs checked: $($needed -join ', ')"
} else {
    Write-Warning 'dumpbin.exe not found: the DLL list of the executable was not checked.'
}

$actual = @(Get-ChildItem -LiteralPath $package -Force -Recurse -File | ForEach-Object {
    $_.FullName.Substring($package.Length + 1).Replace('\', '/') })
if (Compare-Object ($allowed | Sort-Object) ($actual | Sort-Object)) { throw 'The package files are not the expected files.' }

foreach ($path in @($zip, $checksum)) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path } }
$archive = [IO.Compression.ZipFile]::Open($zip, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($file in $allowed) {
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $package $file),
            "$name/$file", [IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally { $archive.Dispose() }
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText($checksum, "$hash  $name.zip`n", [Text.Encoding]::ASCII)
Write-Host "Package: $package"
Write-Host "SHA256: $hash"
[pscustomobject]@{ Version = $Version; Package = $package; Zip = $zip; Checksum = $checksum }
