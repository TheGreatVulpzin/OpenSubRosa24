# Shared checks for the data of the client package: the game folders and the DLL files that the
# client loads. They come from the original client folder (original\client), which is not in git.
. (Join-Path $PSScriptRoot 'server_data.ps1')

$script:ClientDlls = @('SDL2.dll', 'OpenAL32.dll', 'wrap_oal.dll', 'libspeex.dll', 'libspeexdsp.dll')
$script:ClientDirs = @('data', 'shader', 'sound', 'texture')

function Test-ClientDataEntry([string]$Name) {
    if ($Name -match '[\\:\x00-\x1f]' -or $Name -match '(^|/)\.\.?(/|$)') { return $false }
    if ($Name -cin $script:ClientDlls) { return $true }
    return $Name -cmatch '^(data|shader|sound|texture)/([A-Za-z0-9_.-]+/)*[A-Za-z0-9_.-]+\.(png|sbl|sbb|sbc|csm|wav|ogg|glvs|glfs|sfk)$'
}

# The files of the client data: [pscustomobject] with FullName, Relative and Length. Source is the client folder.
function Get-ClientDataFiles([string]$Source) {
    $root = Get-Item -LiteralPath $Source -Force
    if (-not $root.PSIsContainer) { throw 'The client data source must be a directory.' }
    Assert-PlainPath $root.FullName
    $files = @()
    foreach ($dll in $script:ClientDlls) {
        $path = Join-Path $root.FullName $dll
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Required DLL is missing: $dll" }
        Assert-PlainPath $path
        $files += [pscustomobject]@{ FullName = $path; Relative = $dll; Length = (Get-Item -LiteralPath $path).Length }
    }
    foreach ($dir in $script:ClientDirs) {
        $path = Join-Path $root.FullName $dir
        if (-not (Test-Path -LiteralPath $path -PathType Container)) { throw "Required folder is missing: $dir" }
        foreach ($item in Get-ChildItem -LiteralPath $path -Force -Recurse -File) {
            Assert-PlainPath $item.FullName
            $relative = $item.FullName.Substring($root.FullName.TrimEnd('\', '/').Length + 1).Replace('\', '/')
            if ($item.Name -ieq 'config.txt' -or $relative -match '(^|/)user(/|$)' -or -not (Test-ClientDataEntry $relative)) {
                throw "Unexpected client data file: $relative"
            }
            $files += [pscustomobject]@{ FullName = $item.FullName; Relative = $relative; Length = $item.Length }
        }
    }
    foreach ($pattern in @('data/city.sbc', 'data/block/*.sbl', 'data/building/*.sbb', 'data/texture/*.png', 'sound/*.wav', 'shader/*.glvs')) {
        if (-not @($files | Where-Object Relative -CLike $pattern).Count) { throw "Required client data is missing: $pattern" }
    }
    return $files | Sort-Object Relative
}
