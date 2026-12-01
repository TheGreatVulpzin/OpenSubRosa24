# OpenSubRosa

[![CI](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml/badge.svg)](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Language: C](https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white)
![Platform: Windows x86](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Decompiled with Ghidra](https://img.shields.io/badge/decompiled%20with-Ghidra-red)
![Last commit](https://img.shields.io/github/last-commit/TheGreatVulpzin/OpenSubRosa24)
![Version: 0.24 forever](https://img.shields.io/badge/version-0.24%20forever-ff69b4)

**(EN-US)**
The Sub Rosa 0.24 game (server and, in the future, client), decompiled with Ghidra and rewritten as readable C.
It is bit-exact with the original and compatible with original clients and servers. It also adds security fixes and, in the future, QoL changes.

> Status: the server is rewritten in C and almost fully documented. The client runs as native C code (`opensubrosa_client.exe`) and joins the same servers as the original client. Each release has a server zip and a client zip.

**(PT-BR)**
O jogo Sub Rosa 0.24 (servidor e, futuramente, client), decompilado com Ghidra e reescrito em C legível.
É bit-exact com o original e compatível com clients e servidores originais. Também inclui fixes de segurança e, futuramente, QoL.

> Status: o servidor está reescrito em C e praticamente documentado. O client roda como código C nativo (`opensubrosa_client.exe`) e entra nos mesmos servidores do client original. Cada release tem um zip do servidor e um do client.

## AI Disclaimer / Aviso de IA
**(PT-BR)**
Esse repositório foi feito com a ajuda de OpenAI Codex e Claude Code para a escrita do código, decompilamento e montagem de instrumentação. Apesar disso, vou falar que eu tive que ficar orientando muito a IA pra fazer o que eu queria...

**(EN-US)**
This repository was created with the help of OpenAI Codex and Claude Code for writing the code, decompiling, and setting up instrumentation. That said, I have to admit that I had to give the AI a lot of guidance to get it to do what I wanted...

## State of the rewrite

**(EN-US)**

- **Done.** The server and the client are clean C code: about 56,000 lines in `src/client`, `src/game`, `src/net`, `src/common` and `src/server`, with no address in a call, no hook macro and no image of the original executable.
  The normal server and the native client build with one command each (`tools\build_server.bat` and `tools\build_native.bat subvulpes-client-native`). CI builds both on each push to `main` and on each pull request.
  The Ghidra output (`src/lifted/`, about 30,000 lines) stays as a frozen reference for the checks. The normal builds do not use it.
- **How it was checked.** The gate runs each recorded call on the clean code and on the original executable, with the same memory, and compares the result bit by bit.
  The counts are in `data/gate/*.baseline.json`, and a count must never drop. The recordings are short copies without personal data (`docs/gate_data.md`).
- **Hand-made tests.** A function that no recording reaches has hand-made calls (`instrumentation/lift/synth_*.py`, `instrumentation/client/synth_*.py`).
  They ran on earlier states of the code that are close to the current one. They did not run again on every last change.
- **Not covered.** 619 of the 1284 client functions have no recorded call: the GLee library (a third party library), the image loaders for formats that the game does not open,
  the loops of the editors and the voice test. The time of a frame was compared with the original only at the main menu.
  The native client was played by one tester on an Alpha 24 server.
- **Windows Defender.** A new, unsigned program can get a warning, as it happened once with the client zip. Compare the SHA-256 of the download with the `.sha256` file of the release.

**(PT-BR)**

- **Pronto.** O servidor e o client são código C limpo: cerca de 56 mil linhas em `src/client`, `src/game`, `src/net`, `src/common` e `src/server`, sem endereço em chamada, sem macro de hook e sem imagem do executável original.
  O servidor normal e o client nativo compilam com um comando cada (`tools\build_server.bat` e `tools\build_native.bat subvulpes-client-native`). O CI compila os dois a cada push na `main` e a cada pull request.
  A saída do Ghidra (`src/lifted/`, cerca de 30 mil linhas) fica como referência congelada para as verificações. Os builds normais não a usam.
- **Como foi verificado.** O gate roda cada chamada gravada no código limpo e no executável original, com a mesma memória, e compara o resultado bit a bit.
  As contagens estão em `data/gate/*.baseline.json`, e uma contagem nunca pode cair. As gravações são cópias curtas sem dados pessoais (`docs/gate_data.md`).
- **Testes feitos à mão.** Uma função que nenhuma gravação alcança tem chamadas feitas à mão (`instrumentation/lift/synth_*.py`, `instrumentation/client/synth_*.py`).
  Elas rodaram em estados anteriores do código, próximos do atual. Não rodaram de novo a cada última mudança.
- **Sem cobertura.** 619 das 1284 funções do client não têm chamada gravada: a biblioteca GLee (de terceiros), os carregadores de imagem de formatos que o jogo não abre,
  os loops dos editores e o teste de voz. O tempo de um frame só foi comparado com o original no menu principal.
  O client nativo foi jogado por um testador em um servidor Alpha 24.
- **Windows Defender.** Um programa novo e sem assinatura pode receber um aviso, como aconteceu uma vez com o zip do client. Compare o SHA-256 do download com o arquivo `.sha256` da release.

## Repository layout

| Folder | Content |
| --- | --- |
| `src/` | The server in C: `common/` (math, files, parser), `game/` (humans, items, objects, level, economy), `net/` (packets, events, commands), `server/` (main loop, accounts), `platform/` (system calls), `include/` (generated types). |
| `src/lifted/`, `src/standalone/` | Runtime code shared by the server targets, including the image region and function tables. The server build needs these files. |
| `instrumentation/` | Hooks, the recorder, the harness, the test platform, the lifter, the gate, Ghidra scripts, and recording tools. The separate recording target uses this folder. |
| `docs/` | How each system works (`docs/game/`), the network protocol, file formats and the plan. |
| `analysis/` | Data taken from the original game binaries: function names, struct fields, globals. |
| `tools/` | Scripts for names, types and file formats. |
| `third_party/` | Tools of other people, kept for reference (the server manager). |
| `data/gate/` | Short recordings of the server and the client for the gate, and the counts of the gate. No personal data. See `docs/gate_data.md`. |
| `original/` | Your copy of the original game. See `original/README.md`. |

## Build

If you want to build the repository, you will need Windows and these tools:

- Microsoft C compiler for x86 (Visual Studio Build Tools). The project is built with MSVC 14.50 (VS 2026 Build Tools) and Windows SDK 10.0.26100.0.
- CMake.
- Python 3 (3.14 is used). The scripts have no external packages.

Open a "x86 Native Tools" prompt, or set `VCVARS` to the path of your `vcvars32.bat`. Then run:

```bat
tools\build_hook.bat
```

The build is x86 (32 bit). The result is in `build\hook\`:

| File | What it is |
| --- | --- |
| `opensubrosa_server.exe` | The standalone server. It runs with no `subrosadedicated024d.exe`. |
| `opensubrosa_server_record.exe` | The same server with a recorder, to make test recordings. |
| `wsock32.dll` | A hook DLL for the original server. Only for testing. |
| `opensubrosa_client_native.exe` | The native client (`tools\build_native.bat subvulpes-client-native`). It needs the game data and DLL files of the client package. |
| `harness.exe` | Compares each function with the original on recorded calls. |

## Run the client

Download `OpenSubRosa-client-<version>.zip` from the [releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases),
extract it into a new folder and open `opensubrosa_client.exe`. The main menu and the window title show the version of the release.
Your settings and accounts stay in the same folder as the original client. How a release is made: [docs/release.md](docs/release.md).

The options menu has three window modes (Window, Fullscreen, Borderless Window) and a resolution scale: a resolution smaller than your monitor is stretched to the monitor.
On NVIDIA graphics cards the Snipping Tool, OBS or Parsec can show an old frame of the game. Set "Vulkan/OpenGL present method" to "Prefer layered on DXGI Swapchain" in the NVIDIA Control Panel (Manage 3D settings).
Details and the switches of `config.txt`: [docs/client/window.md](docs/client/window.md).

## Run the server

If you just want to run the server, download the [server package](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
The package includes `data/`. The launcher creates `config.txt` on first use.

1. Extract the zip into a new folder.
2. Open `opensubrosa_launcher.exe`.
3. Open **Server settings**. Set the server name, player limit, round time, UDP port and admin password. Click **Save**.
4. Open **Server** and click **Start**. The panel shows live `SV_LOG` output, players and tick speed.
5. Join with your Sub Rosa 0.24 client. Use **Stop**, or close the launcher, to stop the server safely.

To let players outside your network join, allow the default port (UDP) 27584 in your router and in the Windows firewall. If you change the port in Server settings, allow the new port.
If you cannot open the port, you can use a virtual network such as Radmin VPN: the host and the players join the same network, and the players connect to the IP of the host in that network.

The launcher makes an admin password on first use and saves it only in `config.txt`. Use **Show** in Server settings to see it. The launcher does not start the server with an empty password.
Keep that file private. If it is missing, the launcher creates the package default.
The first-run message lists missing `data/` or `config.txt` on one line.

Open **Launcher settings**. Use **Check for updates** to find a newer GitHub release. The launcher checks the zip SHA-256 before installation.
Enable **Include pre-releases** in Launcher settings to include preview versions. Updates keep your configuration, data and accounts.
**Save Log** exports only the current `server.log` as a text file. It creates no zip.
It excludes configuration, packet captures, dumps, notes, recordings and version metadata.

Launcher settings also holds **Server folder**, **Browse** and **Debug Mode**.
The launcher starts with its own folder and remembers another folder if you select one.
Debug Mode shows the **Debug** tab and uses its selected preset on the next server start.
Debug keeps all five presets, capture controls, past tests and **Pack this test**.
It is off by default. **Ctrl+Shift+D** toggles it. `developer=1` in `launcher.ini` also enables it.

For a local build, package the approved data with `tools/release/make_package.ps1 -DataDir original\blackhouser\data -Version v0.0.2-test`.
See [Server releases](docs/release.md) for build and publication commands.
Set `SV_LOG` to a file path if you need a server log.


## Verify

```bash
python -I tools/re/manifest.py check
bash instrumentation/lift/pipeline.sh
```

The first command checks the hashes of your game files. The second builds and runs the quick gate.
The previous command, `bash tools/lift/pipeline.sh`, forwards to the same pipeline.

## Related projects

- **SubVulpes Server** (not published yet): a server base with plugins, admin tools and more!
- **OverRosa** (not published yet): An modified client for enhanced features, custom assets and more!

## Contributing

Bug reports and pull requests are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md). For security problems, read [SECURITY.md](SECURITY.md).

## License

The code written for this project is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).
This license covers only the code written for this project. It does not cover the Sub Rosa game. Its assets and binaries belong to the original creators.

## Legal notice

Sub Rosa is owned by Cryptic Sea. This repository does not contain original binaries or assets.
You need your own copy of the game to use some tools.
This project is not made by or linked to Cryptic Sea.
