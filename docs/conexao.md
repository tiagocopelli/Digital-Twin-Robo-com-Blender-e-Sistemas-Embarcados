# Conexão entre o Blender e a Pico W

## Antes de habilitar o complemento

O complemento tenta abrir a porta UDP durante a ativação. Se conseguir, envia imediatamente `S1:90,S2:90,S3:90,S4:0`. Faça a primeira conferência de rede com os atuadores desenergizados. O estado da conexão no painel indica a abertura do canal local. Confira também o retorno da placa.

1. Extraia a cena de `Cena Blender.rar` e abra `robo.blend`. Os nomes dos objetos precisam ser `Junta1`, `Junta2` e `Junta3`.
2. Identifique o endereço IPv4 da Pico W na rede local. O complemento traz um endereço fixo de exemplo. Se for diferente, extraia o ZIP e ajuste `PICO_IP` em `Robo/udp_handler/udp_handler.py`. Compacte novamente a pasta Robo de modo que `Robo/__init__.py` fique dentro do ZIP.
3. Verifique se a porta UDP 8889 está livre no computador e se a placa escuta na 8888. O complemento declara Blender 3.0.0 nos metadados. A compatibilidade com outras versões precisa ser verificada.
4. Nas preferências do Blender, instale o ZIP do complemento pelo disco e habilite-o. Na vista 3D, pressione N e escolha **Robô**. Use **Conectar** caso o canal esteja fechado.
5. Confira o visor e o console do Blender. Ao terminar, use **Desconectar**.

![Visor com Wi-Fi e Blender online, ângulos e distância](imagens/display.jpg)

## Como interpretar os valores

| Direção | Destino UDP | Exemplo |
| --- | --- | --- |
| Blender → Pico W | Porta 8888 da placa | `S1:90,S2:135,S3:45,S4:0` |
| Pico W → Blender | Porta 8889 do computador | `FB:0,45,-45,0` |

O painel usa ângulos relativos de −90° a +90° nas três juntas. O envio soma 90° a cada ângulo. Assim, +45° na junta 2 corresponde a 135° no comando. No retorno, os três primeiros campos já são relativos. O quarto campo foi mantido em zero neste exemplo porque a montagem não utiliza garra física.

O complemento reenvia o estado aproximadamente a cada segundo. Uma alteração recebida da placa é tratada separadamente para evitar o reenvio imediato pelo controle da interface.

## Diagnóstico

| Sintoma | O que conferir |
| --- | --- |
| Painel indica objeto ausente | Abra a cena do projeto e confira os nomes das três juntas. |
| Falha ao abrir o socket | Verifique se outra instância do Blender ocupa a porta 8889. |
| Canal aberto sem retorno | Confira PICO_IP, a rede Wi-Fi, o destino do retorno e as permissões de UDP na rede local. |
| Diferença de 90° entre painel e comando | Verifique se está comparando o ângulo relativo com o comando absoluto. |

## Escopo da verificação

Os 11 arquivos Python do ZIP passaram na verificação de sintaxe. As funções de envio e recepção do módulo UDP foram exercitadas com um socket simulado e os exemplos acima. Esse teste confere a formatação do comando e a leitura do datagrama. A cena, a compilação do firmware e a resposta física do braço ainda precisam ser verificadas em bancada.
