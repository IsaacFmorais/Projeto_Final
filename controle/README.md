# Informações Gerais dos Controles (joystick)

O controle remoto desenvolvido para o carrinho do projeto final implementa um sistema de controle do qual sua essência de sua operação reside na comunicação imediata de comandos via JSON para o tópico C-ONE/status, garantindo que as ações do carrinho sejam sincronizadas precisamente com as interações do usuário.

A lógica é binária e direta: cada botão, quando pressionado, dispara a publicação de uma payload JSON contendo os parâmetros de direção ou ação desejada com o valor 1, ativando o movimento (por exemplo, o Botão A ativa o comando de avanço frenteDir e frenteEsq). Crucialmente, assim que o botão é solto, o sistema envia instantaneamente a mesma payload, mas com todos os parâmetros de ação zerados (valor 0), o que assegura a parada imediata e sem arrasto do veículo.

Os comandos variam conforme o botão, sendo que:
* Botão A faz o carrinho ir para frente
* Botão B faz o carrinho ir para direita
* Botão C faz o carrinho ir para tras
* Botão D faz o carrinho ir para esquerda
* Botão F faz o carrinho ir para gira em torno do próprio eixo

O código-fonte utiliza duas bibliotecas essenciais para a qualidade do controle: JoystickLib.h é empregada para estruturar e simplificar a gestão dos inputs físicos, e Bounce2.h é indispensável para aplicar o debounce. Este processo de filtragem de ruído impede que os sinais elétricos imperfeitos dos botões mecânicos gerem múltiplas mensagens de comando para uma única ação, conferindo robustez e confiabilidade à comunicação.