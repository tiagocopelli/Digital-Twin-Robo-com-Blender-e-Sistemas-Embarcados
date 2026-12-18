//pcf8574.h
#ifndef KEYPAD_PCF8574_H
#define KEYPAD_PCF8574_H

#include "main.h"

// Retorna o caractere da tecla pressionada ('\0' se nenhuma tecla for pressionada).
char keypad_pcf8574_read_key(void);

#endif // PCF8574_H