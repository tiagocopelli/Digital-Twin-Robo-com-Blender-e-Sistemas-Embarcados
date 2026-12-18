#include "main.h"

#define VL53L0X_ADDRESS 0x29
#define TIMEOUT_MS 500
#define DISTANCE_OFFSET_MM 55

static i2c_inst_t *i2c_port;

static void write_reg(uint8_t reg, uint8_t value) {
    uint8_t buf[2] = {reg, value};
    i2c_write_blocking(i2c_port, VL53L0X_ADDRESS, buf, 2, false);
}

static uint8_t read_reg(uint8_t reg) {
    uint8_t value;
    i2c_write_blocking(i2c_port, VL53L0X_ADDRESS, &reg, 1, true);
    i2c_read_blocking(i2c_port, VL53L0X_ADDRESS, &value, 1, false);
    return value;
}

static uint16_t read_reg16(uint8_t reg) {
    uint8_t buf[2];
    i2c_write_blocking(i2c_port, VL53L0X_ADDRESS, &reg, 1, true);
    i2c_read_blocking(i2c_port, VL53L0X_ADDRESS, buf, 2, false);
    return (buf[0] << 8) | buf[1];
}

bool vl53l0x_init(i2c_inst_t *i2c) {
    i2c_port = i2c;

    if (read_reg(0xC0) != 0xEE) return false;

    // Setup básico (não modo contínuo)
    write_reg(0x80, 0x01);
    write_reg(0xFF, 0x01);
    write_reg(0x00, 0x00);
    write_reg(0x91, 0x3C);
    write_reg(0x00, 0x01);
    write_reg(0xFF, 0x00);
    write_reg(0x80, 0x00);

    return true;
}

uint16_t vl53l0x_read_range(void) {
    write_reg(0x00, 0x01); // Inicia medição (single-shot)

    uint32_t start = to_ms_since_boot(get_absolute_time());
    while ((read_reg(0x14) & 0x01) == 0) {
        if (to_ms_since_boot(get_absolute_time()) - start > TIMEOUT_MS)
            return 0xFFFF;
        sleep_ms(1);
    }

    uint16_t distance = read_reg16(0x1E);
    write_reg(0x0B, 0x01); // limpa flag

    return distance;
}

uint16_t vl53l0x_calibrate_distance(uint16_t raw_distance) {
    if (raw_distance == 0xFFFF) return 0xFFFF;
    int32_t corrected = (int32_t)raw_distance - DISTANCE_OFFSET_MM;
    return corrected < 0 ? 0 : (uint16_t)corrected;
}