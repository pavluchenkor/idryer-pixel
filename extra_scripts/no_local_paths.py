# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
#
# Пути этого компьютера не попадают в прошивку: __FILE__ в сообщениях об
# ошибках начинается с packages/… или с папки проекта, а не с домашней папки.
Import("env")

env.Append(
    CCFLAGS=[
        "-fmacro-prefix-map=%s/=" % env.subst("$PROJECT_CORE_DIR"),
        "-fmacro-prefix-map=%s/=" % env.subst("$PROJECT_DIR"),
    ]
)
