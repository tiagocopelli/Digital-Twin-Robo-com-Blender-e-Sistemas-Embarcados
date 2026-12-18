#ifndef ST7920_SPI_H
#define ST7920_SPI_H

#include <stdint.h>
#include <stdbool.h>

void st7920_init(bool extended);
void st7920_clear(void);
void st7920_draw_string(int x, int y, const char* str);
void st7920_draw_pixel(uint8_t x, uint8_t y, bool set);
void st7920_show(void);

#endif // ST7920_SPI_H