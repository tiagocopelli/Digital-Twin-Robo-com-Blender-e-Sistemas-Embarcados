#include "wifi_local.h"
#include "main.h"

// --- Configuração UART ---
#define UART_ID uart1
#define UART_TX_PIN 8
#define UART_RX_PIN 9
#define UART_BAUD_RATE 115200

// Buffer para recepção UART
#define UART_BUFFER_SIZE 256
char uart_rx_buffer[UART_BUFFER_SIZE];
volatile uint16_t uart_rx_index = 0;

// --- Configuração dos Canais do PCA9685 ---
#define SERVO_CHANNEL_1 0
#define SERVO_CHANNEL_2 1
#define SERVO_CHANNEL_3 2
#define SERVO_CHANNEL_4 3
#define UDP_PORT 8888

// --- Variáveis Globais de Controle ---
volatile int servo1_angle = 90;
volatile int servo2_angle = 90;
volatile int servo3_angle = 90;
volatile int servo4_angle = 0;

volatile bool servo_update_pending = false;
volatile bool gyro_enabled = false;

volatile uint16_t distance_mm = 0;

// Flags de sincronização
volatile bool update_screen = true;
volatile bool new_udp_data = false;

bool wifi_connected = false;
bool blender_online = false;
absolute_time_t last_packet_time;

// Variáveis para Bidirecionalidade
ip_addr_t blender_ip;
u16_t blender_port = 8889;
struct udp_pcb *pcb_global;

#define SERVO_STEP 5
#define SERVO_MIN  0
#define SERVO_MAX  180
#define BLENDER_TIMEOUT_US 2000000
#define SCREEN_UPDATE_INTERVAL_MS 100

// ---------- Configurações I2C ----------
#define I2C_PORT i2c0
#define I2C_SDA_PIN 0
#define I2C_SCL_PIN 1
#define I2C_BAUDRATE 400000

#define GARRA_FECHADA 0
#define GARRA_ABERTA  90

#define BTN_GYRO 5

int16_t ax, ay, az, gx, gy, gz;

#define MPU_MAX_ANGLE 30.0f
#define MPU_UPDATE_INTERVAL_MS 500
#define GYRO_DEBOUNCE_MS 500
#define GYRO_THRESHOLD 500

// Variáveis para suavização
volatile float servo1_smooth = 90.0f;
volatile float servo2_smooth = 90.0f;
#define SMOOTH_FACTOR 0.15f

// Flag de segurança
volatile bool mpu_reading = false;

// ========== FREERTOS - HANDLES E SEMÁFOROS ==========
TaskHandle_t xTaskNetworkHandle = NULL;
TaskHandle_t xTaskServoControlHandle = NULL;
TaskHandle_t xTaskDisplayHandle = NULL;
TaskHandle_t xTaskGyroHandle = NULL;
TaskHandle_t xTaskDistanceHandle = NULL;
TaskHandle_t xTaskButtonHandle = NULL;
TaskHandle_t xTaskUARTHandle = NULL;

SemaphoreHandle_t xI2CMutex = NULL;
SemaphoreHandle_t xServoDataMutex = NULL;

QueueHandle_t xServoUpdateQueue = NULL;

// Estrutura para comandos de servo
typedef struct {
    int servo1;
    int servo2;
    int servo3;
    int servo4;
    bool from_network;
} ServoCommand_t;

// --- Funções Auxiliares ---

static inline int clamp_servo(int value) {
    if (value < SERVO_MIN) return SERVO_MIN;
    if (value > SERVO_MAX) return SERVO_MAX;
    return value;
}

// ========== FUNÇÕES UART ==========

void uart1_init_custom(void) {
    // Inicializa UART1
    uart_init(UART_ID, UART_BAUD_RATE);
    
    // Configura os pinos GPIO
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);
    
    // Configurações (8N1 é padrão)
    uart_set_format(UART_ID, 8, 1, UART_PARITY_NONE);
    
    // Habilita FIFO
    uart_set_fifo_enabled(UART_ID, true);
    
    printf("UART1 inicializado (TX=GPIO%d, RX=GPIO%d, %d baud)\n", 
           UART_TX_PIN, UART_RX_PIN, UART_BAUD_RATE);
}

void uart1_send_string(const char *str) {
    uart_puts(UART_ID, str);
}

bool uart1_read_byte(uint8_t *byte) {
    if (uart_is_readable(UART_ID)) {
        *byte = uart_getc(UART_ID);
        return true;
    }
    return false;
}

// ========================================

void servo_init_all(void) {
    if (xSemaphoreTake(xI2CMutex, portMAX_DELAY) == pdTRUE) {
        if (!pca9685_init(I2C_PORT)) {
            printf("ERRO CRITICO: PCA9685 nao respondeu no I2C!\n");
        } else {
            printf("PCA9685 OK.\n");
            pca9685_set_servo_angle(SERVO_CHANNEL_1, 90);
            pca9685_set_servo_angle(SERVO_CHANNEL_2, 90);
            pca9685_set_servo_angle(SERVO_CHANNEL_3, 90);
            pca9685_set_servo_angle(SERVO_CHANNEL_4, 0);
        }
        xSemaphoreGive(xI2CMutex);
    }
}

void update_hardware_servos() {
    if (xSemaphoreTake(xI2CMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        pca9685_set_servo_angle(SERVO_CHANNEL_1, (float)servo1_angle);
        pca9685_set_servo_angle(SERVO_CHANNEL_2, (float)servo2_angle);
        pca9685_set_servo_angle(SERVO_CHANNEL_3, (float)servo3_angle);
        pca9685_set_servo_angle(SERVO_CHANNEL_4, (float)servo4_angle);
        xSemaphoreGive(xI2CMutex);
    }
}

void send_status_to_blender() {
    if (!pcb_global) return;
    if (!blender_online) return;
    if (blender_port == 0) return;

    int v1 = servo1_angle - 90;
    int v2 = servo2_angle - 90;
    int v3 = servo3_angle - 90;
    int v4 = (servo4_angle >= 45) ? 1 : 0;

    char buffer[64];
    snprintf(buffer, sizeof(buffer), "FB:%d,%d,%d,%d", v1, v2, v3, v4);

    struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, strlen(buffer), PBUF_RAM);
    if (!p) return;

    memcpy(p->payload, buffer, strlen(buffer));
    udp_sendto(pcb_global, p, &blender_ip, blender_port);
    pbuf_free(p);
}

// --- Callback do Servidor UDP ---
void udp_recv_callback(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *addr, u16_t port) {
    if (!p) return;

    if (blender_port == 0 || !ip_addr_cmp(&blender_ip, addr)) {
        ip_addr_copy(blender_ip, *addr);
        blender_port = port;
        blender_online = true;
    }

    char buffer[100];
    uint16_t len = (p->len < sizeof(buffer) - 1) ? p->len : sizeof(buffer) - 1;
    memcpy(buffer, p->payload, len);
    buffer[len] = '\0';

    int a1, a2, a3, a4;
    if (sscanf(buffer, "S1:%d,S2:%d,S3:%d,S4:%d", &a1, &a2, &a3, &a4) == 4) {
        ServoCommand_t cmd = {
            .servo1 = a1,
            .servo2 = a2,
            .servo3 = a3,
            .servo4 = a4,
            .from_network = true
        };
        
        // Envia para a fila (não bloqueia em ISR)
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(xServoUpdateQueue, &cmd, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }

    last_packet_time = get_absolute_time();
    if (!blender_online) {
        blender_online = true;
        update_screen = true;
    }

    pbuf_free(p);
}

void display_update_servos() {
    if (xSemaphoreTake(xI2CMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        char line[22];

        st7920_clear();

        snprintf(line, sizeof(line), "    CONTROLE ROBO");
        st7920_draw_string(0, 0, line);

        if (wifi_connected) {
            snprintf(line, sizeof(line), "WIFI: ONLINE");
        } else {
            snprintf(line, sizeof(line), "WIFI: ERRO!");
        }
        st7920_draw_string(0, 8, line);

        if (blender_online) {
            snprintf(line, sizeof(line), "BLENDER: ONLINE");
        } else {
            snprintf(line, sizeof(line), "BLENDER: OFFLINE");
        }
        st7920_draw_string(0, 16, line);

        snprintf(line, sizeof(line), "--------------------");
        st7920_draw_string(0, 24, line);

        snprintf(line, sizeof(line), "S1:%3d S2:%3d", servo1_angle, servo2_angle);
        st7920_draw_string(0, 32, line);

        snprintf(line, sizeof(line), "S3:%3d S4:%3d", servo3_angle, servo4_angle);
        st7920_draw_string(0, 40, line);

        snprintf(line, sizeof(line), "DISTANCIA: %3d MM", distance_mm);
        st7920_draw_string(0, 48, line);

        snprintf(line, sizeof(line), "GIROSCOPIO: %s", gyro_enabled ? "ON" : "OFF");
        st7920_draw_string(0, 56, line);

        st7920_show();
        
        xSemaphoreGive(xI2CMutex);
    }
}

int angle_to_servo(float angle) {
    if (angle > MPU_MAX_ANGLE) angle = MPU_MAX_ANGLE;
    if (angle < -MPU_MAX_ANGLE) angle = -MPU_MAX_ANGLE;

    float normalized = (angle + MPU_MAX_ANGLE) / (2 * MPU_MAX_ANGLE);
    return clamp_servo((int)(normalized * 180));
}

// ========== FREERTOS TASKS ==========

// TASK 1: Rede (UDP + Wi-Fi polling)
void vTaskNetwork(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    while (1) {
        // Poll da pilha de rede
        cyw43_arch_poll();
        
        // Verifica timeout do Blender
        if (blender_online && absolute_time_diff_us(last_packet_time, get_absolute_time()) > BLENDER_TIMEOUT_US) {
            blender_online = false;
            update_screen = true;
        }
        
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10)); // 100Hz
    }
}

// TASK 2: Controle de Servos
void vTaskServoControl(void *pvParameters) {
    ServoCommand_t cmd;
    
    while (1) {
        // Aguarda comando da fila (blocking)
        if (xQueueReceive(xServoUpdateQueue, &cmd, portMAX_DELAY) == pdTRUE) {
            
            if (xSemaphoreTake(xServoDataMutex, portMAX_DELAY) == pdTRUE) {
                servo1_angle = cmd.servo1;
                servo2_angle = cmd.servo2;
                servo3_angle = cmd.servo3;
                servo4_angle = cmd.servo4;
                xSemaphoreGive(xServoDataMutex);
            }
            
            // Atualiza hardware
            update_hardware_servos();
            
            // Se veio da rede, não envia de volta
            if (!cmd.from_network) {
                send_status_to_blender();
            }
            
            update_screen = true;
        }
    }
}

// TASK 3: Display
void vTaskDisplay(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    while (1) {
        if (update_screen) {
            display_update_servos();
            update_screen = false;
        }
        
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(SCREEN_UPDATE_INTERVAL_MS));
    }
}

// TASK 4: Giroscópio
void vTaskGyro(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    while (1) {
        if (gyro_enabled && !mpu_reading) {
            
            if (xSemaphoreTake(xI2CMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                mpu_reading = true;
                
                mpu6050_read_raw(&ax, &ay, &az, &gx, &gy, &gz);
                
                xSemaphoreGive(xI2CMutex);
                
                // Filtra ruído
                if (abs(ax) >= GYRO_THRESHOLD || abs(ay) >= GYRO_THRESHOLD) {
                    float denom_x = sqrtf((float)(ax * ax + az * az));
                    float denom_y = sqrtf((float)(ay * ay + az * az));

                    if (denom_x > 100.0f && denom_y > 100.0f) {
                        float angle_x = atan2f((float)ay, denom_x) * (180.0f / M_PI);
                        float angle_y = atan2f((float)-ax, denom_y) * (180.0f / M_PI);

                        float target1 = (float)angle_to_servo(angle_x);
                        float target2 = (float)angle_to_servo(angle_y);

                        servo1_smooth += (target1 - servo1_smooth) * SMOOTH_FACTOR;
                        servo2_smooth += (target2 - servo2_smooth) * SMOOTH_FACTOR;

                        int new_s1 = (int)servo1_smooth;
                        int new_s2 = 90;

                        if (abs(new_s1 - servo1_angle) > 2 || abs(new_s2 - servo2_angle) > 2) {
                            ServoCommand_t cmd = {
                                .servo1 = new_s1,
                                .servo2 = new_s2,
                                .servo3 = servo3_angle,
                                .servo4 = servo4_angle,
                                .from_network = false
                            };
                            
                            xQueueSend(xServoUpdateQueue, &cmd, 0);
                        }
                    }
                }
                
                mpu_reading = false;
            }
        }
        
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(MPU_UPDATE_INTERVAL_MS));
    }
}

// TASK 5: Sensor de Distância
void vTaskDistance(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    while (1) {
        if (xSemaphoreTake(xI2CMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            uint16_t raw = vl53l0x_read_range();
            uint16_t calibrated = vl53l0x_calibrate_distance(raw);
            
            xSemaphoreGive(xI2CMutex);

            if (calibrated != 0xFFFF) {
                if (abs(distance_mm - calibrated) > 5) {
                    distance_mm = calibrated;
                    // update_screen = true; // Opcional
                }
            }
        }
        
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(200)); // 5Hz
    }
}

// TASK 6: Botões
void vTaskButtons(void *pvParameters) {
    static uint16_t last_mask = 0;
    static bool last_gyro_state = true;
    static TickType_t last_gyro_time = 0;
    
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    while (1) {
        // Processa botão do giroscópio
        bool current_gyro = gpio_get(BTN_GYRO);
        TickType_t current_time = xTaskGetTickCount();
        
        if (!current_gyro && last_gyro_state &&
            (current_time - last_gyro_time) > pdMS_TO_TICKS(GYRO_DEBOUNCE_MS)) {
            
            gyro_enabled = !gyro_enabled;
            
            if (gyro_enabled) {
                printf("🧭 GIROSCOPIO ATIVADO\n");
                servo1_smooth = (float)servo1_angle;
                servo2_smooth = (float)servo2_angle;
                mpu_reading = false;
            } else {
                printf("🔘 CONTROLE MANUAL ATIVADO\n");
            }
            
            update_screen = true;
            last_gyro_time = current_time;
        }
        
        last_gyro_state = current_gyro;
        
        // Processa botões do PCF8575 (apenas se giroscópio desativado)
        if (!gyro_enabled) {
            if (xSemaphoreTake(xI2CMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
                uint16_t mask = pcf8575_read_buttons_mask();
                xSemaphoreGive(xI2CMutex);
                
                uint16_t pressed = mask & ~last_mask;
                last_mask = mask;

                if (pressed != 0) {
                    bool changed = false;
                    int s1 = servo1_angle;
                    int s2 = servo2_angle;
                    int s3 = servo3_angle;
                    int s4 = servo4_angle;

                    if (pressed & (1 << 0)) { s1 += SERVO_STEP; changed = true; }
                    if (pressed & (1 << 3)) { s1 -= SERVO_STEP; changed = true; }
                    if (pressed & (1 << 1)) { s2 += SERVO_STEP; changed = true; }
                    if (pressed & (1 << 4)) { s2 -= SERVO_STEP; changed = true; }
                    if (pressed & (1 << 2)) { s3 += SERVO_STEP; changed = true; }
                    if (pressed & (1 << 5)) { s3 -= SERVO_STEP; changed = true; }
                    if (pressed & (1 << 6)) { s4 = GARRA_FECHADA; changed = true; }
                    if (pressed & (1 << 7)) { s4 = GARRA_ABERTA; changed = true; }

                    if (changed) {
                        ServoCommand_t cmd = {
                            .servo1 = clamp_servo(s1),
                            .servo2 = clamp_servo(s2),
                            .servo3 = clamp_servo(s3),
                            .servo4 = clamp_servo(s4),
                            .from_network = false
                        };
                        
                        xQueueSend(xServoUpdateQueue, &cmd, 0);
                    }
                }
            }
        }
        
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(50)); // 20Hz
    }
}

// TASK 7: UART - Comunicação Serial
void vTaskUART(void *pvParameters) {
    uint8_t byte;
    
    TickType_t xLastWakeTime = xTaskGetTickCount();
    
    uart1_send_string("Sistema iniciado via UART1\r\n");
    
    while (1) {
        // Verifica se há dados disponíveis
        if (uart1_read_byte(&byte)) {
            // Acumula em buffer até receber newline
            if (uart_rx_index < UART_BUFFER_SIZE - 1) {
                uart_rx_buffer[uart_rx_index++] = byte;
                
                // Comando completo recebido
                if (byte == '\n' || byte == '\r') {
                    uart_rx_buffer[uart_rx_index] = '\0';
                    
                    // Processa comando
                    if (strncmp(uart_rx_buffer, "SET:", 4) == 0) {
                        int s1, s2, s3, s4;
                        if (sscanf(uart_rx_buffer + 4, "%d,%d,%d,%d", &s1, &s2, &s3, &s4) == 4) {
                            ServoCommand_t cmd = {
                                .servo1 = clamp_servo(s1),
                                .servo2 = clamp_servo(s2),
                                .servo3 = clamp_servo(s3),
                                .servo4 = clamp_servo(s4),
                                .from_network = false
                            };
                            xQueueSend(xServoUpdateQueue, &cmd, 0);
                            uart1_send_string("OK\r\n");
                        } else {
                            uart1_send_string("ERROR: Invalid format\r\n");
                        }
                    }
                    else if (strcmp(uart_rx_buffer, "STATUS") == 0 || strcmp(uart_rx_buffer, "STATUS\r") == 0) {
                        char response[128];
                        snprintf(response, sizeof(response), 
                                 "S1:%d,S2:%d,S3:%d,S4:%d,DIST:%d,GYRO:%s\r\n",
                                 servo1_angle, servo2_angle, servo3_angle, 
                                 servo4_angle, distance_mm, gyro_enabled ? "ON" : "OFF");
                        uart1_send_string(response);
                    }
                    else if (strcmp(uart_rx_buffer, "GYRO_ON") == 0 || strcmp(uart_rx_buffer, "GYRO_ON\r") == 0) {
                        gyro_enabled = true;
                        update_screen = true;
                        uart1_send_string("Gyro enabled\r\n");
                    }
                    else if (strcmp(uart_rx_buffer, "GYRO_OFF") == 0 || strcmp(uart_rx_buffer, "GYRO_OFF\r") == 0) {
                        gyro_enabled = false;
                        update_screen = true;
                        uart1_send_string("Gyro disabled\r\n");
                    }
                    else {
                        uart1_send_string("ERROR: Unknown command\r\n");
                    }
                    
                    uart_rx_index = 0;
                }
            } else {
                // Buffer overflow - reseta
                uart_rx_index = 0;
                uart1_send_string("ERROR: Buffer overflow\r\n");
            }
        }
        
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10)); // 100Hz
    }
}

// --- Função Principal ---
int main() {
    stdio_init_all();
    sleep_ms(100);
    
    printf("\n========== INICIANDO SISTEMA COM FREERTOS ==========\n");
    
    // Inicialização do Hardware I2C
    i2c_init(I2C_PORT, I2C_BAUDRATE);
    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA_PIN);
    gpio_pull_up(I2C_SCL_PIN);
    
    // Inicializa UART1 nos pinos 8 e 9
    uart1_init_custom();
    
    // Cria Mutex e Fila ANTES de inicializar periféricos
    xI2CMutex = xSemaphoreCreateMutex();
    xServoDataMutex = xSemaphoreCreateMutex();
    xServoUpdateQueue = xQueueCreate(10, sizeof(ServoCommand_t));
    
    if (xI2CMutex == NULL || xServoDataMutex == NULL || xServoUpdateQueue == NULL) {
        printf("ERRO: Falha ao criar mutex/fila!\n");
        while (1) tight_loop_contents();
    }
    
    // Inicializa periféricos I2C
    pcf8575_init();
    mpu6050_init();
    printf("MPU6050 inicializado\n");

    if (!vl53l0x_init(I2C_PORT)) {
        printf("Aviso: VL53L0X nao encontrado ou erro.\n");
    } else {
        printf("VL53L0X OK.\n");
    }

    gpio_init(BTN_GYRO);
    gpio_set_dir(BTN_GYRO, GPIO_IN);
    gpio_pull_up(BTN_GYRO);

    // Displays
    ssd1306_init();
    ssd1306_clear();
    ssd1306_draw_bitmap(logo_bitmap, 0, 0, 128, 64);
    ssd1306_show();

    st7920_init(false);
    st7920_clear();
    st7920_draw_string(0, 0, "INICIANDO FREERTOS...");
    st7920_show();
    
    // Servos
    servo_init_all();

    // Wi-Fi
    printf("Conectando Wi-Fi...\n");
    if (cyw43_arch_init()) {
        printf("Falha init Wi-Fi\n");
        wifi_connected = false;
    } else {
        cyw43_arch_enable_sta_mode();
        if (cyw43_arch_wifi_connect_blocking(WIFI_SSID, WIFI_PASSWORD, CYW43_AUTH_WPA2_AES_PSK)) {
            printf("Falha conexao Wi-Fi\n");
            wifi_connected = false;
        } else {
            printf("Wi-Fi Conectado: %s\n", ip4addr_ntoa(netif_ip4_addr(netif_default)));
            wifi_connected = true;
        }
    }

    // UDP
    struct udp_pcb *pcb = udp_new();
    if (pcb) {
        udp_bind(pcb, IP_ADDR_ANY, UDP_PORT);
        udp_recv(pcb, udp_recv_callback, NULL);
        pcb_global = pcb;
        printf("UDP OK na porta %d\n", UDP_PORT);
    }

    blender_online = false;
    update_screen = true;
    last_packet_time = get_absolute_time();

    // ========== CRIAÇÃO DAS TASKS ==========
    printf("Criando tasks do FreeRTOS...\n");
    
    xTaskCreate(vTaskNetwork, "Network", 512, NULL, 3, &xTaskNetworkHandle);
    xTaskCreate(vTaskServoControl, "ServoCtrl", 512, NULL, 4, &xTaskServoControlHandle);
    xTaskCreate(vTaskDisplay, "Display", 512, NULL, 1, &xTaskDisplayHandle);
    xTaskCreate(vTaskGyro, "Gyro", 512, NULL, 2, &xTaskGyroHandle);
    xTaskCreate(vTaskDistance, "Distance", 256, NULL, 1, &xTaskDistanceHandle);
    xTaskCreate(vTaskButtons, "Buttons", 256, NULL, 2, &xTaskButtonHandle);
    xTaskCreate(vTaskUART, "UART", 256, NULL, 2, &xTaskUARTHandle);
    
    printf("Iniciando scheduler do FreeRTOS...\n");
    
    // Inicia o scheduler (nunca retorna)
    vTaskStartScheduler();
    
    // Nunca deve chegar aqui
    printf("ERRO: Scheduler do FreeRTOS falhou!\n");
    while (1) tight_loop_contents();
}