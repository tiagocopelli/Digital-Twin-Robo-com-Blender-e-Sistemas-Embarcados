// joystick.h
#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "main.h"

/**
 * @brief Inicializa os pinos do ADC para o joystick.
 */
void joystick_init(void);

/**
 * @brief Lê os valores crus dos eixos X e Y do joystick.
 * * @param x Ponteiro para a variável que receberá o valor do eixo X.
 * @param y Ponteiro para a variável que receberá o valor do eixo Y.
 */
void joystick_read(int16_t *x, int16_t *y);

#endif // JOYSTICK_H