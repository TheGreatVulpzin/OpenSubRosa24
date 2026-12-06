# OpenSubRosa

[![CI](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml/badge.svg)](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TheGreatVulpzin/OpenSubRosa24)](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Language: C](https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white)
![Platform: Windows x86](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Decompiled with Ghidra](https://img.shields.io/badge/decompiled%20with-Ghidra-red)

**English** | [Português (BR)](README.pt-BR.md)

Sub Rosa 0.24, decompiled with Ghidra and rewritten in C. It is bit-exact with the original on every recorded call and compatible with the original clients and servers. It also adds security fixes.

<!-- Hero image: docs/images/client-menu.png -->

## Quick Start

### Play

1. Download the latest (`OpenSubRosa-client-<version>.zip`) from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extract the zip into a new folder.
3. Open `opensubrosa_client.exe`.
4. Join a server from the list.

The native client is pretty much like the vanilla game (the original) with some quality of life (QoL) changes. For more features, we recommend [OverRosa](https://github.com/TheGreatVulpzin/OverRosa).

### Host a Server

1. Download the latest (`OpenSubRosa-server-<version>.zip`) from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extract the zip into a new folder.
3. Open `opensubrosa_launcher.exe`.
4. In **Server settings**, set the server name, the port and the admin password. Click **Save**.
5. In **Server**, click **Start**. The panel shows the live log.
6. Allow the UDP port (27584 by default) in the Windows firewall and in your router.

The server keeps the vanilla behavior. For plugins and admin tools, use [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes).

## Our Documentation

- [Wiki](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki): run the game, host a server, build from source and verify the code.
- [Wiki in Portuguese](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Home-pt-BR)
- [docs/](docs/README.md): how the game works. English only.
- [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)

## Related Projects

- [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes): server base with plugins and admin tools.
- [SubVulpes Workshop](https://github.com/TheGreatVulpzin/SubVulpes-Workshop): plugins and mods for SubVulpes.
- [OverRosa](https://github.com/TheGreatVulpzin/OverRosa): client with extra features and custom assets.

## Contributing

Bug reports and pull requests are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md). For a security problem, read [SECURITY.md](SECURITY.md).

## License

The code written for this project is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

This license covers only the code written for this project.

It does not cover the Sub Rosa game, its assets or its binaries. They belong to the original creators.

## Legal Notice

Sub Rosa is owned by Cryptic Sea. This repository does not contain original binaries or assets.
You need your own copy of the game to use some tools.
This project is not made by or affiliated with Cryptic Sea.

## AI Disclaimer

This repository was created with the help of OpenAI Codex, Claude Code and DeepSeek Harness for the code, the decompilation and the instrumentation. I had to give the AI a lot of guidance to get what I wanted.
