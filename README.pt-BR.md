[Read the README in English here! / Leia o README em inglês aqui!](README.md)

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

### Client e Servidor de Sub Rosa recompilados!!

OpenSubRosa é uma recompilação de fã do Sub Rosa 0.24b/0.24d. O jogo foi descompilado e reescrito em C (como o original). Ele funciona como o original, com umas mudanças legais de QoL (Quality-Of-Life)!

![O Demo: armas, um carro e dinheiro](docs/images/gameplay.gif)

Também inclui ferramentas de instrumentação que foram usadas para o trabalho de recompilação, como o gate, o harness e o benchmark.

Esse tal gate compara nosso código com chamadas gravadas do jogo original. No servidor, todas as chamadas deram o mesmo resultado, bit a bit. No client, cerca de 96% deram.

## O Que Mudou?

- **Multithreading:** O jogo agora separa a renderização da simulação, usando mais de um núcleo. No nosso benchmark, um PC com 8 núcleos foi de 48 para 81 FPS!
- **Mais opções:** Mude mais facilmente o seu nome, as suas teclas, o campo de visão e as sombras!
- **Escala de tela melhor:** Agora com modos de janela, tela cheia e sem borda melhores, que não ferram a resolução do seu Windows.
- **Segurança:** Mais proteção contra servidores e pacotes maliciosos.

![As opções e as teclas](docs/images/options.png)

## Início Rápido

### Só Quer Jogar?

1. Baixe o client mais recente (`OpenSubRosa-client-<version>.zip`) em [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extraia o zip em uma pasta nova.
3. Abra `opensubrosa_client.exe`.
4. Clique no **Join** para entrar em um servidor, ou teste o jogo no **Demo** ou no **Demo 2**.

Você não precisa do jogo original, o zip já vem com tudo.

Para mais recursos, experimente o [OverRosa](https://github.com/TheGreatVulpzin/OverRosa).

### Ou Hospedar um Servidor?

1. Baixe o servidor mais recente (`OpenSubRosa-server-<version>.zip`) em [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extraia o zip em uma pasta nova.
3. Abra `opensubrosa_launcher.exe`.
4. Em **Server settings**, defina o nome do servidor, a porta e a senha de admin. Clique em **Save**.
5. Em **Server**, clique em **Start**. O painel mostra o log ao vivo.
6. Abra a porta UDP (27584 por padrão) no firewall do Windows e no roteador.

Para plugins, uma UI melhor e ferramentas de admin, experimente o [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes).

Para mais informações sobre hospedagem e para jogar, cheque nossa Wiki [aqui](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Home-pt-BR)!

## Desenvolvimento

- [Wiki](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Home-pt-BR)
- [Wiki em inglês](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki)
- [Como Compilar](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Como-Compilar)
- [Como Testar](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Como-Testar)
- [Documentação Estendida](docs/README.md)
- [Como Contribuir](CONTRIBUTING.md)

## Projetos Relacionados

| Projeto | Descrição |
| --- | --- |
| [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes) | Base de servidor com plugins e ferramentas de admin. |
| [SubVulpes Workshop](https://github.com/TheGreatVulpzin/SubVulpes-Workshop) | Plugins e mods para o SubVulpes. |
| [OverRosa](https://github.com/TheGreatVulpzin/OverRosa) | Client com recursos extras e assets personalizados. |

## Licença

O OpenSubRosa está licenciado sob a GNU General Public License v3.0. Veja [LICENSE](LICENSE) para detalhes.

## Aviso

O Sub Rosa foi criado pela Cryptic Sea. O OpenSubRosa e os projetos relacionados são não oficiais e feitos por fãs, com código descompilado do jogo original. A Cryptic Sea não endossa nem tem nada a ver com eles.

Porém, os downloads incluem arquivos originais do jogo. Eles pertencem à Cryptic Sea, e nossa licença não cobre esses arquivos.

## Aviso de IA

Este repositório foi criado com a ajuda do OpenAI Codex, Claude Code e DeepSeek Harness para o código, a decompilação e a instrumentação. Maaaaasss, eu tive que orientar bastante a caçamba da IA para fazer o que eu queria da forma que queria...
