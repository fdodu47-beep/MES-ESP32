/*
 * USB-Deskriptoren: Composite-Gerät
 *   Interface 0+1: UAC2 Audio (Stereo, 48 kHz, 16 Bit, Gerät → Rechner)
 *   Interface 2+3: USB-MIDI 1.0 (je ein Ein- und Ausgang)
 *
 * Hinweis: VID/PID unten sind Platzhalter für private Nutzung. Windows
 * speichert Deskriptoren pro VID/PID - nach Änderungen am Deskriptor die
 * PID hochzählen oder das Gerät im Geräte-Manager deinstallieren.
 */
#include <string.h>
#include <stdio.h>
#include "tusb.h"
#include "esp_mac.h"
#include "usb_audio_midi.h"

#define USB_VID 0xCafe
#define USB_PID 0x4A53
#define USB_BCD 0x0200

/* ------------------------------------------------------------------ */
/* Geräte-Deskriptor                                                   */
/* ------------------------------------------------------------------ */
static const tusb_desc_device_t s_desc_device = {
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,
    .bcdUSB             = USB_BCD,
    /* IAD-Composite-Gerät */
    .bDeviceClass       = TUSB_CLASS_MISC,
    .bDeviceSubClass    = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol    = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
#if TUD_OPT_HIGH_SPEED
    .bcdDevice          = 0x0200,   /* P4-Version (High-Speed) getrennt von der S3-Version, falls Windows Deskriptoren zwischenspeichert */
#else
    .bcdDevice          = 0x0100,
#endif
    .iManufacturer      = 0x01,
    .iProduct           = 0x02,
    .iSerialNumber      = 0x03,
    .bNumConfigurations = 0x01,
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&s_desc_device;
}

/* ------------------------------------------------------------------ */
/* Konfigurations-Deskriptor                                           */
/* ------------------------------------------------------------------ */
#define AUDIO_AC_TOTAL_LEN (TUD_AUDIO20_DESC_CLK_SRC_LEN + TUD_AUDIO20_DESC_INPUT_TERM_LEN + TUD_AUDIO20_DESC_OUTPUT_TERM_LEN)

#define AUDIO_FUNC_DESC_LEN (TUD_AUDIO20_DESC_IAD_LEN          \
    + TUD_AUDIO20_DESC_STD_AC_LEN + TUD_AUDIO20_DESC_CS_AC_LEN  \
    + AUDIO_AC_TOTAL_LEN                                        \
    + TUD_AUDIO20_DESC_STD_AS_LEN + TUD_AUDIO20_DESC_STD_AS_LEN \
    + TUD_AUDIO20_DESC_CS_AS_INT_LEN                            \
    + TUD_AUDIO20_DESC_TYPE_I_FORMAT_LEN                        \
    + TUD_AUDIO20_DESC_STD_AS_ISO_EP_LEN                        \
    + TUD_AUDIO20_DESC_CS_AS_ISO_EP_LEN)

#define MIDI_IAD_LEN 8
#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + AUDIO_FUNC_DESC_LEN + MIDI_IAD_LEN + TUD_MIDI_DESC_LEN)

#define STEREO_CFG (AUDIO20_CHANNEL_CONFIG_FRONT_LEFT | AUDIO20_CHANNEL_CONFIG_FRONT_RIGHT)

/* Ein Deskriptor für beide Geschwindigkeiten. Unterschiede:
 *   audio_interval: Full-Speed 1 = jede ms; High-Speed 4 = 2^(4-1) Mikroframes à 125 µs = ebenfalls jede ms,
 *                   damit Paketgröße (48 Stereo-Samples) und Takt des Audio-Tasks gleich bleiben
 *   midi_ep_size:   Bulk-Endpunkte Full-Speed 64 Byte, High-Speed 512 Byte (Pflicht laut USB 2.0) */
#define SYNTH_CONFIG_DESC(audio_interval, midi_ep_size)                                                                \
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, 100),                                           \
    /* ---------- UAC2: Synth als Stereo-Aufnahmequelle ---------- */                                                 \
    TUD_AUDIO20_DESC_IAD(ITF_NUM_AUDIO_CONTROL, 0x02, 0x00),                                                           \
    TUD_AUDIO20_DESC_STD_AC(ITF_NUM_AUDIO_CONTROL, 0x00, 0x04),                                                        \
    TUD_AUDIO20_DESC_CS_AC(0x0200, AUDIO20_FUNC_MICROPHONE, AUDIO_AC_TOTAL_LEN, 0x00),                                 \
    /* Fester interner 48-kHz-Takt, Frequenz und Gültigkeit lesbar */                                                 \
    TUD_AUDIO20_DESC_CLK_SRC(UAC2_ENTITY_CLOCK, AUDIO20_CLOCK_SOURCE_ATT_INT_FIX_CLK,                                  \
                             (AUDIO20_CTRL_R << AUDIO20_CLOCK_SOURCE_CTRL_CLK_FRQ_POS) |                               \
                             (AUDIO20_CTRL_R << AUDIO20_CLOCK_SOURCE_CTRL_CLK_VAL_POS),                                \
                             UAC2_ENTITY_INPUT_TERMINAL, 0x00),                                                        \
    /* Klangquelle (für den Rechner ein "Mikrofon" mit 2 Kanälen) */                                                  \
    TUD_AUDIO20_DESC_INPUT_TERM(UAC2_ENTITY_INPUT_TERMINAL, AUDIO_TERM_TYPE_IN_GENERIC_MIC,                            \
                                UAC2_ENTITY_OUTPUT_TERMINAL, UAC2_ENTITY_CLOCK,                                        \
                                SYNTH_USB_CHANNELS, STEREO_CFG, 0x00, 0x0000, 0x00),                                   \
    /* USB-Streaming-Ausgang Richtung Rechner */                                                                      \
    TUD_AUDIO20_DESC_OUTPUT_TERM(UAC2_ENTITY_OUTPUT_TERMINAL, AUDIO_TERM_TYPE_USB_STREAMING,                           \
                                 UAC2_ENTITY_INPUT_TERMINAL, UAC2_ENTITY_INPUT_TERMINAL,                               \
                                 UAC2_ENTITY_CLOCK, 0x0000, 0x00),                                                     \
    /* Streaming-Interface, Alt 0 = keine Bandbreite, Alt 1 = Audio läuft */                                          \
    TUD_AUDIO20_DESC_STD_AS_INT(ITF_NUM_AUDIO_STREAMING, 0x00, 0x00, 0x00),                                            \
    TUD_AUDIO20_DESC_STD_AS_INT(ITF_NUM_AUDIO_STREAMING, 0x01, 0x01, 0x00),                                            \
    TUD_AUDIO20_DESC_CS_AS_INT(UAC2_ENTITY_OUTPUT_TERMINAL, AUDIO20_CTRL_NONE, AUDIO20_FORMAT_TYPE_I,                  \
                               AUDIO20_DATA_FORMAT_TYPE_I_PCM, SYNTH_USB_CHANNELS, STEREO_CFG, 0x00),                  \
    TUD_AUDIO20_DESC_TYPE_I_FORMAT(SYNTH_USB_BYTES_PER_SAMPLE, SYNTH_USB_BYTES_PER_SAMPLE * 8),                        \
    TUD_AUDIO20_DESC_STD_AS_ISO_EP(EPNUM_AUDIO_IN,                                                                     \
                                   (uint8_t)(TUSB_XFER_ISOCHRONOUS | TUSB_ISO_EP_ATT_ASYNCHRONOUS | TUSB_ISO_EP_ATT_DATA), \
                                   CFG_TUD_AUDIO_EP_SZ_IN, (audio_interval)),                                          \
    TUD_AUDIO20_DESC_CS_AS_ISO_EP(AUDIO20_CS_AS_ISO_DATA_EP_ATT_NON_MAX_PACKETS_OK, AUDIO20_CTRL_NONE,                 \
                                  AUDIO20_CS_AS_ISO_DATA_EP_LOCK_DELAY_UNIT_UNDEFINED, 0x0000),                        \
    /* ---------- USB-MIDI (eigene IAD, damit Windows beide Funktionen sauber trennt) ---------- */                   \
    MIDI_IAD_LEN, TUSB_DESC_INTERFACE_ASSOCIATION, ITF_NUM_MIDI, 2,                                                    \
    TUSB_CLASS_AUDIO, AUDIO_SUBCLASS_CONTROL, 0x00, 0x00,                                                              \
    TUD_MIDI_DESCRIPTOR(ITF_NUM_MIDI, 0x05, EPNUM_MIDI_OUT, EPNUM_MIDI_IN, (midi_ep_size))

static const uint8_t s_desc_configuration[] = { SYNTH_CONFIG_DESC(0x01, 64) };
_Static_assert(sizeof(s_desc_configuration) == CONFIG_TOTAL_LEN, "Laenge des Konfigurations-Deskriptors stimmt nicht");

#if TUD_OPT_HIGH_SPEED
static const uint8_t s_desc_configuration_hs[] = { SYNTH_CONFIG_DESC(0x04, 512) };
_Static_assert(sizeof(s_desc_configuration_hs) == CONFIG_TOTAL_LEN, "Laenge des HS-Konfigurations-Deskriptors stimmt nicht");

/* Für High-Speed-Geräte Pflicht: beschreibt das Gerät, wie es bei der jeweils anderen Geschwindigkeit wäre */
static const tusb_desc_device_qualifier_t s_desc_qualifier = {
    .bLength            = sizeof(tusb_desc_device_qualifier_t),
    .bDescriptorType    = TUSB_DESC_DEVICE_QUALIFIER,
    .bcdUSB             = USB_BCD,
    .bDeviceClass       = TUSB_CLASS_MISC,
    .bDeviceSubClass    = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol    = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,
    .bNumConfigurations = 0x01,
    .bReserved          = 0x00,
};

uint8_t const *tud_descriptor_device_qualifier_cb(void)
{
    return (uint8_t const *)&s_desc_qualifier;
}

/* Konfiguration der jeweils anderen Geschwindigkeit, mit Typ "Other Speed Configuration" */
static uint8_t s_desc_other_speed[CONFIG_TOTAL_LEN];

uint8_t const *tud_descriptor_other_speed_configuration_cb(uint8_t index)
{
    (void)index;
    const uint8_t *src = (tud_speed_get() == TUSB_SPEED_HIGH) ? s_desc_configuration : s_desc_configuration_hs;
    memcpy(s_desc_other_speed, src, CONFIG_TOTAL_LEN);
    s_desc_other_speed[1] = TUSB_DESC_OTHER_SPEED_CONFIG;
    return s_desc_other_speed;
}
#endif

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
#if TUD_OPT_HIGH_SPEED
    if (tud_speed_get() == TUSB_SPEED_HIGH) return s_desc_configuration_hs;
#endif
    return s_desc_configuration;
}

/* ------------------------------------------------------------------ */
/* String-Deskriptoren                                                 */
/* ------------------------------------------------------------------ */
static char s_serial[13] = "000000000000";

static const char *s_strings[] = {
    (const char[]){0x09, 0x04},   /* 0: Sprache Englisch (0x0409) */
    "DIY",                        /* 1: Hersteller */
    "MES",                        /* 2: Produkt */
    s_serial,                     /* 3: Seriennummer (MAC) */
    "MES Audio",                  /* 4: Audio-Funktion */
    "MES MIDI",                   /* 5: MIDI-Funktion */
};

void usb_desc_init_serial(void)
{
    uint8_t mac[6] = {0};
#if CONFIG_IDF_TARGET_ESP32P4
    esp_read_mac(mac, ESP_MAC_BASE);       /* P4 hat kein eigenes WLAN, daher die Basis-MAC aus dem eFuse */
#else
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
#endif
    snprintf(s_serial, sizeof(s_serial), "%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static uint16_t s_str_buf[33];

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void)langid;
    size_t n;
    if (index == 0) {
        memcpy(&s_str_buf[1], s_strings[0], 2);
        n = 1;
    } else {
        if (index >= sizeof(s_strings) / sizeof(s_strings[0])) return NULL;
        const char *s = s_strings[index];
        n = strlen(s);
        if (n > 32) n = 32;
        for (size_t i = 0; i < n; i++) s_str_buf[1 + i] = (uint8_t)s[i];
    }
    s_str_buf[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2 * n + 2));
    return s_str_buf;
}
