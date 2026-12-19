# Firmware do braço robótico

A placa BitDogLab usa a Raspberry Pi Pico W. O projeto CMake indica Pico SDK 2.2.0 e FreeRTOS-Kernel V11.1.0. O aplicativo inicia sete tarefas e usa uma fila de dez comandos para os servos.

## Rede e compilação

Na montagem original, o notebook compartilha a conexão pelo hotspot móvel. O nome e a senha do hotspot são configurados localmente. O computador recebe o retorno do robô pela porta UDP 8889. A placa recebe comandos na 8888.

No PowerShell, partindo da raiz do projeto e usando um terminal com Pico SDK e ferramentas ARM configurados, prepare a dependência e o arquivo local. Se a pasta FreeRTOS-Kernel já existir, pule a clonagem.

```powershell
Set-Location firmware
if (-not (Test-Path FreeRTOS-Kernel)) {
    git clone --depth 1 --branch V11.1.0 https://github.com/FreeRTOS/FreeRTOS-Kernel.git FreeRTOS-Kernel
}
if (-not (Test-Path wifi_local.h)) {
    Copy-Item wifi_local.exemplo.h wifi_local.h
}
notepad wifi_local.h
```

Preencha WIFI_SSID e WIFI_PASSWORD na cópia local e salve. Mantenha o exemplo vazio. A configuração interrompe a compilação se o arquivo faltar ou os valores estiverem vazios.

```powershell
cmake -S . -B build -DPICO_BOARD=pico_w
cmake --build build
```

O arquivo de gravação esperado é build/bitdoglab.uf2. Não publique o UF2 ou a pasta de compilação. A imagem da placa contém os dados de conexão. Ao trocar a senha, recompile e grave a nova imagem. Confira o IP atribuído pelo hotspot e ajuste PICO_IP conforme o [guia do Blender](../docs/conexao.md).

## Interfaces identificadas no código

| Interface | Configuração |
| --- | --- |
| UART1 | GP8 TX, GP9 RX, 115200 baud |
| I²C0 | GP0 SDA, GP1 SCL, 400 kHz |
| PCA9685 | 0x40, canais 0 a 2 para as três juntas |
| PCF8575 | 0x27, botões físicos |
| MPU6050 | 0x68, controle gestual |

Na UART1, envie `STATUS` seguido apenas de retorno de carro (`CR`) para consultar ângulos, distância e estado do giroscópio. A tarefa também reconhece SET, GYRO_ON e GYRO_OFF. Os ângulos informados são estados do controlador, sem leitura de posição por encoder.

[Ver comandos UART e funcionamento das tarefas](../docs/arquitetura.md#consulta-por-uart1)

## Escopo

A configuração de rede foi separada do CMake. As rotinas de controle permanecem iguais às do arquivo recebido. A compilação completa para RP2040 e o ensaio com o braço físico ainda precisam ser repetidos.
