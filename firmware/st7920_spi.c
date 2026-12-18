#include "main.h"

//Anotação codigo funciona perfeitamente com o display ST7920 128x64
// em modo gráfico via SPI.

// --- PINOS ---
#define SPI_PORT    spi0
#define SPI_SCK_PIN 18    // Enable
#define SPI_MOSI_PIN 19   // R/W
#define SPI_CS_PIN  17   // RS
#define SPI_RST_PIN 20   //Reset

#define LCD_WIDTH 128
#define LCD_HEIGHT 64

static uint8_t frame_buffer[LCD_HEIGHT][LCD_WIDTH / 8];

static void st7920_send(uint8_t data, bool is_command) {
    uint8_t buffer[3];
    buffer[0] = 0b11111000;
    if (!is_command) {
        buffer[0] |= 0b00000010;
    }
    buffer[1] = data & 0xF0;
    buffer[2] = (data << 4) & 0xF0;

    gpio_put(SPI_CS_PIN, 1);
    sleep_us(1);
    spi_write_blocking(SPI_PORT, buffer, 3);
    sleep_us(1);
    gpio_put(SPI_CS_PIN, 0);
}

void st7920_send_cmd(uint8_t cmd) {
    st7920_send(cmd, true);
    sleep_us(100);
}

void st7920_init(bool rotate_180) {
    spi_init(SPI_PORT, 500 * 1000); // Velocidade segura de 500KHz
    gpio_set_function(SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(SPI_MOSI_PIN, GPIO_FUNC_SPI);
    gpio_init(SPI_CS_PIN);
    gpio_set_dir(SPI_CS_PIN, GPIO_OUT);
    gpio_put(SPI_CS_PIN, 0);
    gpio_init(SPI_RST_PIN);
    gpio_set_dir(SPI_RST_PIN, GPIO_OUT);
    gpio_put(SPI_RST_PIN, 1);
    sleep_ms(50);
    gpio_put(SPI_RST_PIN, 0);
    sleep_ms(10);
    gpio_put(SPI_RST_PIN, 1);
    sleep_ms(50);

    st7920_send_cmd(0x30);
    st7920_send_cmd(0x30);
    st7920_send_cmd(0x0C);
    st7920_clear();
    st7920_send_cmd(0x06);
    st7920_send_cmd(0x34);
    st7920_send_cmd(0x36);
}

void st7920_clear() {
    memset(frame_buffer, 0, sizeof(frame_buffer));
}

void st7920_draw_pixel(uint8_t x, uint8_t y, bool set) {
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
    uint8_t byte_x = x / 8;
    uint8_t bit_x = 7 - (x % 8);
    if (set) {
        frame_buffer[y][byte_x] |= (1 << bit_x);
    } else {
        frame_buffer[y][byte_x] &= ~(1 << bit_x);
    }
}

void st7920_show() {
    for (uint8_t y = 0; y < LCD_HEIGHT; y++) {
        uint8_t addr_y = y;
        uint8_t addr_x = 0;
        if (y >= 32) {
            addr_y -= 32;
            addr_x += 8;
        }
        st7920_send_cmd(0x80 + addr_y);
        st7920_send_cmd(0x80 + addr_x);
        for (uint8_t x_byte = 0; x_byte < (LCD_WIDTH / 8); x_byte++) {
            st7920_send(frame_buffer[y][x_byte], false);
        }
    }
}

void st7920_draw_char(int x, int y, char c) {
    if (c < ' ' || c > '_') return; // Limita à nossa fonte
    
    // Converte o caractere ASCII para o índice do nosso array de fonte
    int font_index = (c - ' ') * 5;

    for (int i = 0; i < 5; i++) { // Largura da fonte (5 colunas de pixels)
        uint8_t line = font[font_index + i];
        for (int j = 0; j < 8; j++) { // Altura da fonte (8 linhas de pixels)
            if ((line >> j) & 1) {
                st7920_draw_pixel(x + i, y + j, true);
            }
        }
    }
}

void st7920_draw_string(int x, int y, const char *text) {
    int current_x = x;
    while (*text) {
        st7920_draw_char(current_x, y, *text++);
        current_x += 6; // Avança 5 pixels do caractere + 1 de espaçamento
    }
}


void st7920_draw_line(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    for (;;) {
        st7920_draw_pixel(x0, y0, true);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}



void st7920_draw_rect(int x, int y, int width, int height) {
    st7920_draw_line(x, y, x + width, y);
    st7920_draw_line(x, y, x, y + height);
    st7920_draw_line(x + width, y, x + width, y + height);
    st7920_draw_line(x, y + height, x + width, y + height);
}
