# Rules of the client data and the client package: which entries are allowed, which are refused.
# Needs no game file: it makes a small fake client folder in a temporary directory.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
. (Join-Path $repo 'tools\release\client_data.ps1')

function Assert([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw "FAIL: $Message" }
    Write-Host "PASS: $Message"
}
function Assert-Throws([scriptblock]$Block, [string]$Message) {
    $threw = $false
    try { & $Block | Out-Null } catch { $threw = $true }
    Assert $threw $Message
}

foreach ($ok in 'data/city.sbc', 'data/block/a.sbl', 'data/texture/x.png', 'shader/sector.glvs', 'sound/shot.wav', 'SDL2.dll', 'OpenAL32.dll') {
    Assert (Test-ClientDataEntry $ok) "allows $ok"
}
foreach ($bad in 'config.txt', 'data/config.txt', 'subrosa.exe', 'wsock32.dll', 'Steam.dll', 'data/../x.png', 'data\a.png', 'user/a.png', 'data/a.exe', 'other/a.png') {
    Assert (-not (Test-ClientDataEntry $bad)) "refuses $bad"
}

$root = Join-Path ([IO.Path]::GetTempPath()) ('osr-client-test-' + [Guid]::NewGuid().ToString('N'))
try {
    foreach ($dir in 'data\block', 'data\building', 'data\texture', 'shader', 'sound', 'texture') {
        New-Item -ItemType Directory -Path (Join-Path $root $dir) -Force | Out-Null
    }
    foreach ($file in 'data\city.sbc', 'data\block\a.sbl', 'data\building\a.sbb', 'data\texture\a.png', 'shader\a.glvs', 'sound\a.wav',
                      'SDL2.dll', 'OpenAL32.dll', 'wrap_oal.dll', 'libspeex.dll', 'libspeexdsp.dll') {
        [IO.File]::WriteAllText((Join-Path $root $file), 'x')
    }
    $files = @(Get-ClientDataFiles $root)
    Assert ($files.Count -eq 11) 'reads the 11 files of a fake client folder'
    [IO.File]::WriteAllText((Join-Path $root 'data\config.txt'), 'password=secret')
    Assert-Throws { Get-ClientDataFiles $root } 'refuses a config.txt in data'
    Remove-Item (Join-Path $root 'data\config.txt')
    [IO.File]::WriteAllText((Join-Path $root 'sound\a.exe'), 'x')
    Assert-Throws { Get-ClientDataFiles $root } 'refuses an executable in sound'
    Remove-Item (Join-Path $root 'sound\a.exe')
    Remove-Item (Join-Path $root 'libspeex.dll')
    Assert-Throws { Get-ClientDataFiles $root } 'refuses a missing DLL'
} finally {
    if (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force }
}
Write-Host 'ALL CLIENT PACKAGE CHECKS PASSED'
