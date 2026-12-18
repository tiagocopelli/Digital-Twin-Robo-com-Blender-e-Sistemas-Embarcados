#ifndef MPU6050_I2C_H
#define MPU6050_I2C_H


#include "main.h"


#define MPU6050_ADDR 0x68 // Endereço I2C do MPU6050
#define I2C0_SDA_PIN 0
#define I2C0_SCL_PIN 1

void mpu6050_init();
void mpu6050_reset();

//Protótipo  para ler os 6 eixos
void mpu6050_read_raw(int16_t *ax, int16_t *ay, int16_t *az, int16_t *gx, int16_t *gy, int16_t *gz);

#endif // MPU6050_I2C_H