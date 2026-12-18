#ifndef PCA9685_H
#define PCA9685_H

#include "hardware/i2c.h"
#include <stdint.h>
#include <stdbool.h>

#define PCA9685_ADDR 0x40

// Registradores
#define PCA9685_MODE1      0x00
#define PCA9685_PRESCALE   0xFE
#define PCA9685_LED0_ON_L  0x06

// Frequência típica para servo
#define PCA9685_SERVO_FREQ 50

// API pública
bool pca9685_init(i2c_inst_t *i2c);
void pca9685_set_pwm(uint8_t channel, uint16_t on, uint16_t off);
void pca9685_set_servo_angle(uint8_t channel, float angle);

#endif
