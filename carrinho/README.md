# Informações gerais do projeto

Este projeto teve sua programação auxiliada pelos serviços do platformio, utilizando de um microcontrolador (Esp-kit-S3) para rodar o programa
Para deixar mais organizado, decidimos gerar pastas para determinadas funções, como para o acesso à internet (e suas senhas), certificados para o uso do servidor na AWS e para o uso do seguidor de linha. Estas pastas necessitam de uma pasta.h que irá definir as funções do programa dentro de uma pasta.cpp do qual haverá todo o codigo e para usar as funções do .h no main, é incluir a pasta.h no main

obs: é necessário incluir o .h no .cpp respectivél, se não ambos não terão uma conexão direta entre si

### Visão Geral de cada pasta.h/.cpp

#### Internet e Senhas

Composta por duas funções essencias, uma para conectar ao wifi e outra para checar se a conexão está ainda estabelecida. Mas o .cpp precisa das senhas.h, afinal nelas teria o nome e a senha do Wifi utilizado na residencia, sem isso a conexão com Wifi seria impossibilitada

#### Carrinho

Nela está o codigo para o uso do seguidor de linha, sendo que em sua criação teve a ajuda do professor Thiago (link de seu github: https://github.com/professorThiago) que desenvolveu e estruturou as funções presentes na pasta, além das contas necessárias para o carrinho poder seguir linha. 

### Visão Geral do Main

Nele foi utiilizado algumas bibliotecas para o uso de cada sensor e assim foram gerados objetos, sendo eles:

Uso Json - doc
Uso do RFID - nfc
Uso do Sensor de distancia - sensor
Uso do extensor dos pinos - mcp
Uso do tft (vulgo display) - tft
Uso do mqtt - mqtt e espClient
Uso do sensor de temperatura - ads