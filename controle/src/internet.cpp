#include <Arduino.h>
#include "internet.h"
#include <WiFi.h>
#include "senhas.h"
 
const unsigned long tempoEsperaConexao = 15000;   
const unsigned long tempoEsperaReconexao = 5000; 

void conectaWIFI()
{
  Serial.printf("conectando ao wifi: %s", SSID);  // Mostra nome da rede que está tentando conectar

  WiFi.begin(SSID, SENHA);  // Inicia o processo de conexão ao Wi-Fi

  unsigned long tempoInicialWifi = millis();  // Armazena o tempo inicial da tentativa de conexão

  // Loop até conectar ou ultrapassar o tempo limite
  while (WiFi.status() != WL_CONNECTED && millis() - tempoInicialWifi < tempoEsperaConexao)
  {
    Serial.print(".");     // Imprime ponto na tela a cada meio segundo para indicar tentativa
    delay(500);            // Aguarda 500 milissegundos
  }

  // Se conectou com sucesso
  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("\nwifi conectado com sucesso! ");     // Mensagem de sucesso
    Serial.print("endereco IP: ");                        // Mostra o IP local do ESP32
    Serial.println(WiFi.localIP());
  }
  else
  {
    // Se falhou ao conectar
    Serial.println("\nfalha ao conectar no wifi. Verifique o nome da senha");  // Mensagem de erro
  }
}

void checkWifi()
{
  
  if (WiFi.status() != WL_CONNECTED)// Se o Wi-Fi não estiver conectado
  {
    Serial.println("\nConexao perdida! tentando reconectar...");  // Mensagem de erro
    conectaWIFI();                    // Tenta reconectar ao Wi-Fi
    unsigned tempoAtual = millis();  // Armazena o tempo atual desde que o programa começou
    static unsigned long tempoUltimaConexao = 0;  // Variável estática para armazenar último tempo de tentativa

    // Se o tempo decorrido desde a última tentativa for maior que o limite
    if (tempoAtual - tempoUltimaConexao > tempoEsperaConexao)
    {
      checkWifi();                    // Tenta reconectar novamente
      tempoUltimaConexao = tempoAtual;  // Atualiza o tempo da última tentativa
    }
  }
}

