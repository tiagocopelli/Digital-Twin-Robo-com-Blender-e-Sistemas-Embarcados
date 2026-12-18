#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "pca9685.h"
#include "mpu6050.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"
#include "hardware/flash.h"
#include "hardware/sync.h"
#include "hardware/i2c.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "tusb.h"
#include "tusb_option.h"
#include "serial.h"
#include "st7920_spi.h"
#include "telaInicial.h"
#include "pcf8575.h"
#include "pcf8574.h"
#include "encoder.h"
#include "joystick.h"
#include "font5x7.h"
#include "ssd1306.h"
#include "logo_bitmap.h" // se você colocar o array em um arquivo separado
#include <math.h>
#include "vl53l0x.h"
#include "pico/cyw43_arch.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "lwip/ip_addr.h"
#include "hardware/pwm.h"
#include "hardware/structs/rosc.h"
#include <ctype.h>
#include "hardware/clocks.h" 
#include "pca9685.h"

// ---------- Protótipos de Funções ----------
void serial_write(const char* str);
char keypad_pcf8574_read_key(void);

// Botões 1-16 - Todos personalizáveis
#define BTN1_IDX  0   // GP00
#define BTN2_IDX  1   // GP01  
#define BTN3_IDX  2   // GP02
#define BTN4_IDX  3   // GP03
#define BTN5_IDX  4   // GP04
#define BTN6_IDX  5   // GP05
#define BTN7_IDX  6   // GP06
#define BTN8_IDX  7   // GP07
#define BTN9_IDX  8   // GP10
#define BTN10_IDX 9   // GP11
#define BTN11_IDX 10  // GP12
#define BTN12_IDX 11  // GP13
#define BTN13_IDX 12  // GP14
#define BTN14_IDX 13  // GP15
#define BTN15_IDX 14  // GP08 (se existir)
#define BTN16_IDX 15  // GP09 (se existir)

#define TOTAL_BUTTONS 16

// ---------- Configurações ----------
#define NUM_BUTTONS 16  // MUDAR PARA 16
#define NUM_PROFILES 3

// ---------- Protótipos ----------
void init_i2c_bus(void);
uint16_t pcf8575_read_buttons_mask(void);
void pcf8575_init(void);
char keypad_pcf8574_read_key(void);
void joystick_init(void);
void joystick_read(int16_t *x, int16_t *y);
void encoder_init(void);
void encoder_process_tasks(void);
void flash_init(void);
void flash_erase_profiles(void);
void st7920_init(bool graphics);
void st7920_clear(void);
void st7920_draw_string(int x, int y, const char *str);
void st7920_draw_pixel(uint8_t x, uint8_t y, bool on);
void st7920_show(void);
extern const unsigned char bitcontrol_splash_bitmap[];

#endif

