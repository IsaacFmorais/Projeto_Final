# Informações Gerais do Projeto

### O que é o projeto?

Nossa ideia foi criar uma empresa (a Connect Move) da qual desenvolveu um carrinho (chamado de C-ONE) para entregar objetos, assim ajudando a vida de entregadores ou pessoas que carreguem peso nas indústria, afinal o carrinho carregaria e o trabalhador apenas iria precisar monitorar e controlar o mesmo.

### Resultado final

Conseguimos criar um carrinho que tenha sensor de distancia, temperatura, RFID, Mmovimento manual, tft que troca de tela (inicial para a tela de sensores e vice-versa) apartir do click do encoder e leds que funcionam como faróis. Todas as informações são enviadas via mqtt com json e o carrinho consegue receber dados do node-red, aplicativo e controle, executando comandos que tenham sido enviados

### Como foi feito (arquitetura, comunicação, hardware, fluxos, telas)

A gente precisou criar uma máquina virtual da qual serveria para instalar o node-red e então estabelecemos os topicos de comunicação. Além disso, precisamos criar certificados para o mqtt acessar o servidor e estabelecer regras de uso, assim limitando ele
Já no aplicativo, apenas foi necessário gerar alguns botões e topicos de monitoramento.
E para finalizar, nos programas precisamos unir tudo em único programa, apenas tendo um segundo para o controle Joystick do qual lançaria comandos para o primeiro progrma que iria executa-lo.

###  O que foi planejado (plano inicial do grupo)

Inicialmente, nossa ideia foi utilizar o seguidor de linha para ser o modo automático e o preferences para salvar o usuário atual, mas por certos erros, não foi possivél. De resto, seguimos nosso planejamento inicial, no caso foi:

* Usar o RFID para definir usuário
* Node-red e aplicativo iriam servir para monitorar e controlar o movimento do carrinho
* Lançar dados dos sensorespara aparecer no aplicativo e node-red
* Usar o joystick para movimentar o carrinho
* Interface para mostrar uma tela inicial e uma de sensores, sendo que trocava usando o encoder

### O que faltou fazer?

Banco de dados, seguidor de linha e preferences


### O que não funcionou?

* Seguidor de linha - O programa se confundia em como alternar de modo manual e seguidor e falhava ao seguir a linha, o mais provável foi que a lógica para fazer isso foi um desafio ao grupo, assim não se pode fazer tal feito.
* Preferences - por conta de como o programa foi estruturado, ocorreu um erro na hora de salvar os dados
* Banco de dados - este tema foi um desafio ao meu grupo, afinal não haviamos entendido como criamos e usamos pela AWS


### O que precisa melhorar (melhorias técnicas + organização do projeto)

O principal problema foi a união do grupo, assim se tornou mais desafiador orhganizar, mas se não fosse por isso, o projeto teria sido mais organizado e dinâmico.

### Como executar/testar (passo a passo para reproduzir)


Ao subir o código principal no ESP32, será possível controlar o carrinho remotamente via MQTT, utilizando o aplicativo, o Node-RED e o joystick como interfaces de controle.
Durante a operação, ao clicar no encoder, as informações serão exibidas diretamente no display, mostrando em tempo real os sensores de temperatura, distância e também o usuário que está conectado no momento.
Dessa forma, o sistema permite um controle integrado, com visualização clara dos dados do carrinho e interação simples para o usuário.

### Integrantes e papéis

* Isaac - Integração do programa, uso do preferences e a programação dos sensores
* Adrian - Seguidor de linha, leds e Joystrick
* Thomas - Interface (Tft e encoder)
* Jean - Node-red e serviços da AWS
* Diogo - Decoração do carrinho e Aplicativo