# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
#
# После сборки: публикация прошивки во флешер — только по явному флагу.
#   IDRYER_FLASHER_DEBUG=1    firmware/idryer-pixel/debug/<плата>/v<версия>-debug.<время>/
#                             для отправки на одно устройство (admin/firmware/debug).
#                             Суффикс «-debug.<время>» уходит и в прошивку (VERSION_SUFFIX
#                             в src/version.h): устройство сообщает ту же версию, что у сборки.
#   IDRYER_FLASHER_RELEASE=1  firmware/idryer-pixel/prod/<плата>/v<версия>/: ветка main,
#                             тег v<версия> на HEAD, чистое дерево, idryer-core по метке или локальный на чистом main.
# Веб-установщик (манифест, versions.json) не трогается: Pixel в нём нет.
# Путь к флешеру — IDRYER_FLASHER_PORTAL_PATH. Порядок: dev-docs/ota-debug.md.

import os
import re
import shutil
import subprocess
import time
from pathlib import Path

Import("env", "projenv")

GREEN = "\033[92m"
YELLOW = "\033[93m"
RESET = "\033[0m"

# Имя папки во флешере; productId на портале — с подчёркиванием (firmware_products в контракте).
PRODUCT_NAME = "idryer-pixel"

_env_name = env.subst("$PIOENV")
_build_dir = Path(env.subst("$BUILD_DIR"))
_proj_dir = Path(env.subst("$PROJECT_DIR"))
_boot_app0 = Path(env.subst("$PROJECT_PACKAGES_DIR")) / "framework-arduinoespressif32/tools/partitions/boot_app0.bin"


def _flag(name):
    return os.environ.get(name, "").strip().lower() in ("1", "true", "yes")


def _board_name():
    # Стендовые окружения отличаются только адресами портала, плата та же.
    for suffix in ("-local", "-prod"):
        if _env_name.endswith(suffix):
            return _env_name[: -len(suffix)]
    return _env_name


def _version():
    """M.m.p из src/version.h — как у остальных продуктов."""
    try:
        txt = (_proj_dir / "src" / "version.h").read_text(encoding="utf-8")
    except Exception:
        return "0.0.0"
    parts = [re.search(rf"#\s*define\s+VERSION_{k}\s+(\d+)", txt) for k in ("MAJOR", "MINOR", "PATCH")]
    return ".".join(m.group(1) for m in parts) if all(parts) else "0.0.0"


# Отладочная сборка: суффикс один на сборку — и в прошивке, и в имени папки.
_SUFFIX = ""
if _flag("IDRYER_FLASHER_DEBUG") and not _flag("IDRYER_FLASHER_RELEASE"):
    _SUFFIX = f"-debug.{time.strftime('%Y%m%d%H%M')}"
    projenv.Append(CPPDEFINES=[("VERSION_SUFFIX", env.StringifyMacro(_SUFFIX))])


def _git(cwd, *args):
    try:
        return subprocess.check_output(["git", *args], cwd=str(cwd), text=True,
                                       stderr=subprocess.DEVNULL).strip()
    except Exception:
        return None


def _dirty(cwd):
    out = _git(cwd, "status", "--porcelain", "--untracked-files=no")
    return out is None or bool(out)


def _release_problems(version):
    problems = []
    if _git(_proj_dir, "rev-parse", "--abbrev-ref", "HEAD") not in ("main", "master"):
        problems.append("ветка не main")
    tags = (_git(_proj_dir, "tag", "--points-at", "HEAD") or "").split()
    if f"v{version}" not in tags:
        problems.append(f"на HEAD нет тега v{version}")
    if _dirty(_proj_dir):
        problems.append("незакоммиченные изменения в idryer-pixel")
    core = (_proj_dir / "lib" / "idryer-core").resolve()
    if not core.exists():
        return problems  # ядро скачано по метке из platformio.ini
    if _git(core, "rev-parse", "--abbrev-ref", "HEAD") not in ("main", "master"):
        problems.append("idryer-core не на main")
    elif _dirty(core):
        problems.append("незакоммиченные изменения в idryer-core")
    return problems


def publish(source, target, env):
    debug, release = _flag("IDRYER_FLASHER_DEBUG"), _flag("IDRYER_FLASHER_RELEASE")
    if not debug and not release:
        return
    if debug and release:
        print(f"{YELLOW}[FLASHER] заданы и DEBUG, и RELEASE — пропуск{RESET}")
        return
    version = _version()
    if release:
        problems = _release_problems(version)
        if problems:
            print(f"{YELLOW}[FLASHER] релиз не опубликован: {'; '.join(problems)}{RESET}")
            return
    root = os.environ.get("IDRYER_FLASHER_PORTAL_PATH", "").strip()
    if not root or not os.path.isdir(root) or os.path.basename(root.rstrip(os.sep)) != "flasher-portal":
        print(f"{YELLOW}[FLASHER] IDRYER_FLASHER_PORTAL_PATH не указывает на папку flasher-portal — пропуск{RESET}")
        return

    slot = "debug" if debug else "prod"
    folder = f"v{version}{_SUFFIX}"
    dest = Path(root) / "firmware" / PRODUCT_NAME / slot / _board_name() / folder
    dest.mkdir(parents=True, exist_ok=True)
    for src in (_build_dir / "firmware.bin", _build_dir / "bootloader.bin",
                _build_dir / "partitions.bin", _boot_app0):
        if src.exists():
            shutil.copy2(src, dest / src.name)
        else:
            print(f"{YELLOW}[FLASHER] нет {src}{RESET}")
    print(f"{GREEN}[FLASHER] {slot}: {dest}{RESET}")


def check_size(source, target, env):
    """Останавливает сборку, если firmware.bin больше раздела приложения.

    PlatformIO сравнивает с разделом размер секций elf, а он меньше готового
    образа. Поэтому слишком большая прошивка собиралась без ошибки.
    """
    size = os.path.getsize(env.subst("$BUILD_DIR/firmware.bin"))
    limit = int(env.BoardConfig().get("upload.maximum_size"))
    if size > limit:
        print(f"ОШИБКА: firmware.bin {size} байт, раздел {limit} байт, лишних {size - limit}")
        return 1


# Проверка идёт первой: не поместившуюся прошивку не копируем и не публикуем.
env.AddPostAction("$BUILD_DIR/firmware.bin", check_size)
env.AddPostAction("$BUILD_DIR/firmware.bin", publish)
