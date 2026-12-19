# Controle do braço com FreeRTOS

[Voltar ao projeto](../README.md) · [Conectar ao Blender](conexao.md) · [Código do controlador](../firmware/bitdoglab.c)

## Do comando ao movimento

A Pico W reúne as entradas de controle em uma fila. Cada mensagem contém os quatro ângulos e um indicador de origem. Uma única tarefa consome a fila e atualiza as saídas do PCA9685.

```mermaid
flowchart TD
    A["Blender • UDP 8888"] --> B["udp_recv_callback"]
    B --> Q["xServoUpdateQueue • 10 comandos"]
    C["Buttons • PCF8575"] --> Q
    D["Gyro • MPU6050"] --> Q
    E["UART • SET"] --> Q
    Q --> S["ServoCtrl"]
    S --> P["PCA9685 • canais 0 a 3"]
    S --> F{"Origem local e Blender online?"}
    F -->|Sim| R["FB para o Blender • UDP 8889"]
    S --> V["Solicitação de atualização do visor"]
```

Cada mensagem substitui o conjunto de ângulos anterior. Por exemplo, ao pressionar o botão que aumenta a junta 2, o controlador soma 5° ao segundo valor e copia os outros três. Se os valores iniciais forem 90°, 90°, 90° e 0°, o Blender recebe `FB:0,5,0,0` enquanto estiver online.

## Sete tarefas da aplicação

Os intervalos são os programados em [bitdoglab.c](../firmware/bitdoglab.c). A [configuração do FreeRTOS](../firmware/FreeRTOSConfig.h) define 1.000 ticks por segundo. As prioridades maiores têm precedência. Os períodos indicam a cadência pretendida, sem medir a latência de ponta a ponta.

| Tarefa | Prioridade | Período nominal | Trabalho executado |
| --- | ---: | ---: | --- |
| `ServoCtrl` | 4 | Por mensagem | Aguarda a fila, atualiza os ângulos e solicita a escrita no PCA9685. |
| `Network` | 3 | 10 ms | Executa `cyw43_arch_poll()` e verifica o tempo desde o último datagrama. |
| `UART` | 2 | 10 ms | Lê até um byte por ciclo e interpreta o comando ao encontrar o fim da linha. |
| `Buttons` | 2 | 50 ms | Verifica o botão A e, no modo manual, detecta novos pressionamentos no PCF8575. |
| `Gyro` | 2 | 500 ms | No modo gestual, estima a inclinação pelos dados do acelerômetro do MPU6050 e suaviza o comando. |
| `Distance` | 1 | 200 ms | Lê o VL53L0X e atualiza a distância se a leitura calibrada for válida e a diferença superar 5 mm. |
| `Display` | 1 | 100 ms | Verifica a sinalização `update_screen` antes de redesenhar o visor. |

Uma mudança de distância isolada não solicita a atualização do visor. A próxima atualização da tela usa o valor mais recente. A distância não integra a mensagem UDP de retorno.

## Controle manual e gestual

O botão A (GP5) alterna os modos com um intervalo de proteção de 500 ms. No modo gestual, a tarefa de botões deixa de consultar o PCF8575. Os comandos UDP e UART continuam disponíveis.

O firmware calcula dois valores suavizados, mas define `new_s2 = 90`. Ao gerar um comando gestual, varia a junta 1, envia a junta 2 para 90° e mantém as referências das juntas 3 e 4. No painel do Blender, 90° físicos correspondem a 0° relativos nas três primeiras juntas.

## Fila, mutexes e limites

- **Fila de comandos** — `xServoUpdateQueue` comporta dez estruturas `ServoCommand_t`. Os produtores não aguardam espaço e não verificam o resultado do envio. Se a fila estiver cheia, um comando pode ser perdido.
- **Dados dos servos** — `xServoDataMutex` protege a escrita dos quatro ângulos em `ServoCtrl`. Há leituras fora desse mutex em outras tarefas.
- **Barramento compartilhado** — `xI2CMutex` coordena as operações dos periféricos. A escrita no PCA9685 pode aguardar até 100 ms pelo mutex. Se o prazo expirar, o estado interno já terá sido atualizado.
- **Retorno ao Blender** — `FB` informa referências internas. O controlador não mede a posição de cada eixo por encoder. Receber um valor na cena não comprova que o servo chegou à posição.

## Consulta por UART1

A UART1 usa GP8 (TX), GP9 (RX), 115200 baud, 8 bits, sem paridade e um bit de parada. Configure o terminal para enviar somente retorno de carro (`CR`, byte `0x0D`). A rotina inclui o terminador na comparação de comandos textuais. Com `CRLF`, o segundo byte pode gerar uma resposta adicional de comando desconhecido.

| Comando | Resultado esperado |
| --- | --- |
| `STATUS` | Consulta ângulos absolutos, distância em milímetros e modo gestual. |
| `GYRO_ON` | Habilita o modo gestual. |
| `GYRO_OFF` | Retorna ao modo manual. |
| `SET:90,135,45,0` | Solicita o posicionamento dos quatro canais. A resposta `OK` indica que a tarefa reconheceu o formato. |

Para consultar o estado sem solicitar movimento, use `STATUS`. A UART não exige datagramas do Blender, mas o firmware tenta estabelecer a conexão Wi-Fi antes de iniciar o escalonador.
