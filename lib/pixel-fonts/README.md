# Шрифты

Пиксельные шрифты BUSY в формате GFX: один бит на пиксель, печатные
символы ASCII (32–126).

| Файл | Высота буквы | Высота строки |
| --- | --- | --- |
| `BusyTiny.h` | 4 | 6 |
| `BusyRegular5.h` | 5 | 9 |
| `BusyRegular7.h` | 7 | 11 |
| `BusyBold7.h` | 7 | 11 |
| `BusyCondensed7.h` | 7 | 11 |
| `BusySuperscript7.h` | 7 | 11 |
| `BusyRegular9.h` | 9 | 13 |
| `BusyBold10.h` | 10 | 14 |

Более крупные размеры получаются увеличением в целое число раз средствами
PixelKit (параметр `scale`): высота 14 — `BusyRegular7` вдвое, высота 20 —
`BusyBold10` вдвое.

## Происхождение и лицензия

© 2021 TakWolf ([Ark Pixel Font](https://ark-pixel-font.takwolf.com/)),
© 2024–2026 Flipper FZCO. Источник — прошивка
[BUSY Bar](https://github.com/busy-app/busybar-firmware), файлы
`assets/shared/fonts/ttf/busy_*.ttf`.

Лицензия — SIL Open Font License 1.1, текст в [`OFL-1.1.txt`](OFL-1.1.txt).

Изменения: файлы TTF преобразованы в заголовки GFX. `busy_tiny` — при размере
6 px, остальные — при 16 px.

## Пересоздание

Нужен FreeType.

```sh
g++ -std=c++17 make_gfx_fonts.cpp -o /tmp/make_gfx_fonts $(freetype-config --cflags --libs)
/tmp/make_gfx_fonts busy_regular_7px.ttf 16 BusyRegular7 > src/BusyRegular7.h
```
