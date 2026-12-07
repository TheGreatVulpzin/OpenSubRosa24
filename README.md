**Português (BR):** [Leia o README em português aqui!](README.pt-BR.md)

# OpenSubRosa

[![CI](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml/badge.svg)](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TheGreatVulpzin/OpenSubRosa24)](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Language: C](https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white)
![Platform: Windows x86](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Decompiled with Ghidra](https://img.shields.io/badge/decompiled%20with-Ghidra-red)

<!-- Screenshot or logo: docs/images/client-menu.png -->

### A Recompilation of the Sub Rosa Client and Server

OpenSubRosa is a recompilation of Sub Rosa 0.24b. The game was decompiled, rewritten in C and compiled again. The original source code was also in C.
It provides quality-of-life (QoL) changes, such as better screen scaling.
It also includes instrumentation tools for the recompilation work, such as the gate, the harness and the benchmark. The gate compares every recorded call with the original game and gives the same result, bit for bit.

## Quick Start

### Just Want to Play?

1. Download the latest client (`OpenSubRosa-client-<version>.zip`) from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extract the zip into a new folder.
3. Open `opensubrosa_client.exe`.
4. Press **Join** to enter a server, or test the game on **Demo** or **Demo 2**.

For more features, try [OverRosa](https://github.com/TheGreatVulpzin/OverRosa).

### Or Host a Server?

1. Download the latest server (`OpenSubRosa-server-<version>.zip`) from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extract the zip into a new folder.
3. Open `opensubrosa_launcher.exe`.
4. In **Server settings**, set the server name, the port and the admin password. Click **Save**.
5. In **Server**, click **Start**. The panel shows the live log.
6. Open the UDP port (27584 by default) in the Windows firewall and in your router.

For plugins and admin tools, try [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes).

## Development

- [Wiki](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki)
- [Wiki in Portuguese](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Home-pt-BR)
- [How to Build](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/How-to-Build)
- [How to Test](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/How-to-Test)
- [Extended Documentation](docs/README.md)
- [How to Contribute](CONTRIBUTING.md)

## Related Projects

| Project | Description |
| --- | --- |
| [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes) | Server base with plugins and admin tools. |
| [SubVulpes Workshop](https://github.com/TheGreatVulpzin/SubVulpes-Workshop) | Plugins and mods for SubVulpes. |
| [OverRosa](https://github.com/TheGreatVulpzin/OverRosa) | Client with extra features and custom assets. |

## License

OpenSubRosa is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE) for details.

This license covers only the code written for this project. It does not cover Sub Rosa. The original assets and binaries belong to Cryptic Sea.

## AI Disclaimer

This repository was created with the help of OpenAI Codex, Claude Code and DeepSeek Harness for the code, the decompilation and the instrumentation. I had to give the AI a lot of guidance to get what I wanted.
