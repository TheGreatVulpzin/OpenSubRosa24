# Makes client-data-0.24.zip and its .sha256 from the original client folder. Publish both in the
# GitHub release "client-data-0.24" (docs/release.md). The release workflow downloads them.
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$Source)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'client_data.ps1')
$files = @(Get-ClientDataFiles $Source)
$output = Join-Path $PSScriptRoot '..\..\build\package\data-release'
New-Item -ItemType Directory -Path $output -Force | Out-Null
Assert-PlainPath $output
$zip = [IO.Path]::GetFullPath((Join-Path $output 'client-data-0.24.zip'))
$checksum = "$zip.sha256"
foreach ($path in @($zip, $checksum)) {
    if (Test-Path -LiteralPath $path) {
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Expected an output file: $path" }
        Assert-PlainPath $path
        Remove-Item -LiteralPath $path
    }
}
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::Open($zip, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($file in $files) {
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $file.FullName,
            $file.Relative, [IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally { $archive.Dispose() }
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    if (Compare-Object @($files | ForEach-Object { $_.Relative }) @($archive.Entries | ForEach-Object { $_.FullName })) {
        throw 'The client data zip contains unexpected entries.'
    }
} finally { $archive.Dispose() }
$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText($checksum, "$hash  client-data-0.24.zip`n", [Text.Encoding]::ASCII)
Write-Host "Client data: $($files.Count) files, $(($files | Measure-Object Length -Sum).Sum) bytes"
Write-Host "Zip: $zip ($((Get-Item -LiteralPath $zip).Length) bytes)"
Write-Host "SHA256: $hash"
[pscustomobject]@{ Zip = $zip; Checksum = $checksum }
