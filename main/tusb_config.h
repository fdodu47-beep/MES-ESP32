/*
 * TinyUSB-Konfiguration (für espressif/tinyusb ~0.21)
 * USB-Composite-Gerät: UAC2-Stereo-Quelle (Synth → Rechner) + USB-MIDI 1.0
 */
#pragma once
#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CFG_TUSB_MCU
#error "CFG_TUSB_MCU fehlt - wird normalerweise von der Komponente espressif/tinyusb gesetzt"
#endif

/* --- Allgemein --- */
#define CFG_TUSB_OS             OPT_OS_FREERTOS
#define CFG_TUSB_OS_INC_PATH    freertos/
#ifndef CFG_TUSB_DEBUG
#define CFG_TUSB_DEBUG          0
#endif
#define CFG_TUD_ENABLED         1
#define CFG_TUD_ENDPOINT0_SIZE  64

#if CONFIG_IDF_TARGET_ESP32P4
/* ESP32-P4: High-Speed-Port (TinyUSB-Port 1 = OTG HS). Das Audio-Endpunkt-Intervall ist so gewählt,
 * dass auch bei High-Speed jede Millisekunde ein Paket mit 48 Stereo-Samples geht (wie beim S3). */
#define SYNTH_USB_RHPORT        1
#define CFG_TUD_MAX_SPEED       OPT_MODE_HIGH_SPEED
#else
#define SYNTH_USB_RHPORT        0
#define CFG_TUD_MAX_SPEED       OPT_MODE_FULL_SPEED
#endif

#define CFG_TUSB_MEM_SECTION
#define CFG_TUSB_MEM_ALIGN      __attribute__((aligned(4)))

/* --- Klassen --- */
#define CFG_TUD_CDC     0
#define CFG_TUD_MSC     0
#define CFG_TUD_HID     0
#define CFG_TUD_VENDOR  0
#define CFG_TUD_AUDIO   1
#define CFG_TUD_MIDI    1

/* --- MIDI --- */
#if CONFIG_IDF_TARGET_ESP32P4
/* High-Speed: Bulk-Endpunkte haben 512 Byte. Der Empfangspuffer muss mindestens ein ganzes Paket fassen,
 * sonst startet TinyUSB den Empfang nicht und die USB-Konfiguration schlägt fehl (Windows: Code 10). */
#define CFG_TUD_MIDI_RX_BUFSIZE 512
#define CFG_TUD_MIDI_TX_BUFSIZE 512
#define CFG_TUD_MIDI_RX_EPSIZE  512
#define CFG_TUD_MIDI_TX_EPSIZE  512
#else
#define CFG_TUD_MIDI_RX_BUFSIZE 128
#define CFG_TUD_MIDI_TX_BUFSIZE 128
#endif

/* --- Audio (UAC2, 48 kHz, 16 Bit, Stereo, nur IN = Gerät → Rechner) --- */
#define SYNTH_USB_SAMPLE_RATE       48000
#define SYNTH_USB_CHANNELS          2
#define SYNTH_USB_BYTES_PER_SAMPLE  2
#define SYNTH_USB_BYTES_PER_FRAME   (SYNTH_USB_CHANNELS * SYNTH_USB_BYTES_PER_SAMPLE)

/* Ein Full-Speed-Frame (1 ms) = 48 Stereo-Samples, +1 Reserve für die Flusskontrolle */
#define CFG_TUD_AUDIO_EP_SZ_IN      (((SYNTH_USB_SAMPLE_RATE / 1000) + 1) * SYNTH_USB_BYTES_PER_FRAME)

#define CFG_TUD_AUDIO_CTRL_BUF_SZ             64
#define CFG_TUD_AUDIO_ENABLE_EP_IN            1
#define CFG_TUD_AUDIO_ENABLE_EP_OUT           0
#define CFG_TUD_AUDIO_EP_IN_FLOW_CONTROL      1
#define CFG_TUD_AUDIO_FUNC_1_N_BYTES_PER_SAMPLE_TX  SYNTH_USB_BYTES_PER_SAMPLE
#define CFG_TUD_AUDIO_FUNC_1_N_CHANNELS_TX          SYNTH_USB_CHANNELS
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX           CFG_TUD_AUDIO_EP_SZ_IN
/* Software-FIFO: 16 Pakete ≈ 16 ms. Der Audio-Task hält ihn etwa halb voll (≈ 8 ms Latenz),
 * damit kurze Rechenspitzen (Stimmenwechsel, WLAN) nicht zu Aussetzern führen. */
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ        (16 * CFG_TUD_AUDIO_EP_SZ_IN)

#ifdef __cplusplus
}
#endif
