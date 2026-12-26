[Leia o README em português aqui! / Read the README in Portuguese here!](README.pt-BR.md)

<!-- Logo: docs/images/logo.png -->

# OpenSubRosa

[![CI](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml/badge.svg)](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TheGreatVulpzin/OpenSubRosa24)](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Language: C](https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white)
![Platform: Windows x86](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Decompiled with Ghidra](https://img.shields.io/badge/decompiled%20with-Ghidra-red)
![Last commit](https://img.shields.io/github/last-commit/TheGreatVulpzin/OpenSubRosa24)
![Version: 0.24 forever](https://img.shields.io/badge/version-0.24%20forever-ff69b4)

### Sub Rosa Client and Server recompiled!!

OpenSubRosa is a fan recompilation of Sub Rosa 0.24b/0.24d. The game was decompiled and rewritten in C (like the original). It works like the original with some cool QoL (Quality-Of-Life) changes!

![The Demo: guns, a car and money](docs/images/gameplay.gif)

It also includes instrumentation tools for the recompilation work, such as the gate, the harness and the benchmark.

The so-called gate compares our code with recorded calls from the original game. On the server, every call gave the same result, bit for bit. On the client, about 96% did.

## What's Different?

- **Multithreading:** The game now separates the rendering from the simulation pipeline, using more than one core. In our benchmark, a PC with 8 cores went from 48 to 81 FPS!
- **More options:** Easily change your name, your keybindings, the field of view and the shadows!
- **Better screen scaling:** Now with better window, fullscreen and borderless modes that don't mess up your Windows resolution anymore.
- **Security:** More protection against bad servers and bad packets.

![The options and the key bindings](docs/images/options.png)

## Quick Start

### Just Want to Play?

1. Download the latest client (`OpenSubRosa-client-<version>.zip`) from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extract the zip into a new folder.
3. Open `opensubrosa_client.exe`.
4. Click **Join** to enter a server, or test the game on **Demo** or **Demo 2**.

You don't need the original game, the zip already has everything.

For more features, try [OverRosa](https://github.com/TheGreatVulpzin/OverRosa).

### Or Host a Server?

1. Download the latest server (`OpenSubRosa-server-<version>.zip`) from [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extract the zip into a new folder.
3. Open `opensubrosa_launcher.exe`.
4. In **Server settings**, set the server name, the port and the admin password. Click **Save**.
5. In **Server**, click **Start**. The panel shows the live log.
6. Open the UDP port (27584 by default) in the Windows firewall and in your router.

For plugins, better UI and admin tools, try [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes).

For more info about playing the game or setting up a server, check our wiki [here](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki)!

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

## Disclaimer

Sub Rosa was created by Cryptic Sea. OpenSubRosa and related projects are unofficial and fan-made, with code decompiled from the original game. Cryptic Sea does not endorse them or have anything to do with them.

However, the downloads do include original game files. Those belong to Cryptic Sea, and our license doesn't cover them.

## AI Disclaimer

This repository was created with the help of OpenAI Codex, Claude Code and DeepSeek Harness for the code, the decompilation and the instrumentation. Howeverrr, I had to give the AI a lot of guidance to get what I wanted...
