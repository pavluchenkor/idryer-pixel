# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright 2026 Ruslan Pavluchenko
#
# Сторож перед сборкой: собранные библиотеки действительно знают про наши
# настройки памяти, а не только platformio.ini.
#
# Ловушка: библиотеки фреймворка с custom_sdkconfig собираются в общем
# core_dir (~/.platformio-pioarduino) — одни на все проекты машины. Платформа
# решает, пересобирать ли их, по контрольной сумме в sdkconfig.defaults
# проекта, а сами библиотеки не проверяет. Собрался соседний проект (iDryer
# Touch, Link) — библиотеки стали его, а сумма Pixel по-прежнему «сошлась».
# Тот же сторож — в idryer-touch/extra_scripts.
#
# Сверяем ровно те ключи, которые отвечают за память под TLS. Эталон берём из
# custom_sdkconfig, чтобы значения не разъезжались с platformio.ini.
Import("env")

from pathlib import Path

WATCHED = (
    "CONFIG_MBEDTLS_ASYMMETRIC_CONTENT_LEN",
    "CONFIG_MBEDTLS_SSL_IN_CONTENT_LEN",
    "CONFIG_MBEDTLS_SSL_OUT_CONTENT_LEN",
    "CONFIG_MBEDTLS_DYNAMIC_BUFFER",
    "CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM",
)


def parse(lines):
    """sdkconfig → {ключ: значение}. '# KEY is not set' тоже значение."""
    out = {}
    for raw in lines:
        line = raw.strip()
        if line.startswith("#") and line.endswith("is not set"):
            parts = line.split()
            if len(parts) >= 2:
                out[parts[1]] = "not set"
        elif line and not line.startswith("#") and "=" in line:
            key, _, value = line.partition("=")
            out[key.strip()] = value.strip()
    return out


# Нет sdkconfig.defaults — платформа и так пойдёт пересобирать библиотеки на
# этой же сборке, и ругаться не на что. Без этой проверки сторож останавливал
# бы ровно ту команду, которую сам же и советует.
defaults = Path(env.subst("$PROJECT_DIR")) / "sdkconfig.defaults"
if not defaults.is_file():
    Return()

wanted = parse(env.GetProjectOption("custom_sdkconfig", "").splitlines())
wanted = {k: v for k, v in wanted.items() if k in WATCHED}
if not wanted:
    Return()

libs_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32-libs")
if not libs_dir:
    Return()

sdkconfig = Path(libs_dir) / env.BoardConfig().get("build.mcu", "") / "sdkconfig"
if not sdkconfig.is_file():
    Return()

built = parse(sdkconfig.read_text(errors="replace").splitlines())
wrong = [(k, v, built.get(k, "отсутствует")) for k, v in wanted.items() if built.get(k) != v]

if wrong:
    # Не останавливаем сборку, а снимаем отметку «библиотеки уже собраны» —
    # дальше по ходу этого же прохода платформа увидит, что sdkconfig.defaults
    # нет, переустановит фреймворк и пересоберёт библиотеки под наш
    # custom_sdkconfig. Сборка станет длиннее на полторы-три минуты и пройдёт.
    #
    # Останавливать было бы честнее, но бесполезно: человеку всё равно пришлось
    # бы набрать ровно эти две команды, а узнавал бы он о беде не здесь, а через
    # час, когда устройство не привязалось.
    print("")
    print("=" * 72)
    print("Библиотеки собраны не с теми настройками памяти — пересобираю.")
    print("")
    for key, want, have in wrong:
        print("  %-42s %s → %s" % (key, want, have))
    print("")
    print("Так бывает, когда другой проект на этой машине собирался с тем же")
    print("core_dir: собранные библиотеки там одни на всех. С чужими буферами")
    print("прошивка встанет, но не привяжется к порталу — не хватит памяти на")
    print("рукопожатие (ALLOCFAIL size=16717 в логе устройства).")
    print("")
    print("Эта сборка будет дольше обычной на полторы-три минуты.")
    print("=" * 72)
    print("")
    defaults.unlink()
