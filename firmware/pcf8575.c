#include "main.h"

#define I2C_PORT i2c0
#define PCF8575_ADDR 0x27

static uint16_t read_pcf8575_raw(void) {
    uint8_t buf[2] = {0xFF, 0xFF};
    int ret = i2c_read_blocking(I2C_PORT, PCF8575_ADDR, buf, 2, false);
    if (ret < 0) {
        printf("ERRO leitura PCF8575\n");
        return 0xFFFF;
    }

    // ⚠️ Em alguns módulos o byte alto e o baixo estão invertidos!
    uint16_t raw = ((uint16_t)buf[1] << 8) | buf[0];
    return raw;
}

void pcf8575_init(void) {
    uint8_t init_buf[2] = {0xFF, 0xFF};
    i2c_write_blocking(I2C_PORT, PCF8575_ADDR, init_buf, 2, false);
    printf("PCF8575 inicializado em 0x%02X\n", PCF8575_ADDR);
}

uint16_t pcf8575_read_buttons_mask(void) {
    uint16_t raw_data = read_pcf8575_raw();
    if (raw_data == 0xFFFF)
        return 0;

    uint16_t inverted = ~raw_data & 0xFFFF;

    // 🧩 Mapeamento corrigido (todos os 16 bits)
    uint16_t reordered_mask = 0;

    // Personalizados
    if (inverted & (1 << 7))  reordered_mask |= (1 << 0);   // GP07 -> Botão 1
    if (inverted & (1 << 4))  reordered_mask |= (1 << 1);   // GP04 -> Botão 2
    if (inverted & (1 << 5))  reordered_mask |= (1 << 2);   // GP05 -> Botão 3
    if (inverted & (1 << 6))  reordered_mask |= (1 << 3);   // GP06 -> Botão 4
    if (inverted & (1 << 2))  reordered_mask |= (1 << 4);   // GP02 -> Botão 5 
    if (inverted & (1 << 1))  reordered_mask |= (1 << 5);   // GP01 -> Botão 6
    if (inverted & (1 << 3))  reordered_mask |= (1 << 6);   // GP03 -> Botão 7
    if (inverted & (1 << 0))  reordered_mask |= (1 << 7);   // GP00 -> Botão 8
    if (inverted & (1 << 13)) reordered_mask |= (1 << 8);   // GP13 -> Botão 9 
    if (inverted & (1 << 10)) reordered_mask |= (1 << 9);   // GP10 -> Botão 10
    if (inverted & (1 << 12)) reordered_mask |= (1 << 10);  // GP12 -> Botão 11
    if (inverted & (1 << 11)) reordered_mask |= (1 << 11);  // GP11 -> Botão 12
    if (inverted & (1 << 8))  reordered_mask |= (1 << 12);  // GP08 -> Botão 13
    if (inverted & (1 << 9))  reordered_mask |= (1 << 13);  // GP09 -> Botão 14
    if (inverted & (1 << 14)) reordered_mask |= (1 << 14);  // GP14 -> Botão 15
    if (inverted & (1 << 15)) reordered_mask |= (1 << 15);  // GP15 -> Botão 16

    printf("PCF8575 RAW=0x%04X INV=0x%04X MASK=0x%04X\n", raw_data, inverted, reordered_mask);

    return reordered_mask;
}