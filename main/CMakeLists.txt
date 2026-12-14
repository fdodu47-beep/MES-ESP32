# Board-abhängige Teile: ESP32-S3 mit ST7789 über SPI, ESP32-P4 (Waveshare 4,3") mit MIPI-DSI-Display und Touch
if(IDF_TARGET STREQUAL "esp32p4")
    # display_p4.c: Display/Touch; ui_lvgl.c + ui_fonts: Touch-Oberfläche mit LVGL (Phase 2)
    set(display_src "display_p4.c" "ui_lvgl.c" "ui_fonts/ui_font_16.c" "ui_fonts/ui_font_20.c" "ui_fonts/ui_font_20b.c"
                    "ui_fonts/ui_font_28b.c" "ui_fonts/ui_font_40b.c")
    set(board_requires "")
else()
    set(display_src "display.c")
    set(board_requires esp_driver_spi)
endif()

idf_component_register(
    SRCS "main.c" "synth.c" "eng_va.c" "eng_mono.c" "eng_acid.c" "eng_dco.c" "eng_fm.c" "eng_drum.c" "eng_str.c"
         "eng_wt.c" "eng_macro.c" "eng_pluck.c" "eng_organ.c" "eng_chip.c" "eng_amb.c" "eng_mod.c" "usb_audio_midi.c" "usb_descriptors.c"
         "presets.c" "presets_factory.c" "seq.c" "seq_factory.c" "patterns.c" "perf.c"
         "wifi.c" "web_server.c" "swarm.c" "swarm_proto.c"
         "gfx.c" "font_data.c" "panel_ui.c" "panel_task.c" "encoder8.c" ${display_src}
    INCLUDE_DIRS "."
    EMBED_FILES "web/index.html"
    REQUIRES usb esp_wifi esp_netif esp_event esp_http_server nvs_flash esp_driver_gpio esp_timer esp_app_format app_update mbedtls
             esp_driver_i2c esp_lcd ${board_requires}
)

# tusb_config.h aus diesem Verzeichnis an TinyUSB übergeben
idf_component_get_property(tusb_lib espressif__tinyusb COMPONENT_LIB)
target_include_directories(${tusb_lib} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

# Geschwindigkeit vor Größe für die DSP-Schleife. Die Rechen-Flags erlauben dem Compiler, Divisionen durch
# Konstanten als Multiplikation zu rechnen (eine Division ist auf dem ESP32-S3 ein Unterprogrammaufruf) und
# sparen den errno-Pfad der Mathe-Funktionen. Kein -ffinite-math-only: die NaN-Prüfungen bleiben wirksam.
set_source_files_properties(synth.c eng_va.c eng_mono.c eng_acid.c eng_dco.c eng_fm.c eng_drum.c eng_str.c
                            eng_wt.c eng_macro.c eng_pluck.c eng_organ.c eng_chip.c eng_amb.c eng_mod.c
                            PROPERTIES COMPILE_OPTIONS "-O2;-fno-math-errno;-freciprocal-math;-fno-signed-zeros;-fno-trapping-math")
