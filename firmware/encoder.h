
#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"

// Configura os pinos GPIO para o encoder (CLK, DT, SW)
void encoder_init(void);

// Processa a leitura do encoder e do botão. Deve ser chamada no loop principal.
void encoder_process_tasks(void);

#endif // ENCODER_H