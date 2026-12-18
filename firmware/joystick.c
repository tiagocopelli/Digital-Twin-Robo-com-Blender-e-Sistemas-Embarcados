#include "main.h"

// --- Definições Privadas do Módulo ---

#define JOY_VRX_PIN 27
#define JOY_VRY_PIN 26

// --- Implementação das Funções Públicas ---

void joystick_init(void) {
    adc_init();
    adc_gpio_init(JOY_VRX_PIN); // GP27
    adc_gpio_init(JOY_VRY_PIN); // GP26
}

void joystick_read(int16_t *x, int16_t *y) {
    // ADC0 é GP26, ADC1 é GP27
    // Seleciona o canal do ADC correspondente ao pino
    
    // Lê o eixo X
    adc_select_input(JOY_VRX_PIN - 26); 
    *x = adc_read(); // O valor é de 0 a 4095
    
    // Lê o eixo Y
    adc_select_input(JOY_VRY_PIN - 26);
    *y = adc_read(); // O valor é de 0 a 4095
}