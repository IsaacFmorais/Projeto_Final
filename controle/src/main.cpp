#include <Arduino.h>
#include "JoystickLib.h"
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include "Internet.h"
#include "certificados.h"
#include <WiFiClientSecure.h>
#include <Bounce2.h>

// --- Pinos do joystick ---
#define BotaoA  1
#define BotaoB  2
#define BotaoC  42
#define BotaoD  41
#define BotaoF  40

#define pinX 3
#define pinY 8

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);
JsonDocument doc;

Bounce botaoA, botaoB, botaoC, botaoD, botaoF;

// MQTT
const int mqtt_port = 8883;
const char *mqtt_id = "adrianNAOPRESTAATENCAO";
const char *mqtt_sub = "C-ONE/connect";
const char *mqtt_pub = "C-ONE/connect";

// Controle do analógico
int valorAnteriorX = 0;

// --- Funções ---
void conectaMQTT();
void Callback(char *topic, byte *payload, unsigned int length);

// --- Setup ---
void setup()
{
  Serial.begin(115200);
  conectaWIFI();

  espClient.setCACert(AWS_ROOT_CA);
  espClient.setCertificate(AWS_ROOT_CERT);
  espClient.setPrivateKey(AWS_ROOT_KEY);

  mqtt.setServer(AWS_BROKER, mqtt_port);
  mqtt.setCallback(Callback);

  botaoA.attach(BotaoA, INPUT_PULLUP);
  botaoB.attach(BotaoB, INPUT_PULLUP);
  botaoC.attach(BotaoC, INPUT_PULLUP);
  botaoD.attach(BotaoD, INPUT_PULLUP);
  botaoF.attach(BotaoF, INPUT_PULLUP);


  botaoA.interval(5);
  botaoB.interval(5);
  botaoC.interval(5);
  botaoD.interval(5);
  botaoF.interval(5);

  pinMode(pinX, INPUT);

  Serial.println("Joystick MQTT pronto!");
}

// ====================== LOOP ======================
// ====================== LOOP ======================
// ====================== LOOP ======================
void loop()
{
  checkWifi();
  if (!mqtt.connected()) conectaMQTT();
  mqtt.loop();

  botaoA.update();
  botaoB.update();
  botaoC.update();
  botaoD.update();
  botaoF.update();

  // APERTAR
  bool pressA = botaoA.fell();
  bool pressB = botaoB.fell();
  bool pressC = botaoC.fell();
  bool pressD = botaoD.fell();
  bool pressF = botaoF.fell();


  // SOLTAR
  bool releaseA = botaoA.rose();
  bool releaseB = botaoB.rose();
  bool releaseC = botaoC.rose();
  bool releaseD = botaoD.rose();
  bool releaseF = botaoF.rose();


  // ---------- ANALÓGICO SEM RUÍDO ----------
  int leituraX = analogRead(pinX);
  static int filtroX = leituraX;
  filtroX = (filtroX * 7 + leituraX) / 8;
  int AnX = map(filtroX, 0, 4095, -100, 100);
  if (abs(AnX) < 5) AnX = 0;

  // envia apenas ao apertar/soltar botão
  if (pressA || pressB || pressC || pressD || pressF ||
      releaseA || releaseB || releaseC || releaseD || releaseF)
  {
    doc.clear();



    // ================= APERTOU =================
    if (pressA)
    {
      doc["d1"] = 1;
      doc["frenteDir"] = 1;
      doc["frenteEsq"] = 1;
    }

    if (pressB)
    {
      doc["d3"] = 1;
      doc["setaEsq"] = 0;
      doc["frenteDir"] = 1;
      doc["frenteEsq"] = 1;
      doc["setaDir"] = 1;
    }

    if (pressC)
    {
      doc["d2"] = 1;
      doc["trasDir"] = 1;
      doc["trasEsq"] = 1;
    
    }

    if (pressD)
    {
      doc["d4"] = 1;
      doc["setaDir"] = 0;
      doc["frenteDir"] = 1;
      doc["frenteEsq"] = 1;
      doc["setaEsq"] = 1;
    }

    if (pressF)
    {
      doc["d10"] = 1;
      doc["setaDir"] = 1;
      doc["frenteDir"] = 1;
      doc["frenteEsq"] = 1;
      doc["setaEsq"] = 1;
      doc["trasEsq"] = 1;
      doc["trasDir"] = 1;
    }

    // ================= SOLTOU =================
    if (releaseA)
    {
      doc["d1"] = 0;
      doc["frenteDir"] = 0;
      doc["frenteEsq"] = 0;
    }

    if (releaseB)
    {
      doc["d3"] = 0;
      doc["setaDir"] = 0;
      doc["frenteDir"] = 0;
      doc["frenteEsq"] = 0;
      doc["setaEsq"] = 0;
    }

    if (releaseC)
    {
      doc["d2"] = 0;
      doc["trasDir"] = 0;
      doc["trasEsq"] = 0;
    }

    if (releaseD)
    {
      doc["d4"] = 0;
      doc["setaEsq"] = 0;
      doc["frenteDir"] = 0;
      doc["frenteEsq"] = 0;
      doc["setaDir"] = 0;
    }

    if (releaseF)
    {
      doc["d10"] = 0;
      doc["setaDir"] = 0;
      doc["frenteDir"] = 0;
      doc["frenteEsq"] = 0;
      doc["setaEsq"] = 0;
      doc["trasEsq"] = 0;
      doc["trasDir"] = 0;
    }

    // envia
    String payload;
    serializeJson(doc, payload);
    Serial.print("Enviando: ");
    Serial.println(payload);
    mqtt.publish(mqtt_pub, payload.c_str());
  }

  // --------- ANALÓGICO (CURVA) ---------
  if (AnX > 20)
  {
    doc.clear();
    doc["d11"] = 1;  // curva direita
    mqtt.publish(mqtt_pub, "{\"d11\":1}");
  }
  // else if (AnX < -20)
  // {
  //   doc.clear();
  //   doc["d12"] = 1;  // curva esquerda
  //   mqtt.publish(mqtt_pub, "{\"d12\":1}");
  // }
}


void conectaMQTT()
{
  while (!mqtt.connected())
  {
    Serial.print("Conectando ao AWS IoT...");
    if (mqtt.connect(mqtt_id))
    {
      Serial.println(" Conectado!");
      mqtt.subscribe(mqtt_sub);
    }
    else
    {
      Serial.printf(" Falhou (%d). Tentando em 5s...\n", mqtt.state());
      delay(5000);
    }
  }
}

void Callback(char *topic, byte *payload, unsigned int length)
{
  String msg((char *)payload, length);
  Serial.printf(" [%s]: %s\n", topic, msg.c_str());
}
