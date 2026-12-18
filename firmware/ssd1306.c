#include "ssd1306.h"
#include <string.h>
#include <ctype.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "ssd1306_font.h"
#include <stdbool.h>
#include <stdlib.h>

#define I2C_PORT i2c1
#define PIN_SDA 14
#define PIN_SCL 15

#define SSD1306_HEIGHT 64
#define SSD1306_WIDTH 128
#define SSD1306_I2C_ADDR _u(0x3C)
#define SSD1306_I2C_CLK 400

// Comandos do datasheet
#define SSD1306_SET_MEM_MODE _u(0x20)
#define SSD1306_SET_VCOM_DESEL _u(0xDB)

#define SSD1306_PAGE_HEIGHT _u(8)
#define SSD1306_NUM_PAGES (SSD1306_HEIGHT / SSD1306_PAGE_HEIGHT)
#define SSD1306_BUF_LEN (SSD1306_NUM_PAGES * SSD1306_WIDTH)

static uint8_t frame_buffer[SSD1306_BUF_LEN];

static void ssd1306_send_cmd(uint8_t cmd) {
    uint8_t buf[2] = {0x80, cmd};
    i2c_write_blocking(I2C_PORT, SSD1306_I2C_ADDR, buf, 2, false);
}

static void ssd1306_send_buffer(uint8_t *buf, int len) {
    uint8_t *temp_buf = malloc(len + 1);
    temp_buf[0] = 0x40;
    memcpy(temp_buf + 1, buf, len);
    i2c_write_blocking(I2C_PORT, SSD1306_I2C_ADDR, temp_buf, len + 1, false);
    free(temp_buf);
}

static void set_pixel(int x, int y, bool on) {
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) return;
    int byte_idx = (y / 8) * SSD1306_WIDTH + x;
    uint8_t byte = frame_buffer[byte_idx];
    if (on) byte |= (1 << (y % 8));
    else byte &= ~(1 << (y % 8));
    frame_buffer[byte_idx] = byte;
}

static void write_char(int16_t x, int16_t y, char ch) {
    if (x > SSD1306_WIDTH - 8 || y > SSD1306_HEIGHT - 8) return;
    ch = toupper(ch);
    int font_idx = (ch >= 'A' && ch <= 'Z') ? (ch - 'A' + 1) : ((ch >= '0' && ch <= '9') ? (ch - '0' + 27) : 0);
    int fb_idx = (y / 8) * SSD1306_WIDTH + x;
    for (int i = 0; i < 8; i++) {
        frame_buffer[fb_idx++] = font[font_idx * 8 + i];
    }
}

void ssd1306_init(void) {
    i2c_init(I2C_PORT, SSD1306_I2C_CLK * 1000);
    gpio_set_function(PIN_SDA, GPIO_FUNC_I2C);
    gpio_set_function(PIN_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(PIN_SDA);
    gpio_pull_up(PIN_SCL);
    
    uint8_t cmds[] = {
        _u(0xAE), /* set display off */
        _u(0x20), _u(0x00), /* memory addressing mode */
        _u(0x40), /* set display start line */
        _u(0xA1), /* set segment re-map */
        _u(0xA8), _u(0x3F), /* set multiplex ratio (64-1=63) */
        _u(0xC8), /* set com output scan direction */
        _u(0xD3), _u(0x00), /* set display offset */
        _u(0xDA), _u(0x12), /* set com pins hardware configuration */
        _u(0xD5), _u(0x80), /* set display clock divide ratio */
        _u(0xD9), _u(0xF1), /* set pre-charge period */
        _u(0xDB), _u(0x30), /* set vcomh deselect level */
        _u(0x81), _u(0xFF), /* set contrast control */
        _u(0xA4), /* set entire display on to follow ram content */
        _u(0xA6), /* set normal (not inverted) display */
        _u(0x8D), _u(0x14), /* set charge pump */
        _u(0x2E), /* deactivate horizontal scrolling */
        _u(0xAF)  /* turn display on */
    };
    for(size_t i = 0; i < sizeof(cmds); ++i) ssd1306_send_cmd(cmds[i]);
}

void ssd1306_clear(void) {
    memset(frame_buffer, 0, SSD1306_BUF_LEN);
}

void ssd1306_show(void) {
    uint8_t cmds[] = {
        _u(0x21), 0, SSD1306_WIDTH - 1, // set column address
        _u(0x22), 0, 7 // set page address (0 a 7 para 64 pixels)
    };
    for(size_t i = 0; i < sizeof(cmds); ++i) ssd1306_send_cmd(cmds[i]);
    ssd1306_send_buffer(frame_buffer, SSD1306_BUF_LEN);
}

void ssd1306_draw_string(int16_t x, int16_t y, const char *str) {
    if (x > SSD1306_WIDTH - 8 || y > SSD1306_HEIGHT - 8) return;
    while (*str) {
        write_char(x, y, *str++);
        x += 8;
    }
}

void ssd1306_draw_line(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    for (;;) {
        set_pixel(x0, y0, true);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void ssd1306_invert(bool invert) {
    ssd1306_send_cmd(invert ? _u(0xA7) : _u(0xA6));
}

void ssd1306_draw_bitmap(const uint8_t *bitmap, int16_t x, int16_t y, int16_t width, int16_t height) {
    for (int16_t j = 0; j < height; j++) {
        for (int16_t i = 0; i < width; i++) {
            uint16_t byte_index = j * (width / 8) + i / 8;
            uint8_t byte = bitmap[byte_index];
            bool pixel = byte & (1 << (7 - (i % 8)));
            set_pixel(x + i, y + j, pixel);
        }
    }
}