#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>
#include <stdbool.h>

void ssd1306_init(void);
void ssd1306_clear(void);
void ssd1306_show(void);
void ssd1306_draw_string(int16_t x, int16_t y, const char *str);
void ssd1306_draw_line(int x0, int y0, int x1, int y1);
void ssd1306_invert(bool invert);
void ssd1306_draw_bitmap(const uint8_t *bitmap, int16_t x, int16_t y, int16_t width, int16_t height);

#endif