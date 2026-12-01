# LAN discovery (plan)

Status: plan, written 2026-12-01. Nothing in it is built. It is for the native client (`SR_CLIENT_NATIVE`) and the native server. The code that the gate checks does not change.

## Goal

A player finds a server on the same network without typing an address. This includes a virtual network such as Radmin VPN, Hamachi or ZeroTier. The servers that already exist (the original game and older builds) must still appear.

## What exists today

- `getlanipaddress` (`src/client/menu/front.c`) reads the addresses of this machine with `gethostbyname`, at most 16. It puts 255 in the last byte of each one and adds it to the address list with the game port. This assumes a network of 256 addresses.
- `join_send_ping` sends one ping to the next address of the list every 10 ms. The list has the LAN addresses first and the master list after them.
- A server that gets a ping (type 0) sends a pong (type 1) with its version, the nonce, the game type, the players, the maximum, its name and its account key (`docs/protocol.md`, sections 5.1 and 5.2).
- `join_read_pong` adds a server to the list when a pong comes from a new address. The list has no size limit.

## Problems found

1. **A network with a big mask.** Radmin VPN uses `26.0.0.0/8` (the help page of Radmin names this range). The broadcast address of that network is `26.255.255.255`. An address such as `26.1.2.255` is not a broadcast address there, so the ping does not reach the other hosts.
2. **The list of addresses.** `gethostbyname` gives the addresses of the host name. It may miss a virtual adapter, and it does not give the mask.
3. **One port.** The scan uses the port of the options. A server on another port does not appear.
4. **Broadcast permission.** The clean source has no call that sets `SO_BROADCAST` on the client socket. The test of 2026-12-01 on Windows 10 shows that this is enough for the old scan: a send to the directed broadcast address of an adapter works with no flag. A send to the limited broadcast address `255.255.255.255` fails with error 10013 (access denied) without the flag. Part A therefore sets the flag when it uses `255.255.255.255`.
5. **The pong list had no limit.** Any host that sends a pong to the client socket adds a server. `cl_data_join_servers` holds 1024 records, and the 1025th pong from a new sender wrote past the end of the array. A host on the network (or on the internet, if it knows the port) could do this. Fixed in the first change of this work: the list stops at its size.
6. **The master list could write past its array.** A master list with up to 8191 addresses was accepted, and it starts after the LAN addresses (up to 16). The last entries wrote up to 15 records past `cl_data_join_addresses`. Fixed in the same change.
7. **The server name had no end.** The pong gives 32 bytes of name and the code never wrote a 0 after them, so a name of 32 characters ran into the next fields of the record when drawn. Fixed in the same change: the last byte is 0.
8. **The master list has no sender check.** The client accepts a master list from any sender. A host can replace the list of addresses to ping. The effect is small (one small ping every 10 ms to each address), so this is noted and not changed here.

### What was measured on 2026-12-01

The development PC has a Radmin VPN adapter. The values below come from the system and from the test of `SO_BROADCAST`:

| Adapter | Address | Mask | Real broadcast address |
| --- | --- | --- | --- |
| Famatech Radmin VPN Ethernet Adapter | 26.156.107.164 | 255.0.0.0 | 26.255.255.255 |
| Realtek PCIe GbE Family Controller | 192.168.4.2 | 255.255.255.0 | 192.168.4.255 |

A native server ran on the same PC, and a query of the game (type 0) went to each address from the matching adapter. The result:

| From | To | What it is | Answer |
| --- | --- | --- | --- |
| 192.168.4.2 | 192.168.4.255 | real broadcast address (Ethernet) | pong |
| 192.168.4.2 | 255.255.255.255 | limited broadcast | pong |
| 26.156.107.164 | 26.255.255.255 | real broadcast address (Radmin) | pong |
| 26.156.107.164 | 255.255.255.255 | limited broadcast | pong |
| 26.156.107.164 | 26.156.107.255 | target of the old scan (last byte 255) | no answer |

The old target gets no answer, and the real broadcast address does. This is a local test: it proves the address math and that Windows delivers the packet to a server on the same PC. It does not prove that Radmin VPN sends the packet to the other members. The script `tools/net/lan_probe.ps1` tests that between two computers.

`gethostbyname` gives three addresses on this PC: the Radmin address, the Ethernet address and a link-local address (`169.254.x.x`). The old scan turns them into `26.156.107.255`, `192.168.4.255` and `169.254.83.255`. Only the second one is a broadcast address. The first one is an ordinary host address inside the Radmin network, so a ping to it does not reach the other members. This confirms problem 1 on a real machine.

## Design

Three parts. Each one can ship alone.

### A. Scan with the real broadcast addresses (works with every server)

1. List the adapters with `GetAdaptersAddresses`: the address and the mask of each one that is up. Skip loopback and addresses of the link-local range `169.254.0.0/16`.
2. For each adapter compute the broadcast address: `address | ~mask`. Add it to the ping list with the game port.
3. Set `SO_BROADCAST` on the socket if the test shows that Windows needs it.
4. Send the ping from that adapter (bind to its address, or set the outgoing interface), so a send does not leave only by the first adapter.
5. Keep the old `.255` entry as a second try, because it costs one ping.
6. Try a small list of extra ports: the port of the options and the default port.

This part needs no change in the server. It finds the original server too.

Status: built in the native client (`src/client/native/lan.c`, used by `getlanipaddress`). The code covers steps 1 and 2 and the first part of step 5 (the real broadcast address of each adapter). It does not set `SO_BROADCAST`, because the directed broadcast works without it (see problem 4), and it does not use `255.255.255.255`, the old `.255` form or extra ports. It writes `lan_scan.log` in the game folder: the port, the adapters with their masks, each address that it pings, and each server that answers with its address. When the system gives no adapter, the code uses the old method.

Tests: the scenario `lanscan` starts a server on the same computer and checks that the list finds it. With `SR_SMOKE_LAN_ALL=1` it also checks that each network of the computer got an answer from the address of its own adapter. On the development PC the answers come from `26.156.107.164` (Radmin VPN) and `192.168.4.2`. With the old scan forced back, the Radmin network gets no answer and the check fails.

### B. Host announcement (new servers only)

The idea comes from the way Minecraft shows a LAN world: the host announces itself on a multicast group, and the clients only listen. This finds servers on any port with no scan.

- The server sends one small UDP packet to a multicast group every 2 seconds, with a time to live of 1. It sends it on **each** adapter, not only on the first one. (Minecraft has a known bug on Windows: it sends only on the first adapter, so the discovery fails when the first adapter is a virtual one. See MC-289175.)
- The client joins the group on each adapter and listens.
- The group address and the port are our own. They must not be the ones of Minecraft (`224.0.2.60`, port 4445). M0 of this work picks them from the administratively scoped range `239.0.0.0/8` and checks that no common game uses them.
- The packet is a hint, not data. It holds the magic `7DFP`, a type byte that the original server and client ignore, the protocol version and the game port. The client takes only the **source address** of the packet and the port, and adds that pair to the ping list. The normal ping and pong then give the name, the players and the ping. A faked announcement can add at most one ping target, so it can lie about nothing else.
- The host announces only when the options say so. The host screen already has a Broadcast toggle (`src/client/menu/front.c`). M0 checks what it does today before this work reuses it.

### C. Manual list

- A key in `config.txt` (for example `lanhosts=`) holds up to 16 addresses, ranges or names, with an optional port. They go into the ping list. This helps a network that does not pass broadcast or multicast, and costs nothing when the key is empty.
- The Direct IP field of the menu stays as it is.

## Security (zero trust)

- A packet from the network is hostile input. The announcement and the pong are read with exact sizes, and a short or long packet is dropped.
- The list of servers has a limit: its size (1024). A pong above the limit adds nothing. This is the fix of problem 5, and the scenario `joinflood` of the smoke test checks it.
- The announcement adds a ping target and nothing else. It cannot set a name, a player count or an account key.
- The client limits the announcements for each source address and the number of LAN targets (for example 64). It sends no more than one ping for each target in each round.
- The server limits its announcements to the group. It never answers a packet from the group.
- Text from a pong (the name) is cut and cleaned before it is drawn.
- A network that blocks broadcast or multicast only means no server is found. The player can still use the manual list and the Direct IP field.

## Radmin VPN and other virtual networks

What the sources confirm:

- Radmin VPN uses the range `26.0.0.0/8` ([Radmin VPN help](https://radmin-vpn.sourceforge.io/help)).
- Hamachi tunnels broadcast and multicast ([Wikipedia](https://www.wikipedia.org/wiki/LogMeIn_Hamachi)). Tailscale does not carry them.

What no source confirms: whether Radmin VPN forwards UDP broadcast or multicast to the other members. A guide of a game booster says that Radmin does not guarantee LAN discovery in every game ([GearUP](https://www.gearupbooster.com/en/blog/lan-game-tools.html)). So the plan did not assume it.

### Two-computer test of 2026-12-01 (release `v0.3.1-rc1`)

A server ran on the development PC (Radmin address `26.156.107.164`, Ethernet `192.168.4.2`). A second computer on another local network (`192.168.0.x`) and on the same Radmin network ran the client of the release and opened the server list. It typed no address. Its `lan_scan.log` shows:

| Event | Value |
| --- | --- |
| Adapters | one Radmin adapter with mask `255.0.0.0`, one Ethernet adapter with mask `255.255.255.0` |
| Pings | `26.255.255.255` (from the Radmin adapter) and `192.168.0.255` (from the Ethernet adapter) |
| Answer | from `26.156.107.164:27584`, with the server name, 0 of 16 players, ping 62 ms |

The two computers share no local network, so the answer came through Radmin. **Radmin VPN forwards a directed broadcast to the other members.** The scan of part A finds a server there with no address typed. The test did not join the server, and it did not test multicast.

## Tests

1. **Mask math.** A unit test with made-up adapter lists: `/24`, `/16`, `/8`, `/30`, a host with two adapters, loopback and a link-local address. It checks the broadcast address of each one.
2. **Broadcast permission.** Done on 2026-12-01 (see problem 4). A normal socket sends to a directed broadcast address with no flag and needs `SO_BROADCAST` for `255.255.255.255`.
3. **Local round.** The native server and the native client on one PC. The client finds the server by the loopback broadcast and by the multicast group.
4. **Flood.** The scenario `joinflood` (`src/standalone/client_smoke_join.inc`) sends 1600 pongs, each from another port, to the open server list. The list stops at 1024, and the guard build reports no write past the array. Announcements get the same test when part B exists.
5. **Two computers on Radmin VPN.** First step: run `tools/net/lan_probe.ps1` on both computers at the same time (`powershell -ExecutionPolicy Bypass -File lan_probe.ps1 -Seconds 30`). It sends a small beacon by the broadcast of each adapter, by `255.255.255.255` and by a multicast group, and it lists what came from the other computer and from which address. This answers the open question of this document. Second step, when the game code exists: a server on one computer and a client on the other. Record: does the broadcast scan find the server, does the multicast announcement find it, and does the manual list find it.
6. **A network with no broadcast.** The manual list alone finds the server.

The smoke driver (`docs/client/smoke.md`) gets a scenario for the local round when the code exists.

## Order of work

1. The tests 1 and 2, because they decide the design of part A.
2. The limit on the pong list (problem 5). It is a fix and can go first, alone.
3. Part A.
4. Part C.
5. Part B, with the server side.
6. The two-computer test on Radmin VPN.

## Notes for SubVulpes

SubVulpes takes this work from this repository. Part B has a server half in the native server (the part that sends the announcement). Part A and part C are only in the client. A server with its own packet code needs to send the same announcement: one packet, with the version and the port.

## Open questions

1. The multicast group address and the port.
2. What the Broadcast toggle of the host screen does today.
3. (Answered) Windows needs `SO_BROADCAST` only for `255.255.255.255`.
4. (Answered for broadcast) Radmin VPN forwards a directed broadcast. Multicast is not tested, so part B stays optional.
5. Whether the announcement should also go out by IPv6. The game has IPv4 addresses only, so the plan says no.
