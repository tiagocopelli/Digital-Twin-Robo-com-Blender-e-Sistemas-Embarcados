# Gêmeo digital de um braço robótico no Blender

Ao mover um controle no Blender, o operador envia um novo ângulo ao braço físico. Ao pressionar um botão no BitControl, ele vê o movimento correspondente no modelo 3D. O sistema usa uma Raspberry Pi Pico W na placa BitDogLab, FreeRTOS e um complemento em Python para trocar comandos e estados por Wi-Fi.

Projeto final da Residência Tecnológica em Desenvolvimento de Software Embarcado — EmbarcaTech • Tiago Lauriano Copelli

![Demonstração do braço e do gêmeo digital](Demonstracao.gif)

[Relatório completo](Relatório%20Final.pdf) · [Guia de conexão](docs/conexao.md) · [Complemento](Add-On%20Blender%20Robo.zip) · [Cena 3D](Cena%20Blender.rar) · [Firmware e compilação](firmware/README.md) · [Código Python](complemento-blender/Robo/__init__.py)

## Como o braço e a cena se comunicam

[Arquitetura e sete tarefas do FreeRTOS](docs/arquitetura.md) · [Protocolo UDP e diagnóstico](docs/conexao.md#protocolo-udp)

```mermaid
flowchart TD
  A["Blender • painel Robô"] -->|"Comandos UDP • 8888"| B["Pico W • FreeRTOS"]
  B -->|"Comando local • retorno UDP 8889"| A
  C["BitControl • PCF8575"] --> B
  D["MPU6050 • inclinação"] --> B
  B --> E["PCA9685 • três servos"]
  F["VL53L0X • distância"] --> B
  B --> G["ST7920 • visor local"]
```

O firmware organiza a rede, os servos, o visor, os botões, o sensor de distância, o controle gestual e a UART em sete tarefas. Uma fila concentra comandos e os mutexes coordenam o acesso aos recursos compartilhados. O estado que o Blender recebe representa os ângulos informados pelo controlador. O projeto não documenta encoders para medir a posição mecânica real de cada junta.

| Montagem da bancada | Cena e painel do Blender |
| --- | --- |
| ![Braço e controle físico](docs/imagens/montagem.jpg) | ![Modelo com os controles de juntas](docs/imagens/blender.jpg) |

## Formas de controle

| Entrada | Comportamento |
| --- | --- |
| Painel Robô no Blender | Ajusta as três juntas e envia os ângulos à placa. |
| Botões do BitControl | Amarelo controla o servo 1, azul o 2 e vermelho o 3. O botão superior soma 5° e o inferior subtrai 5°. |
| Botão A da BitDogLab | Alterna os modos manual e gestual. Cada comando gestual varia o servo 1 e fixa o servo 2 em 90°. |
| UART | Permite consultar o estado e enviar comandos locais. Veja os [comandos da UART1](docs/arquitetura.md#consulta-por-uart1). |

A garra física não foi instalada e o teclado matricial não é usado nesta montagem. O protocolo mantém um quarto campo para a garra.

## Primeira conexão

1. Prepare a rede e compile o [firmware](firmware/README.md). Consulte o [guia de conexão](docs/conexao.md) antes de ativar o complemento. A abertura do canal UDP pode enviar um comando de posicionamento imediatamente.
2. Abra o arquivo `robo.blend` da cena. Confira o IP da placa no complemento e as portas de comunicação.
3. Habilite o complemento e abra a aba **Robô** no painel lateral da vista 3D. Confira no visor os estados de Wi-Fi e Blender.
4. Compare os valores do painel e do visor. O zero das juntas virtuais corresponde à referência central de 90° dos servos.

## Placas e fabricação

| Placa | Projeto EasyEDA | Arquivos de fabricação |
| --- | --- | --- |
| Botões BitControl | [Esquema e layout](Esquemático%20e%20Layout%20-%20BitControl.eprj) | [Gerber](Gerber_BitControl.zip) |
| Shield do display | [Esquema e layout](Esquemático%20e%20Layout%20-%20Shield%20Display.eprj) | [Gerber](Gerber_Shield_Display.zip) |

As fotografias e a captura da interface correspondem às figuras 16, 19 e 20 do relatório, páginas 27 e 28.
