// pcf8575.h
#ifndef PCF8575_H
#define PCF8575_H

#include "main.h"

// --- Protótipos das Funções Públicas ---

// Inicializa o que for necessário para o PCF8575 (opcional, mas bom para futuras expansões)
void pcf8575_init(void);

// Lê o estado dos 8 botões e retorna uma máscara de bits (1 = pressionado)
uint16_t pcf8575_read_buttons_mask(void);

#endif // PCF8575_H