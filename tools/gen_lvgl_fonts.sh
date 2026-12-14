#!/bin/sh
# Erzeugt die LVGL-Schriften der Touch-Oberfläche (ESP32-P4) aus DejaVu Sans (Bitstream Vera License).
# Zeichen: ASCII, Latin-1 (Umlaute, ß, °, ±, ×) sowie – … → ↔ ♪.
# Symbole (Play, Stop, Pfeile ...) kommen über die LVGL-Montserrat-Schrift gleicher Größe als Ersatzschrift.
# Aufruf: tools/gen_lvgl_fonts.sh  (braucht npx lv_font_conv und die DejaVu-Schriften)
set -e
R=/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
B=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf
RANGE="0x20-0x7E,0xA0-0xFF,0x2013,0x2026,0x2192,0x2194,0x266A"
OUT=main/ui_fonts
gen() { # name ttf size fallback
    npx lv_font_conv --font "$2" -r "$RANGE" --size "$3" --bpp 4 --format lvgl --no-compress \
        --lv-include lvgl.h --lv-font-name "$1" ${4:+--lv-fallback "$4"} -o "$OUT/$1.c"
}
gen ui_font_16  "$R" 16 lv_font_montserrat_16
gen ui_font_20  "$R" 20 lv_font_montserrat_20
gen ui_font_20b "$B" 20 lv_font_montserrat_20
gen ui_font_28b "$B" 28 lv_font_montserrat_28
gen ui_font_40b "$B" 40
