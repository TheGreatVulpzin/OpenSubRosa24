**English:** [Read the README in English here!](README.md)

# OpenSubRosa

[![CI](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml/badge.svg)](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TheGreatVulpzin/OpenSubRosa24)](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Language: C](https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white)
![Platform: Windows x86](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Decompiled with Ghidra](https://img.shields.io/badge/decompiled%20with-Ghidra-red)

<!-- Screenshot ou logo: docs/images/client-menu.png -->

**Recompilação do Client e do Servidor do Sub Rosa**

OpenSubRosa é uma recompilação do Sub Rosa 0.24b. O jogo foi descompilado, reescrito em C e compilado de novo. O código original também era em C.
Ele traz mudanças de qualidade de vida (QoL), como uma escala de tela melhor.
Também inclui ferramentas de instrumentação para o trabalho de recompilação, como o gate, o harness e o benchmark. O gate compara cada chamada gravada com o executável original e dá o mesmo resultado, bit a bit.

Se você quiser recursos além do jogo original, como plugins e suporte a mods, veja o [OverRosa](https://github.com/TheGreatVulpzin/OverRosa) (client) e o [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes) (servidor).

## Início Rápido

### Só Quer Jogar?

1. Baixe o client mais recente (`OpenSubRosa-client-<version>.zip`) em [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extraia o zip em uma pasta nova.
3. Abra `opensubrosa_client.exe`.
4. Entre em um servidor da lista.

### Ou Hospedar um Servidor?

1. Baixe o servidor mais recente (`OpenSubRosa-server-<version>.zip`) em [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extraia o zip em uma pasta nova.
3. Abra `opensubrosa_launcher.exe`.
4. Em **Server settings**, defina o nome do servidor, a porta e a senha de admin. Clique em **Save**.
5. Em **Server**, clique em **Start**. O painel mostra o log ao vivo.
6. Abra a porta UDP (27584 por padrão) no firewall do Windows e no roteador.

## Desenvolvimento

- [Wiki](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Home-pt-BR): rodar o jogo, compilar e verificar o código.
- [Wiki em inglês](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki)
- [docs/](docs/README.md): como o jogo funciona. Somente em inglês.
- Leia o [CONTRIBUTING.md](CONTRIBUTING.md) para contribuir. Para problemas de segurança, leia o [SECURITY.md](SECURITY.md).

## Projetos Relacionados

- [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes): base de servidor com plugins e ferramentas de admin.
- [SubVulpes Workshop](https://github.com/TheGreatVulpzin/SubVulpes-Workshop): plugins e mods para o SubVulpes.
- [OverRosa](https://github.com/TheGreatVulpzin/OverRosa): client com recursos extras e assets personalizados.

## Licença

O OpenSubRosa está licenciado sob a GNU General Public License v3.0. Veja [LICENSE](LICENSE) para detalhes.

Esta licença cobre apenas o código escrito para este projeto. Ela não cobre o Sub Rosa. Os assets e binários originais pertencem à Cryptic Sea.

## Aviso de IA

Este repositório foi criado com a ajuda de OpenAI Codex, Claude Code e DeepSeek Harness para o código, a descompilação e a instrumentação. Apesar disso, tive que orientar muito a IA para fazer o que eu queria.
