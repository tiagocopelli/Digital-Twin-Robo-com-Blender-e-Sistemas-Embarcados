#include "pca9685.h"
#include "pico/stdlib.h"
#include <math.h>

static i2c_inst_t *pca_i2c = NULL;

// Escrita simples I2C
static void pca9685_write(uint8_t reg, uint8_t data) {
    uint8_t buf[2] = {reg, data};
    i2c_write_blocking(pca_i2c, PCA9685_ADDR, buf, 2, false);
}

// Leitura simples I2C
static uint8_t pca9685_read(uint8_t reg) {
    uint8_t data;
    i2c_write_blocking(pca_i2c, PCA9685_ADDR, &reg, 1, true);
    i2c_read_blocking(pca_i2c, PCA9685_ADDR, &data, 1, false);
    return data;
}

bool pca9685_init(i2c_inst_t *i2c) {
    pca_i2c = i2c;

    // Reset MODE1
    pca9685_write(PCA9685_MODE1, 0x00);
    sleep_ms(10);

    // Configura frequência (50 Hz)
    float prescale_val = (25000000.0f / (4096.0f * PCA9685_SERVO_FREQ)) - 1.0f;
    uint8_t prescale = (uint8_t)floorf(prescale_val + 0.5f);

    uint8_t old_mode = pca9685_read(PCA9685_MODE1);
    uint8_t sleep_mode = (old_mode & 0x7F) | 0x10; // sleep
    pca9685_write(PCA9685_MODE1, sleep_mode);
    pca9685_write(PCA9685_PRESCALE, prescale);
    pca9685_write(PCA9685_MODE1, old_mode);
    sleep_ms(5);
    pca9685_write(PCA9685_MODE1, old_mode | 0xA1); // auto-increment + restart

    return true;
}

void pca9685_set_pwm(uint8_t channel, uint16_t on, uint16_t off) {
    uint8_t reg = PCA9685_LED0_ON_L + 4 * channel;
    uint8_t buf[5] = {
        reg,
        on & 0xFF,
        on >> 8,
        off & 0xFF,
        off >> 8
    };

    i2c_write_blocking(pca_i2c, PCA9685_ADDR, buf, 5, false);
}

void pca9685_set_servo_angle(uint8_t channel, float angle) {
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;

    // Servo típico: 0.5ms a 2.5ms em 20ms (50Hz)
    float pulse_ms = 0.5f + (angle / 180.0f) * 2.0f;
    uint16_t ticks = (uint16_t)((pulse_ms / 20.0f) * 4096.0f);

    pca9685_set_pwm(channel, 0, ticks);
}
