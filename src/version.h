// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Ruslan Pavluchenko

#pragma once

// Версия прошивки — как у остальных продуктов iDryer. VERSION_SUFFIX задаёт
// extra_scripts/post_build.py у отладочной сборки (IDRYER_FLASHER_DEBUG=1):
// «-debug.<время>» — то же, что в имени сборки на портале.

#define VERSION_MAJOR 0
#define VERSION_MINOR 1
#define VERSION_PATCH 3

#ifndef VERSION_SUFFIX
#define VERSION_SUFFIX ""
#endif

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)
#define VERSION_STR STR(VERSION_MAJOR) "." STR(VERSION_MINOR) "." STR(VERSION_PATCH) VERSION_SUFFIX
