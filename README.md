<!--
SPDX-FileCopyrightText: (C) 2026 osFree Project
SPDX-License-Identifier: BSD-3-Clause
-->
## osFree, Open Source OS/2 Clone

osFree(OS/3): The reincarnation of OS/2.


[![Windows build](https://github.com/osfree-project/osfree/actions/workflows/build_win.yml/badge.svg)](https://github.com/osfree-project/osfree/actions/workflows/build_win.yml) [![Linux build](https://github.com/osfree-project/osfree/actions/workflows/build_lnx.yml/badge.svg)](https://github.com/osfree-project/osfree/actions/workflows/build_lnx.yml) [![License](https://img.shields.io/badge/License-BSD--3--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause) [![Website](https://img.shields.io/badge/website-osfree.org-informational.svg)](http://www.osfree.org/) [![Last commit](https://img.shields.io/github/last-commit/osfree-project/osfree.svg)](https://github.com/osfree-project/osfree/commits) [![Contributors](https://img.shields.io/github/contributors/osfree-project/osfree.svg)](https://github.com/osfree-project/osfree/graphs/contributors) [![Issues](https://img.shields.io/github/issues/osfree-project/osfree.svg)](https://github.com/osfree-project/osfree/issues)

[English](#english) | [Русский](#русский)

## English

### 📖 General Information

**osFree** is a Free and Open Source software operating system development project, aiming to eventually replace all OS/2 subsystems with open-source analogues.

Key project goals and features include:
- **Base Compatibility**: Aims for OS/2 Warp 4 (Merlin) as the base compatibility system, while also supporting features of newer OS/2 versions such as OS/2 Warp Server for e-business, eComStation, and ArcaOS.
- **Modern Architecture**: Involves rewriting not only user-level code but also OS/2 kernel components, leveraging modern microkernel technologies.
- **Open Collaboration**: The project reuses and integrates code from many existing open-source projects and welcomes new contributions, pull requests, and developers.

For more detailed documentation, whitepapers, and design concepts, please visit the [osFree Wiki](https://osfree.org/).

### 🧩 OS Personalities

A core concept of the osFree architecture is the implementation of OS/2-compatible execution environments (personalities) running in userspace on top of modern microkernels:
- **OS/2 Personality**: A set of services implementing the OS/2 API. It is actively being developed and ported to modern microkernel frameworks like **L4** (L4Env/L4Re) and **Genode**.
- **DOS Personality**: A modified, lightweight FreeDOS kernel adapted to run under the osFree Multi-Virtual Machine (MVM / OS/2 VDM). It uses the SVC API to call host services, providing a fast and compatible DOS environment without the overhead of a full standalone DOS filesystem stack.
- **Win16 Personality (osFree Janus)**: An open-source, compatible reimplementation of the classic 16-bit Microsoft Windows 3.0 environment (including KERNEL, GDI, USER, and drivers). It is designed to run both standalone on pure DOS and within an OS/2 Virtual DOS Machine (VDM) session.

### 📥 Getting the source code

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

### 📖 Общая информация о проекте

**osFree** — это свободный проект с открытым исходным кодом, целью которого является постепенная замена всех подсистем ОС OS/2 на открытые аналоги.

Ключевые цели и особенности проекта:
- **Базовая совместимость**: Проект ориентирован на OS/2 Warp 4 (Merlin) в качестве базовой системы совместимости, при этом поддерживает функции и более новых версий OS/2, таких как OS/2 Warp Server for e-business, eComStation и ArcaOS.
- **Современная архитектура**: Проект включает переписывание не только пользовательского кода, но и компонентов ядра OS/2 с опорой на современные микроядерные технологии.
- **Открытое сотрудничество**: Проект использует и интегрирует код из множества существующих открытых проектов и приветствует новые вклады, pull-запросы и новых разработчиков.

Более подробную документацию, технические описания и концепции разработки можно найти на [osFree Wiki](https://osfree.org/).

### 🧩 Индивидуальности

Ключевой концепцией архитектуры osFree является реализация индивидуальностей (personalities), работающих в пользовательском пространстве поверх современных микроядер:
- **OS/2**: Набор сервисов, реализующих API OS/2. В настоящее время активно разрабатывается и портируется на современные микроядерные фреймворки, такие как **L4** (L4Env/L4Re) и **Genode**.
- **DOS**: Модифицированное, облегченное ядро FreeDOS, адаптированное для работы в составе мульти-виртуальной машины osFree (MVM / VDM OS/2). Оно использует SVC API для вызова хост-сервисов, обеспечивая быструю и совместимую среду DOS без накладных расходов полноценного автономного стека файловой системы.
- **Win16 (osFree Janus)**: Полная открытая реализация классической 16-битной среды Microsoft Windows 3.0 (включая KERNEL, GDI, USER и драйверы). Она разработана для работы как автономно на «чистом» DOS, так и в рамках сессии виртуальной машины DOS (VDM) в OS/2.

### 📥 Получение исходников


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
