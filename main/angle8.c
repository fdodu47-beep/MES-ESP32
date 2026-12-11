#include <string.h>
#include "esp_log.h"
#include "angle8.h"

static const char *TAG = "angle8";
#define ADDR        0x43
#define REG_ADC12   0x00
#define REG_SWITCH  0x20
#define REG_LED     0x30
#define REG_FW      0xFE
#define TIMEOUT_MS  20

static i2c_master_dev_handle_t s_dev;
static bool s_ok;

static esp_err_t rd(uint8_t reg, uint8_t *buf, size_t n)
{
    esp_err_t e = i2c_master_transmit(s_dev, &reg, 1, TIMEOUT_MS);
    if (e != ESP_OK) return e;
    return i2c_master_receive(s_dev, buf, n, TIMEOUT_MS);
}

esp_err_t angle8_init_bus(i2c_master_bus_handle_t bus)
{
    if (!bus) return ESP_ERR_INVALID_ARG;
    if (i2c_master_probe(bus, ADDR, 50) != ESP_OK) return ESP_ERR_NOT_FOUND;
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = ADDR,
        .scl_speed_hz = 100000,
    };
    esp_err_t e = i2c_master_bus_add_device(bus, &dc, &s_dev);
    if (e != ESP_OK) return e;
    uint8_t fw = 0;
    rd(REG_FW, &fw, 1);
    s_ok = true;
    ESP_LOGI(TAG, "8Angle gefunden, Firmware %u", fw);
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
