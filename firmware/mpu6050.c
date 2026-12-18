#include "main.h" // Garante que você tem os includes de hardware

#define MPU6050_ADDR         0x68
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_PWR_MGMT_1   0x6B

// Inicializa o sensor MPU6050 e o barramento I2C
void mpu6050_init(void) {
  

    // Envia comando para sair do modo de sleep
    uint8_t reset[2] = {MPU6050_PWR_MGMT_1, 0x00};
    i2c_write_blocking(i2c0, MPU6050_ADDR, reset, 2, false);
}

// ✅ CORREÇÃO: Função atualizada para ler os 6 eixos (acelerômetro e giroscópio)
void mpu6050_read_raw(int16_t *ax, int16_t *ay, int16_t *az, 
                      int16_t *gx, int16_t *gy, int16_t *gz) {
    
    // Aloca um buffer de 14 bytes para ler todos os dados de uma vez
    uint8_t buffer[14];
    
    // Aponta para o primeiro registrador de dados (ACCEL_XOUT_H)
    uint8_t reg = MPU6050_ACCEL_XOUT_H;
    i2c_write_blocking(i2c0, MPU6050_ADDR, &reg, 1, true);
    
    // Lê os 14 bytes consecutivos
    i2c_read_blocking(i2c0, MPU6050_ADDR, buffer, 14, false);

    // Combina os bytes altos e baixos para cada eixo
    *ax = (int16_t)(buffer[0] << 8 | buffer[1]);
    *ay = (int16_t)(buffer[2] << 8 | buffer[3]);
    *az = (int16_t)(buffer[4] << 8 | buffer[5]);
    
    // Os bytes 6 e 7 são de temperatura, que vamos ignorar neste exemplo
    
    *gx = (int16_t)(buffer[8] << 8 | buffer[9]);
    *gy = (int16_t)(buffer[10] << 8 | buffer[11]);
    *gz = (int16_t)(buffer[12] << 8 | buffer[13]);
}

// Calcula a inclinação (ângulo) em relação ao eixo X
float mpu6050_get_inclination(int16_t ax, int16_t ay, int16_t az) {
    float ax_g = ax / 16384.0;
    float ay_g = ay / 16384.0;
    float az_g = az / 16384.0;
    
    return atan2(ay_g, sqrt(ax_g * ax_g + az_g * az_g)) * (180.0 / M_PI);
}