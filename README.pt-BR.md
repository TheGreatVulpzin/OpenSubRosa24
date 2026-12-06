# OpenSubRosa

[![CI](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml/badge.svg)](https://github.com/TheGreatVulpzin/OpenSubRosa24/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/TheGreatVulpzin/OpenSubRosa24)](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
![Language: C](https://img.shields.io/badge/language-C-A8B9CC?logo=c&logoColor=white)
![Platform: Windows x86](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Decompiled with Ghidra](https://img.shields.io/badge/decompiled%20with-Ghidra-red)

**Português (BR)** | [English](README.md)

O jogo Sub Rosa 0.24, descompilado com o Ghidra e reescrito em C. É bit-exact em relação ao original em cada chamada gravada e compatível com os clients e servidores originais. Também inclui correções de segurança.

<!-- Imagem principal: docs/images/client-menu.png -->

## Início Rápido

### Jogar

1. Baixe o mais recente (`OpenSubRosa-client-<version>.zip`) em [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extraia o zip em uma pasta nova.
3. Abra `opensubrosa_client.exe`.
4. Entre em um servidor da lista.

O client nativo é praticamente igual ao jogo vanilla (o original) com algumas mudanças de qualidade de vida (QoL). Para mais recursos, recomendamos o [OverRosa](https://github.com/TheGreatVulpzin/OverRosa).

### Hospedar um Servidor

1. Baixe o mais recente (`OpenSubRosa-server-<version>.zip`) em [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases).
2. Extraia o zip em uma pasta nova.
3. Abra `opensubrosa_launcher.exe`.
4. Em **Server settings**, defina o nome do servidor, a porta e a senha de admin. Clique em **Save**.
5. Em **Server**, clique em **Start**. O painel mostra o log ao vivo.
6. Libere a porta UDP (27584 por padrão) no firewall do Windows e no roteador.

O servidor mantém o comportamento original. Para plugins e ferramentas de admin, use o [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes).

## Nossa Documentação

- [Wiki](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki/Home-pt-BR): rodar o jogo, hospedar um servidor, compilar e verificar o código.
- [Wiki em inglês](https://github.com/TheGreatVulpzin/OpenSubRosa24/wiki)
- [docs/](docs/README.md): como o jogo funciona. Somente em inglês.
- [Releases](https://github.com/TheGreatVulpzin/OpenSubRosa24/releases)

## Projetos Relacionados

- [SubVulpes](https://github.com/TheGreatVulpzin/SubVulpes): base de servidor com plugins e ferramentas de admin.
- [SubVulpes Workshop](https://github.com/TheGreatVulpzin/SubVulpes-Workshop): plugins e mods para o SubVulpes.
- [OverRosa](https://github.com/TheGreatVulpzin/OverRosa): client com recursos extras e assets personalizados.

## Contribuir

Relatos de bug e pull requests são bem-vindos. Leia o [CONTRIBUTING.md](CONTRIBUTING.md). Para problemas de segurança, leia o [SECURITY.md](SECURITY.md).

## Licença

O código escrito para este projeto está licenciado sob a GNU General Public License v3.0. Veja [LICENSE](LICENSE).

Esta licença cobre apenas o código escrito para este projeto.

Ela não cobre o jogo Sub Rosa, seus assets ou seus binários. Eles pertencem aos criadores originais.

## Aviso Legal

Sub Rosa pertence à Cryptic Sea. Este repositório não contém binários ou assets originais.
Você precisa da sua própria cópia do jogo para usar algumas ferramentas.
Este projeto não é feito pela Cryptic Sea nem afiliado a ela.

## Aviso de IA

Este repositório foi criado com a ajuda de OpenAI Codex, Claude Code e DeepSeek Harness para o código, a descompilação e a instrumentação. Apesar disso, tive que orientar muito a IA para fazer o que eu queria.
