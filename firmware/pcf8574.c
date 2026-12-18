#include "main.h"


// --- Constantes e Variáveis Privadas do Módulo ---
#define I2C_PORT i2c0
#define PCF8574_ADDR 0x22

// O mapa do teclado é um detalhe de implementação, então fica "privado" aqui.
static const char matrix_keys[4][4] = {
    {'D','C','B','A'},
    {'#','9','6','3'},
    {'0','8','5','2'},
    {'*','7','4','1'},
};

// --- Implementação da Função Pública ---
char keypad_pcf8574_read_key(void) 
{
    uint8_t rows;

    // Varre as colunas (bits 4-7 como saída)
    for (int c = 0; c < 4; c++) {
        // Ativa uma coluna por vez, colocando seu pino em 0V
        uint8_t col_mask = ~(1 << (c + 4)); 
        if (i2c_write_blocking(I2C_PORT, PCF8574_ADDR, &col_mask, 1, false) < 0) {
            return '\0'; // Erro de comunicação
        }
        sleep_us(200); // Pequeno delay para estabilizar

        // Lê as linhas (bits 0-3 como entrada)
        if (i2c_read_blocking(I2C_PORT, PCF8574_ADDR, &rows, 1, false) < 0) {
            return '\0'; // Erro de comunicação
        }

        // Os pinos não pressionados estarão em 1 (pull-up interno do PCF8574)
        // Invertemos para que os pinos pressionados (em 0V) virem 1.
        rows = ~rows & 0x0F; 
        
        if (rows) { // Se alguma linha foi ativada (algum botão pressionado nesta coluna)
            for (int r = 0; r < 4; r++) {
                if ((rows >> r) & 1) {
                    // Botão encontrado!
                    // Reseta o PCF8574 para não interferir em outras leituras
                    uint8_t reset = 0xFF;
                    i2c_write_blocking(I2C_PORT, PCF8574_ADDR, &reset, 1, false);
                    return matrix_keys[r][c];
                }
            }
        }
    }

    // Nenhuma tecla foi pressionada, reseta o PCF8574
    uint8_t reset = 0xFF;
    i2c_write_blocking(I2C_PORT, PCF8574_ADDR, &reset, 1, false);
    return '\0';
}