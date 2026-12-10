#include <string.h>
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "encoder8.h"

static const char *TAG = "encoder8";
#define ADDR        0x41
#define REG_COUNTER 0x00
#define REG_BUTTON  0x50
#define REG_SWITCH  0x60
#define REG_LED     0x70
#define REG_FW      0xFE
#define TIMEOUT_MS  20

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;
static bool s_ok;

/* Wie die Original-Bibliothek: Register schreiben, Stopp, dann lesen */
static esp_err_t rd(uint8_t reg, uint8_t *buf, size_t n)
{
    esp_err_t e = i2c_master_transmit(s_dev, &reg, 1, TIMEOUT_MS);
    if (e != ESP_OK) return e;
    return i2c_master_receive(s_dev, buf, n, TIMEOUT_MS);
}

static esp_err_t wr(uint8_t reg, const uint8_t *buf, size_t n)
{
    uint8_t tmp[32];
    if (n > sizeof(tmp) - 1) return ESP_ERR_INVALID_SIZE;
    tmp[0] = reg;
    memcpy(tmp + 1, buf, n);
    return i2c_master_transmit(s_dev, tmp, n + 1, TIMEOUT_MS);
}

esp_err_t encoder8_init(int sda, int scl)
{
    i2c_master_bus_config_t bc = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda,
        .scl_io_num = scl,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    esp_err_t e = i2c_new_master_bus(&bc, &bus);
    if (e != ESP_OK) return e;
    e = encoder8_init_bus(bus);
    if (e == ESP_ERR_NOT_FOUND) ESP_LOGW(TAG, "(SDA=%d, SCL=%d)", sda, scl);
    return e;
}

esp_err_t encoder8_init_bus(i2c_master_bus_handle_t bus)
{
    if (!bus) return ESP_ERR_INVALID_ARG;
    s_bus = bus;
    if (i2c_master_probe(s_bus, ADDR, 50) != ESP_OK) {
        ESP_LOGW(TAG, "8Encoder nicht gefunden - Bedienung über Touch/Web/MIDI");
        return ESP_ERR_NOT_FOUND;
    }
    i2c_device_config_t dc = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = ADDR,
        .scl_speed_hz = 100000,
    };
    esp_err_t e = i2c_master_bus_add_device(s_bus, &dc, &s_dev);
    if (e != ESP_OK) return e;
    uint8_t fw = 0;
    rd(REG_FW, &fw, 1);
    s_ok = true;
    ESP_LOGI(TAG, "8Encoder gefunden, Firmware %u", fw);
    return ESP_OK;
}

bool encoder8_present(void) { return s_ok; }

esp_err_t encoder8_read_counters(int32_t out[8])
{
    for (int i = 0; i < 8; i++) {
        uint8_t b[4];
        esp_err_t e = rd(REG_COUNTER + i * 4, b, 4);
        if (e != ESP_OK) return e;
        out[i] = (int32_t)((uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24);
    }
    return ESP_OK;
}

esp_err_t encoder8_read_buttons(uint8_t out[8])
{
    for (int i = 0; i < 8; i++) {
        esp_err_t e = rd(REG_BUTTON + i, &out[i], 1);
        if (e != ESP_OK) return e;
    }
    return ESP_OK;
}

esp_err_t encoder8_read_switch(uint8_t *out) { return rd(REG_SWITCH, out, 1); }

esp_err_t encoder8_set_leds(const uint32_t rgb[9])
{
    uint8_t b[27];
    for (int i = 0; i < 9; i++) {
        b[i * 3]     = (rgb[i] >> 16) & 255;
        b[i * 3 + 1] = (rgb[i] >> 8) & 255;
        b[i * 3 + 2] = rgb[i] & 255;
    }
    return wr(REG_LED, b, sizeof(b));
}
