<!--
SPDX-FileCopyrightText: (C) 2026 osFree Project
SPDX-License-Identifier: BSD-3-Clause
-->
## osFree, Open Source OS/2 Clone

osFree(OS/3): The reincarnation of OS/2.


[![Windows build](https://github.com/osfree-project/osfree/actions/workflows/build_win.yml/badge.svg)](https://github.com/osfree-project/osfree/actions/workflows/build_win.yml) [![Linux build](https://github.com/osfree-project/osfree/actions/workflows/build_lnx.yml/badge.svg)](https://github.com/osfree-project/osfree/actions/workflows/build_lnx.yml) [![License](https://img.shields.io/badge/License-BSD--3--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause) [![Website](https://img.shields.io/badge/website-osfree.org-informational.svg)](http://www.osfree.org/) [![Last commit](https://img.shields.io/github/last-commit/osfree-project/osfree.svg)](https://github.com/osfree-project/osfree/commits) [![Contributors](https://img.shields.io/github/contributors/osfree-project/osfree.svg)](https://github.com/osfree-project/osfree/graphs/contributors) [![Issues](https://img.shields.io/github/issues/osfree-project/osfree.svg)](https://github.com/osfree-project/osfree/issues)

[English](#english) | [Русский](#русский)

## English

### Getting the source code

osFree sources consist of the main Git repository and several submodules.
The main git repo is osfree, and submodules are:

FamilyAPI, MacroLib, fat32, jfs, os3 and others.

Hence, you need to clone the main osfree repo first, and then
pull the submodules:

> git clone https://github.com/osfree-project/osfree.git

> git submodule update --init --recursive --remote

Update from repositories:

> git pull

> git submodule update --init --recursive --remote

### osFree build system

First, start %root%\\conf\\scripts\\_setup.{cmd|sh|bat}, to pull the build dependencies.
After finishing the script work, you can start build with _wcc.{sh|cmd}.

Under Windows host you can just execute _wcc.cmd from repository root. _setup.cmd will be executed automatically.

Note that _wcc.cmd autodetects OS (OS/2, win32 or win64).

Generally, we use .bat scripts specific for windows, .cmd specific to OS/2, and
.sh specific to UNIX/Linux.

---

## Русский

### Получение исходников

Исходные коды osFree состоят из главного Git-репозитория и нескольких
субмодулей. Главный репозиторий: osfree и субмодули: 

FamilyAPI, MacroLib, fat32, jfs, os3 и другие.

Поэтому нужно сначала скачать главный репозиторий osfree, и затем подтянуть 
субмодули:

> git clone https://github.com/osfree-project/osfree.git

> git submodule update --init --recursive --remote

Обновление кода из репозиториев:

> git pull

> git submodule update --init --recursive --remote

### Система сборки osFree

Сначала, запустите %root%\\conf\\scripts\\_setup.{cmd|sh|bat} с правами администратора, чтобы скачать необходимые
зависимости для сборки.

Запустите _wcc.{sh|cmd} для
сборки.

Под Windows можно просто запустить _wcc.cmd из корня репозитория. _setup.cmd запустится автоматически.

Замечание. _wcc.cmd автоопределяет ОС (OS/2, win32 или win64) автоматически.

В общем случае, скрипты с расширением .bat у нас обычно специфичны для windows хоста,
.cmd для OS/2 хоста, и .sh для UNIX/Linux хоста.


(c) osFree project, 2002-2026
http://www.osfree.org/
