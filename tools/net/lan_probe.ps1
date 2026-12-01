# Test which kinds of LAN packets pass between two computers (for example on Radmin VPN).
# Run it on both computers at the same time:
#
#   powershell -ExecutionPolicy Bypass -File lan_probe.ps1 -Seconds 30
#
# Each computer sends a small beacon by three ways, on every network adapter, and listens for the
# beacons of the other computer. The beacons hold only the computer name, the way and a number.
# The script does not touch the game and does not change any setting. Windows Firewall may ask
# if this program can use the network: allow it for the private network, or no packet arrives.
param(
    [int]$Seconds = 30,
    [int]$Port = 27588,
    [string]$Group = '239.255.43.21'
)

$ErrorActionPreference = 'Stop'
$me = $env:COMPUTERNAME
$groupIp = [System.Net.IPAddress]::Parse($Group)
$socketLevel = [System.Net.Sockets.SocketOptionLevel]::Socket
$ipLevel = [System.Net.Sockets.SocketOptionLevel]::IP

function Get-Adapters {
    $list = @()
    foreach ($nic in [System.Net.NetworkInformation.NetworkInterface]::GetAllNetworkInterfaces()) {
        if ($nic.OperationalStatus -ne 'Up' -or $nic.NetworkInterfaceType -eq 'Loopback') { continue }
        foreach ($ua in $nic.GetIPProperties().UnicastAddresses) {
            if ($ua.Address.AddressFamily -ne 'InterNetwork' -or $ua.Address.ToString().StartsWith('169.254.')) { continue }
            $a = $ua.Address.GetAddressBytes()
            $m = $ua.IPv4Mask.GetAddressBytes()
            $b = New-Object byte[] 4
            for ($i = 0; $i -lt 4; $i++) { $b[$i] = $a[$i] -bor ($m[$i] -bxor 255) }
            $list += [pscustomobject]@{ Name = $nic.Description; Ip = $ua.Address; Broadcast = [System.Net.IPAddress]::new($b) }
        }
    }
    return $list
}

$adapters = Get-Adapters
Write-Output "This computer: $me"
foreach ($ad in $adapters) { Write-Output ("  adapter {0} | {1} | broadcast {2}" -f $ad.Name, $ad.Ip, $ad.Broadcast) }

# The listening socket: all adapters, shared port, member of the multicast group on each adapter.
$listen = New-Object System.Net.Sockets.Socket([System.Net.Sockets.AddressFamily]::InterNetwork, [System.Net.Sockets.SocketType]::Dgram, [System.Net.Sockets.ProtocolType]::Udp)
$listen.SetSocketOption($socketLevel, [System.Net.Sockets.SocketOptionName]::ReuseAddress, 1)
$listen.Bind((New-Object System.Net.IPEndPoint([System.Net.IPAddress]::Any, $Port)))
foreach ($ad in $adapters) {
    try {
        $listen.SetSocketOption($ipLevel, [System.Net.Sockets.SocketOptionName]::AddMembership, (New-Object System.Net.Sockets.MulticastOption($groupIp, $ad.Ip)))
    } catch {
        Write-Output ("  cannot join the group on {0}: {1}" -f $ad.Ip, $_.Exception.Message)
    }
}

# One sending socket for each adapter, bound to its address.
$senders = @()
foreach ($ad in $adapters) {
    $s = New-Object System.Net.Sockets.Socket([System.Net.Sockets.AddressFamily]::InterNetwork, [System.Net.Sockets.SocketType]::Dgram, [System.Net.Sockets.ProtocolType]::Udp)
    $s.SetSocketOption($socketLevel, [System.Net.Sockets.SocketOptionName]::Broadcast, 1)
    $s.Bind((New-Object System.Net.IPEndPoint($ad.Ip, 0)))
    $s.SetSocketOption($ipLevel, [System.Net.Sockets.SocketOptionName]::MulticastInterface, $ad.Ip.GetAddressBytes())
    $s.SetSocketOption($ipLevel, [System.Net.Sockets.SocketOptionName]::MulticastTimeToLive, 1)
    $senders += [pscustomobject]@{ Adapter = $ad; Socket = $s }
}

$heard = @{}
$buffer = New-Object byte[] 512
$end = (Get-Date).AddSeconds($Seconds)
$seq = 0
Write-Output "Running for $Seconds seconds. Start the same script on the other computer now."

while ((Get-Date) -lt $end) {
    $seq++
    foreach ($item in $senders) {
        $ad = $item.Adapter
        $ways = @(
            @{ Way = 'broadcast of the adapter'; Target = $ad.Broadcast },
            @{ Way = 'broadcast 255.255.255.255'; Target = [System.Net.IPAddress]::Broadcast },
            @{ Way = 'multicast group'; Target = $groupIp }
        )
        foreach ($w in $ways) {
            $text = "LANPROBE|$me|$($w.Way)|$($ad.Ip)|$seq"
            $bytes = [System.Text.Encoding]::ASCII.GetBytes($text)
            try { [void]$item.Socket.SendTo($bytes, (New-Object System.Net.IPEndPoint($w.Target, $Port))) } catch { }
        }
    }
    $until = (Get-Date).AddMilliseconds(1000)
    while ((Get-Date) -lt $until) {
        if (-not $listen.Poll(100000, [System.Net.Sockets.SelectMode]::SelectRead)) { continue }
        $from = [System.Net.EndPoint](New-Object System.Net.IPEndPoint([System.Net.IPAddress]::Any, 0))
        $n = $listen.ReceiveFrom($buffer, [ref]$from)
        $text = [System.Text.Encoding]::ASCII.GetString($buffer, 0, $n)
        $parts = $text.Split('|')
        if ($parts.Count -ne 5 -or $parts[0] -ne 'LANPROBE') { continue }
        $who = if ($parts[1] -eq $me) { 'this computer' } else { $parts[1] }
        $key = "{0} | {1} | seen from {2}" -f $who, $parts[2], $from.Address
        if (-not $heard.ContainsKey($key)) { $heard[$key] = 0 }
        $heard[$key]++
    }
}

foreach ($item in $senders) { $item.Socket.Close() }
$listen.Close()

Write-Output ""
Write-Output "Packets heard (who sent it | the way | the sender address):"
foreach ($k in ($heard.Keys | Sort-Object)) { Write-Output ("  {0,-70} x{1}" -f $k, $heard[$k]) }
$other = @($heard.Keys | Where-Object { -not $_.StartsWith('this computer') })
if ($other.Count -eq 0) {
    Write-Output ""
    Write-Output "Nothing came from another computer. Check that the other computer runs the script, and the firewall."
}
