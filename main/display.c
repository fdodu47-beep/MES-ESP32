#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "display.h"

#if CONFIG_SYNTH_DISPLAY_ENABLE

static const char *TAG = "display";

#define W        240
#define H        CONFIG_SYNTH_DISPLAY_HEIGHT
#define LINES    24                       /* Zeilen pro DMA-Block */
#define SPI_HOST SPI2_HOST

static esp_lcd_panel_handle_t s_panel;
static SemaphoreHandle_t s_done;
static uint16_t *s_dma;
static bool s_ok;

static bool on_done(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *ev, void *ctx)
{
    (void)io; (void)ev; (void)ctx;
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_done, &woken);
    return woken == pdTRUE;
}

/* Drehung per Hardware (Spiegeln in X und Y im ST7789); user = Einstellung aus der Weboberfläche */
static void apply_rotation(bool user)
{
#if CONFIG_SYNTH_DISPLAY_ROTATE_180
    bool rot = !user;
#else
    bool rot = user;
#endif
    esp_lcd_panel_mirror(s_panel, rot, rot);
    /* ST7789 hat 320 Zeilen Speicher: bei 240x240 und 180° um 80 verschieben */
    esp_lcd_panel_set_gap(s_panel, 0, rot ? 320 - H : 0);
}

esp_err_t display_init(gfx_t *fb)
{
    /* Framebuffer bevorzugt im PSRAM */
    fb->w = W;
    fb->h = H;
    fb->px = heap_caps_malloc(W * H * 2, MALLOC_CAP_SPIRAM);
    if (!fb->px) fb->px = heap_caps_malloc(W * H * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    s_dma = heap_caps_malloc(W * LINES * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    s_done = xSemaphoreCreateBinary();
    if (!fb->px || !s_dma || !s_done) return ESP_ERR_NO_MEM;

    gpio_config_t bl = { .pin_bit_mask = 1ULL << CONFIG_SYNTH_DISPLAY_BL, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&bl);
    gpio_set_level(CONFIG_SYNTH_DISPLAY_BL, 0);

    spi_bus_config_t bus = {
        .mosi_io_num = CONFIG_SYNTH_DISPLAY_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = CONFIG_SYNTH_DISPLAY_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = W * LINES * 2 + 8,
    };
    esp_err_t e = spi_bus_initialize(SPI_HOST, &bus, SPI_DMA_CH_AUTO);
    if (e != ESP_OK) return e;

    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_io_spi_config_t ioc = {
        .dc_gpio_num = CONFIG_SYNTH_DISPLAY_DC,
        .cs_gpio_num = CONFIG_SYNTH_DISPLAY_CS,
        .pclk_hz = 40 * 1000 * 1000,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 4,
        .on_color_trans_done = on_done,
    };
    e = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI_HOST, &ioc, &io);
    if (e != ESP_OK) return e;

    esp_lcd_panel_dev_config_t pc = {
        .reset_gpio_num = CONFIG_SYNTH_DISPLAY_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    e = esp_lcd_new_panel_st7789(io, &pc, &s_panel);
    if (e != ESP_OK) return e;
    esp_lcd_panel_reset(s_panel);
    esp_lcd_panel_init(s_panel);
#if CONFIG_SYNTH_DISPLAY_INVERT
    esp_lcd_panel_invert_color(s_panel, true);       /* IPS-Module brauchen meist Invertierung */
#else
    esp_lcd_panel_invert_color(s_panel, false);
#endif
    apply_rotation(false);
    esp_lcd_panel_disp_on_off(s_panel, true);
    gpio_set_level(CONFIG_SYNTH_DISPLAY_BL, 1);
    s_ok = true;
    ESP_LOGI(TAG, "Display %dx%d bereit", W, H);
    return ESP_OK;
}

bool display_present(void) { return s_ok; }

esp_err_t display_flush(const gfx_t *fb)
{
    if (!s_ok) return ESP_ERR_INVALID_STATE;
    for (int y = 0; y < H; y += LINES) {
        int n = (H - y) < LINES ? (H - y) : LINES;
        const uint16_t *src = fb->px + y * W;
        for (int i = 0; i < W * n; i++) s_dma[i] = (uint16_t)((src[i] >> 8) | (src[i] << 8));   /* Big Endian */
        esp_lcd_panel_draw_bitmap(s_panel, 0, y, W, y + n, s_dma);
        xSemaphoreTake(s_done, pdMS_TO_TICKS(100));
    }
    return ESP_OK;
}

void display_set_flip(bool flip)
{
    if (!s_ok) return;
#if CONFIG_SYNTH_DISPLAY_INVERT
    esp_lcd_panel_invert_color(s_panel, !flip);
#else
    esp_lcd_panel_invert_color(s_panel, flip);
#endif
}

void display_set_rotate180(bool rot)
{
    if (s_ok) apply_rotation(rot);
}

#else  /* Display in menuconfig abgeschaltet */
void display_set_flip(bool flip) { (void)flip; }
void display_set_rotate180(bool rot) { (void)rot; }
esp_err_t display_init(gfx_t *fb) { (void)fb; return ESP_ERR_NOT_SUPPORTED; }
bool display_present(void) { return false; }
esp_err_t display_flush(const gfx_t *fb) { (void)fb; return ESP_ERR_NOT_SUPPORTED; }
#endif

/* Kein Touchscreen am ESP32-S3; der 8Encoder hat dort einen eigenen I²C-Bus */
void  display_touch_poll(void) {}
void *display_i2c_bus(void) { return NULL; }
