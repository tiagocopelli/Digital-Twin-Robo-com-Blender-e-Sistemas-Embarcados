// vl53l0x.h
#ifndef VL53L0X_H
#define VL53L0X_H

#include "main.h"

bool vl53l0x_init(i2c_inst_t *i2c);
uint16_t vl53l0x_read_range(void);
uint16_t vl53l0x_calibrate_distance(uint16_t raw_distance);

#endif