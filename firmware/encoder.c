#include "main.h"

// --- Definições do Encoder ---
#define ENC_CLK_PIN 4
#define ENC_DT_PIN  8

static volatile int8_t encoder_delta = 0;

// Tabela de estados para quadratura do encoder
static const int8_t state_table[16] = {
    0, -1,  1,  0,
    1,  0,  0, -1,
   -1,  0,  0,  1,
    0,  1, -1,  0
};

// --- Inicialização do Encoder ---
void encoder_init(void) {
    gpio_init(ENC_CLK_PIN);
    gpio_set_dir(ENC_CLK_PIN, GPIO_IN);
    gpio_pull_up(ENC_CLK_PIN);

    gpio_init(ENC_DT_PIN);
    gpio_set_dir(ENC_DT_PIN, GPIO_IN);
    gpio_pull_up(ENC_DT_PIN);
}

// --- Leitura de rotação ---
static void read_encoder_rotation(void) {
    static uint8_t last_state = 0;
    int clk_now = gpio_get(ENC_CLK_PIN);
    int dt_now  = gpio_get(ENC_DT_PIN);

    uint8_t transition = (last_state << 2) | (clk_now << 1) | dt_now;
    int8_t result = state_table[transition & 0x0F];

    if (result != 0) encoder_delta += result;

    last_state = (clk_now << 1) | dt_now;
}

// --- Envio de Zoom ---
static void send_encoder_data(void) {
    if (encoder_delta != 0) {
        if (encoder_delta > 0) {
            printf("ZOOM:IN\n");
        } else {
            printf("ZOOM:OUT\n");
        }
        encoder_delta = 0;
    }
}

// --- Tarefa de processamento do encoder ---
void encoder_process_tasks(void) {
    read_encoder_rotation();
    send_encoder_data();
}