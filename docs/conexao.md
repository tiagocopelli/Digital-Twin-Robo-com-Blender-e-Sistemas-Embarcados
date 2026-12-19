# Conexão entre o Blender e a Pico W

## Antes de habilitar o complemento

O complemento tenta abrir a porta UDP durante a ativação. Se conseguir, envia imediatamente `S1:90,S2:90,S3:90,S4:0`. Faça a primeira conferência de rede com os atuadores desenergizados. O estado da conexão no painel indica a abertura do canal local. Confira também o retorno da placa.

1. Extraia a cena de `Cena Blender.rar` e abra `robo.blend`. Os nomes dos objetos precisam ser `Junta1`, `Junta2` e `Junta3`.
2. Identifique o endereço IPv4 da Pico W na rede local. O complemento traz um endereço fixo de exemplo. Se for diferente, extraia o ZIP e ajuste `PICO_IP` em `Robo/udp_handler/udp_handler.py`. Compacte novamente a pasta Robo de modo que `Robo/__init__.py` fique dentro do ZIP.
3. Verifique se a porta UDP 8889 está livre no computador e se a placa escuta na 8888. O complemento declara Blender 3.0.0 nos metadados. A compatibilidade com outras versões precisa ser verificada.
4. Nas preferências do Blender, instale o ZIP do complemento pelo disco e habilite-o. Na vista 3D, pressione N e escolha **Robô**. Use **Conectar** caso o canal esteja fechado.
5. Confira o visor e o console do Blender. Ao terminar, use **Desconectar**.

![Visor com Wi-Fi e Blender online, ângulos e distância](imagens/display.jpg)

## Protocolo UDP

O [módulo UDP](../complemento-blender/Robo/udp_handler/udp_handler.py) usa mensagens de texto em UTF-8, uma por datagrama. O complemento abre a porta 8889 no computador e usa o mesmo socket para enviar e receber.

| Direção | Destino UDP | Exemplo |
| --- | --- | --- |
| Blender → Pico W | Porta 8888 da placa | `S1:90,S2:135,S3:45,S4:0` |
| Pico W → Blender | Porta 8889 do computador | `FB:0,45,-45,0` |

O painel usa ângulos relativos de −90° a +90° nas três juntas. O envio soma 90° a cada ângulo. Assim, +45° na junta 2 corresponde a 135° no comando. No retorno, os três primeiros campos já são relativos. O quarto campo foi mantido em zero neste exemplo porque a montagem não utiliza garra física.

### Quando esperar uma resposta

As duas linhas da tabela representam **eventos independentes**. Quando o Blender envia um comando, a Pico W atualiza as referências sem devolver um eco. O firmware envia `FB` quando processa um comando local dos botões, do controle gestual ou da UART e considera o Blender online. O quarto valor de retorno é 1 a partir de 45° no canal 4 e 0 abaixo desse limiar.

O [complemento](../complemento-blender/Robo/__init__.py) consulta o socket a cada 50 ms e reenvia as referências do painel aproximadamente a cada segundo. Esse reenvio inclui os ângulos, portanto pode substituir um ajuste local se o painel não tiver recebido a atualização. Ao aplicar um retorno da placa, o complemento evita o reenvio imediato pela interface.

### Perda de comunicação

Após mais de dois segundos sem receber datagramas, a tarefa de rede marca o Blender como offline e solicita uma atualização da tela. Essa mudança não desliga os servos nem centraliza o braço. O indicador volta a ficar online ao receber outro datagrama, mesmo que a mensagem não contenha um comando válido.

O firmware registra o IP e a porta de origem quando o IP do remetente muda ou a porta armazenada está zerada. Se o computador mantiver o IP e mudar apenas a porta de origem, o retorno poderá continuar indo para a porta anterior. Mantenha a porta 8889 no complemento.

Veja também o [fluxo de comandos no FreeRTOS](arquitetura.md).

## Diagnóstico

| Sintoma | O que conferir |
| --- | --- |
| Painel indica objeto ausente | Abra a cena do projeto e confira os nomes das três juntas. |
| Falha ao abrir o socket | Verifique se outra instância do Blender ocupa a porta 8889. |
| Canal aberto sem retorno | Um comando do painel não gera eco. Para observar um retorno, confira o modo manual, a origem do comando local, o IP e a porta 8889. |
| Diferença de 90° entre painel e comando | Verifique se está comparando o ângulo relativo com o comando absoluto. |

## Escopo da verificação

Os 11 arquivos Python do ZIP passaram na verificação de sintaxe. As funções de envio e recepção do módulo UDP foram exercitadas com um socket simulado e os exemplos acima. Esse teste confere a formatação do comando e a leitura do datagrama. Em uma verificação com o temporizador de recepção isolado e o socket simulado, os campos finais 0 e 1 foram convertidos em 0,0 e 1,0 para a interface da garra. A cena, a compilação do firmware e a resposta física do braço ainda precisam ser verificadas em bancada.
