#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "angle8.h"

static const char *TAG = "angle8";
#define ADDR        0x43
#define REG_ADC12   0x00
#define REG_SWITCH  0x20
#define REG_LED     0x30
#define REG_FW      0xFE
#define REG_ADDR    0xFF
#define TIMEOUT_MS  20

static i2c_master_dev_handle_t s_dev;
static bool s_ok;

static esp_err_t rd(uint8_t reg, uint8_t *buf, size_t n)
{
    esp_err_t e = i2c_master_transmit(s_dev, &reg, 1, TIMEOUT_MS);
    if (e != ESP_OK) return e;
    return i2c_master_receive(s_dev, buf, n, TIMEOUT_MS);
}

static esp_err_t attach(i2c_master_bus_handle_t bus, uint8_t addr)
{
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = 100000,
    };
    return i2c_master_bus_add_device(bus, &dc, &s_dev);
}

/* Die 8Angle meldet in Register 0xFF ihre eigene I²C-Adresse (dort lässt sie sich auch umstellen) */
static bool is_angle8(uint8_t addr)
{
    uint8_t a = 0;
    return rd(REG_ADDR, &a, 1) == ESP_OK && a == addr;
}

esp_err_t angle8_init_bus(i2c_master_bus_handle_t bus)
{
    if (!bus) return ESP_ERR_INVALID_ARG;
    /* Alle antwortenden Adressen ins Log (Fehlersuche: liegt das Modul woanders?) */
    char list[200] = "";
    int n = 0, found = -1;
    uint8_t cand[16];
    int nc = 0;
    for (int a = 0x08; a <= 0x77; a++) {
        if (i2c_master_probe(bus, a, 20) != ESP_OK) continue;
        n += snprintf(list + n, sizeof(list) - n > 0 ? sizeof(list) - n : 0, " 0x%02X", a);
        if (n >= (int)sizeof(list)) n = sizeof(list) - 1;
        if (nc < (int)sizeof(cand)) cand[nc++] = (uint8_t)a;
    }
    ESP_LOGI(TAG, "I2C-Scan:%s", list[0] ? list : " keine Geräte");
    /* zuerst die Standardadresse, dann jede andere antwortende Adresse (außer Touch GT911 0x14/0x5D, 8Encoder 0x41) */
    for (int pass = 0; pass < 2 && found < 0; pass++) {
        for (int i = 0; i < nc && found < 0; i++) {
            uint8_t a = cand[i];
            if (pass == 0 ? a != ADDR : (a == ADDR || a == 0x14 || a == 0x5D || a == 0x41)) continue;
            if (attach(bus, a) != ESP_OK) continue;
            if (pass == 0 || is_angle8(a)) found = a;
            else { i2c_master_bus_rm_device(s_dev); s_dev = NULL; }
        }
    }
    if (found < 0) return ESP_ERR_NOT_FOUND;
    uint8_t fw = 0;
    rd(REG_FW, &fw, 1);
    s_ok = true;
    ESP_LOGI(TAG, "8Angle gefunden auf 0x%02X, Firmware %u", found, fw);
    return ESP_OK;
}

bool angle8_present(void) { return s_ok; }

esp_err_t angle8_read(uint16_t out[8])
{
    for (int i = 0; i < 8; i++) {
        uint8_t b[2];
        esp_err_t e = rd(REG_ADC12 + i * 2, b, 2);
        if (e != ESP_OK) return e;
        out[i] = (uint16_t)((b[0] | b[1] << 8) & 0x0FFF);
    }
    return ESP_OK;
}

esp_err_t angle8_read_switch(uint8_t *out) { return rd(REG_SWITCH, out, 1); }

esp_err_t angle8_set_led(int i, uint32_t rgb)
{
    if (i < 0 || i > 8) return ESP_ERR_INVALID_ARG;
    uint8_t b[5] = { (uint8_t)(REG_LED + i * 4), (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb, 100 };
    return i2c_master_transmit(s_dev, b, sizeof(b), TIMEOUT_MS);
}
