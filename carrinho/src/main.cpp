
#include <Arduino.h>
#include <Adafruit_MCP23X17.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <VL53L0X.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include <TFT_eSPI.h>
#include <Adafruit_PN532.h>
#include "internet.h"
#include "certificados.h"

// ---------- CONFIGURAÇÃO MQTT ----------
const int mqtt_port = 8883;
const char *mqtt_id = "adrian";
const char *mqtt_SUB = "C-ONE/status";
const char *mqtt_PUB = "C-ONE/connect";
// --- Hardware ---
static int PINO_BOTAO_ENCODER = 19; // botão do encoder, ativo em LOW
int distancia_mm = 0;
float motor0 = 0, motor1 = 0, motor2 = 0, motor3 = 0;

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);
JsonDocument doc;
VL53L0X sensor;
Adafruit_ADS1115 ads;

Adafruit_PN532 nfc(-1, -1); // usando default SPI pins disabled; library supports begin() for I2C/SPI
TFT_eSPI tft = TFT_eSPI();

// ---------- MCP23X17 ----------
Adafruit_MCP23X17 mcp;

// --- Controle de partida ---
static uint32_t ATRASO_PARTIDA_MS = 300; // atraso pós-largada
static uint32_t instanteInicioAtraso = 0;
bool modo = 0;

// Flags de estado (sem enum)
static bool emCorrida = false;       // está seguindo a linha?
static bool emAtrasoPartida = false; // aguardando atraso pós-largada?

// ---------- PINOS DOS MOTORES ----------
#define m0Dir 18
#define m0Esq 3
#define m1Dir 10
#define m1Esq 46
#define m2Dir 13
#define m2Esq 14
#define m3Dir 12
#define m3Esq 11

/* --------------------------- PINOS / DEFINES --------------------------- */
#define ENC_A 38
#define ENC_B 37

#define frequenciaPWM 20000
#define resolucaoPWM 8

const uint8_t pinMotor[4][2] = {
    {m0Dir, m0Esq},
    {m1Dir, m1Esq},
    {m2Dir, m2Esq},
    {m3Dir, m3Esq}};

const uint8_t chMotor[4][2] = {
    {0, 1},
    {2, 3},
    {4, 5},
    {6, 7}};

// ---------- PINOS DAS LANTERNAS ----------
#define TRAS_ESQ 14
#define TRAS_DIR 15
#define SETA_DIR 10
#define SETA_ESQ 13
#define FRENTE_DIR 11
#define FRENTE_ESQ 12

// calibração
#define CALIBRACAO false

// identificacao por NFC
bool analiseUser = false;
String usuario;
uint8_t uid[7] = {0, 0, 0, 0, 0, 0, 0};
uint8_t uidIdent[] = {67, 112, 20, 0, 1, 4, 0}; // referência
uint8_t uidLength = 0;

// display / menu
bool dentroSubmenu = false;
int ultimoA = HIGH;

// ---------- VARIÁVEIS DE ESTADO ----------
bool lanternaGeral = false;
bool setaDir = false;
bool setaEsq = false;
bool alerta = false;
bool frenteDir = false;
bool frenteEsq = false;
bool trasDir = false;
bool trasEsq = false;

// ---------- CONTROLE DE PISCAR ----------
unsigned long tempoAnterior = 0;
const unsigned long intervaloPisca = 300;
bool estadoPisca = false;

// ---------- DECLARAÇÃO DE FUNÇÕES ----------
void conectaMQTT();
void Callback(char *topic, byte *payload, unsigned int length);
void atualizarLuzes();

void parar();
void frente();
void tras();
void direita();
void esquerda();
void diagonalFrenteDir();
void diagonalFrenteEsq();
void diagonalTrasDir();
void diagonalTrasEsq();
void GirarParaDireita();
void GirarParaEsquerda();
void CurvaSuaveParaDireita();
void CurvaSuaveParaEsquerda();
void lateralFrenteDir();
void lateralFrenteEsq();
void mostrarMenu();
void mostrarTelaSensores();

bool botaoEncoderPressionadoBorda();
bool lerBotaoEncoderBruto();
void publicarLeiturasLocal();
void identificacaoCartao();

uint8_t Velocidade(uint8_t valor)
{
  return valor != 0 ? map(valor, 0, 100, 150, 255) : 0;
}

// ---------- SETUP ----------
void setup()
{
  Serial.begin(115200);
  conectaWiFi();
  while (!Serial)
  {
  }

  // Encoder/button
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);

  // Display
  // *** PONTO DE ATENÇÃO: Verifique a configuração da TFT_eSPI no User_Setup.h! ***
  tft.init();
  tft.setRotation(1);
  mostrarMenu();

  pinMode(PINO_BOTAO_ENCODER, INPUT_PULLUP); // ativo em LOW

  Wire.begin(8, 9);
  mcp.begin_I2C();
  ads.begin();
  nfc.begin();

  for (uint8_t i = 0; i < 8; ++i)
    mcp.pinMode(i, INPUT);

  if (!sensor.init())
  {
    Serial.println("Falha no sensor VL53L0X! Verifique a conexão I2C.");
    while (1)
      ;
  }
  sensor.setMeasurementTimingBudget(20000); // microsegundos
  sensor.startContinuous(25);               // leitura a cada 25 ms
  sensor.setTimeout(100);


  // Segurança AWS
  espClient.setCACert(AWS_ROOT_CA);
  espClient.setCertificate(AWS_CERT);
  espClient.setPrivateKey(AWS_KEY);

  mqtt.setServer(AWS_BROKER, mqtt_port);
  // mqtt.setBufferSize(1024);
  mqtt.setCallback(Callback);

  // Inicializa PWM dos motores
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 2; j++)
    {
      pinMode(pinMotor[i][j], OUTPUT);
      ledcSetup(chMotor[i][j], frequenciaPWM, resolucaoPWM);
      ledcAttachPin(pinMotor[i][j], chMotor[i][j]);
    }
  }

  // Define todos os pinos das luzes como saída
  mcp.pinMode(TRAS_ESQ, OUTPUT);
  mcp.pinMode(TRAS_DIR, OUTPUT);
  mcp.pinMode(SETA_DIR, OUTPUT);
  mcp.pinMode(SETA_ESQ, OUTPUT);
  mcp.pinMode(FRENTE_DIR, OUTPUT);
  mcp.pinMode(FRENTE_ESQ, OUTPUT);

  Serial.println("Sistema pronto!");
}

#define CALIBRACAO false

// ---------- LOOP ----------
void loop()
{
  mqtt.loop();

  checkWiFi();

  if (!mqtt.connected())
  {
    conectaMQTT();
  }

  static unsigned long t = 0;
  if (millis() - t > 200)
  {
    identificacaoCartao();
    t = millis();
  }

  // if (modo)

  unsigned long agora = millis();
  if (agora - tempoAnterior >= intervaloPisca)
  {
    tempoAnterior = agora;
    estadoPisca = !estadoPisca;
    atualizarLuzes();
  }

  // Botão do encoder: alterna entre menu e tela de sensores
  static unsigned long lastBtn = 0;
  if (digitalRead(PINO_BOTAO_ENCODER) == LOW)
  {
    unsigned long agora = millis();
    if (agora - lastBtn >= 200)
    {
      dentroSubmenu = !dentroSubmenu;
      lastBtn = agora;
      if (dentroSubmenu)
        mostrarTelaSensores();
      else
        mostrarMenu();
      // espera liberação simples
      if (digitalRead(PINO_BOTAO_ENCODER) == LOW)
        return; // mudanca
    }
  }

  // Publica leituras locais periodicamente (1s)
  static unsigned long tempo_pub = 0;
  unsigned long atual_pub = millis();
  if (atual_pub - tempo_pub >= 1000)
  {
    publicarLeiturasLocal();
    tempo_pub = atual_pub;
  }

  // Atualiza tela sensores a cada 500ms se estiver aberta
  if (dentroSubmenu)
  {
    static unsigned long proxAtualiza = 0;
    if (millis() - proxAtualiza > 500)
    {
      mostrarTelaSensores();
      proxAtualiza = millis();
    }
  }
}

// ---------- FUNÇÃO: conectar MQTT ----------
void conectaMQTT()
{
  while (!mqtt.connected())
  {
    Serial.print("Conectando ao AWS IoT Core...");
    if (mqtt.connect(mqtt_id))
    {
      Serial.println("Conectado!");
      mqtt.subscribe(mqtt_SUB);
    }
    else
    {
      Serial.printf("Falhou (%d). Tentando novamente em 5s\n\r", mqtt.state());
      delay(5000);
    }
  }
}

void identificacaoCartao()
{
  // verifica se há um novo cartão (target) a ser lido.
  bool newCard = nfc.inListPassiveTarget();
  if (newCard)
  {
    Serial.println("Cartão detectado");

    // limpa uid anterior
    memset(uid, 0, sizeof(uid));
    uint8_t success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength);

    if (success)
    {
      Serial.print("UID do cartão : ");
      for (uint8_t i = 0; i < uidLength; i++)
      {
        Serial.print(uid[i], HEX); // Imprimir em HEX é mais comum para UIDs
        Serial.print(" ");
      }
      Serial.println();
      analiseUser = true;
    }
    else
    {
      Serial.println("Falha ao ler o cartão");
      analiseUser = false;
    }
  }
}

void publicarLeiturasLocal()
{
  unsigned long distanciaAtual = millis();
  static unsigned long distanciaAntiga = 0;
  // Leitura VL53L0X
  if (sensor.timeoutOccurred())
  {
    Serial.println("Timeout na leitura do VL53L0X!");
  }
  distancia_mm = sensor.readRangeContinuousMillimeters();
  // ADCs / temperaturas (convertendo conforme seu código)
  int leitura0 = ads.readADC_SingleEnded(0);
  int leitura1 = ads.readADC_SingleEnded(1);
  int leitura2 = ads.readADC_SingleEnded(2);
  int leitura3 = ads.readADC_SingleEnded(3);

  // A multiplicação por 0.01875f é a conversão V/LSB para ADS1115 com FSR +/-4.096V (4096 / 32767).
  // O seu cálculo final de temperatura/tensão dependerá do sensor usado.
  motor0 = leitura0 * 0.01875f;
  motor1 = leitura1 * 0.01875f;
  motor2 = leitura2 * 0.01875f;
  motor3 = leitura3 * 0.01875f;

  // Determina usuário a partir do UID
  if (analiseUser)
  {
    int contagemCheckIdent = 0;
    // A comparação dos primeiros 3 bytes é uma lógica específica sua.
    for (int i = 0; i < 3; i++)
      if (uid[i] == uidIdent[i])
        contagemCheckIdent++;

    if (contagemCheckIdent == 1)
    {
      usuario = "Diogo";
    }
    else
    {
      usuario = "Isaac"; // Assumindo "Isaac" para qualquer outra combinação ou > 1 match (que não deve ocorrer).
    }
  }
  else
  {
    usuario = "N/A";
  }



  // Prepara JSON e publica
  doc["usuario"] = usuario;
  doc["distancia"] = distancia_mm;
  // Atenção: motor0 esta sendo dividindo por 18, pois este motor está com o sensor defeituoso, se não tiver, poderá retirar
  doc["motor0"] = motor0 / 18;
  doc["motor1"] = motor1;
  doc["motor2"] = motor2;
  doc["motor3"] = motor3;

  String payload;
  serializeJson(doc, payload);
  if (mqtt.connected())
  {
    mqtt.publish(mqtt_PUB, payload.c_str());
  }

  // Serial.print("PUB -> ");
  // Serial.println(payload);
}

// --- Botão: debounce e detecção de borda ---
bool lerBotaoEncoderBruto()
{
  return digitalRead(PINO_BOTAO_ENCODER) == LOW;
}

bool botaoEncoderPressionadoBorda()
{
  static bool estadoEstavel = false; // false = solto, true = pressionado
  static bool ultimoEstavel = false;
  static uint32_t instanteMudanca = 0;

  bool agora = lerBotaoEncoderBruto();
  if (agora != estadoEstavel)
  {
    if (millis() - instanteMudanca >= 30)
    { // debounce 30 ms
      ultimoEstavel = estadoEstavel;
      estadoEstavel = agora;
      instanteMudanca = millis();
      return (estadoEstavel == true && ultimoEstavel == false); // borda de pressão
    }
  }
  else
  {
    instanteMudanca = millis();
  }
  return false;
}

// ---------- FUNÇÃO: Callback MQTT ----------
void Callback(char *topic, byte *payload, unsigned int length)
{
  String msg((char *)payload, length);
  Serial.printf("Mensagem recebida [%s]: %s\n\r", topic, msg.c_str());

  DeserializationError erro = deserializeJson(doc, msg);
  if (erro)
  {
    Serial.print("Erro ao ler JSON: ");
    Serial.println(erro.c_str());
    return;
  }

  // ------------ LUZES (igual já faz) ------------
  if (!doc["lanterna"].isNull())
    lanternaGeral = (doc["lanterna"] == 1);
  if (!doc["setaDir"].isNull())
    setaDir = (doc["setaDir"] == 1);
  if (!doc["setaEsq"].isNull())
    setaEsq = (doc["setaEsq"] == 1);
  if (!doc["alerta"].isNull())
    alerta = (doc["alerta"] == 1);
  if (!doc["frenteDir"].isNull())
    frenteDir = (doc["frenteDir"] == 1);
  if (!doc["frenteEsq"].isNull())
    frenteEsq = (doc["frenteEsq"] == 1);
  if (!doc["trasDir"].isNull())
    trasDir = (doc["trasDir"] == 1);
  if (!doc["trasEsq"].isNull())
    trasEsq = (doc["trasEsq"] == 1);

  atualizarLuzes();

  bool comandoExecutado = false;

  // --- Controle dos movimentos ---

  if (doc["d1"] == 1)
  {
    frente();
    comandoExecutado = true;
  }
  else if (doc["d2"] == 1)
  {
    tras();
    comandoExecutado = true;
  }
  else if (doc["d3"] == 1)
  {
    direita();
    comandoExecutado = true;
  }
  else if (doc["d4"] == 1)
  {
    esquerda();
    comandoExecutado = true;
  }
  else if (doc["d5"] == 1)
  {
    diagonalFrenteDir();
    comandoExecutado = true;
  }
  else if (doc["d6"] == 1)
  {
    diagonalFrenteEsq();
    comandoExecutado = true;
  }
  else if (doc["d7"] == 1)
  {
    diagonalTrasEsq();
    comandoExecutado = true;
  }
  else if (doc["d8"] == 1)
  {
    diagonalTrasDir();
    comandoExecutado = true;
  }
  else if (doc["d9"] == 1)
  {
    GirarParaDireita();
    comandoExecutado = true;
  }
  else if (doc["d10"] == 1)
  {
    GirarParaEsquerda();
    comandoExecutado = true;
  }
  else if (doc["d11"] == 1)
  {
    CurvaSuaveParaDireita();
    comandoExecutado = true;
  }
  else if (doc["d12"] == 1)
  {
    CurvaSuaveParaEsquerda();
    comandoExecutado = true;
  }
  else if (doc["d13"] == 1)
  {
    lateralFrenteDir();
    comandoExecutado = true;
  }
  else if (doc["d14"] == 1)
  {
    lateralFrenteEsq();
    comandoExecutado = true;
  }

  if (!comandoExecutado)
  {
    parar();
  }
}

// ---------- FUNÇÃO: Atualizar Luzes ----------
void atualizarLuzes()
{
  if (lanternaGeral)
  {
    mcp.digitalWrite(FRENTE_DIR, HIGH);
    mcp.digitalWrite(FRENTE_ESQ, HIGH);
    mcp.digitalWrite(TRAS_DIR, HIGH);
    mcp.digitalWrite(TRAS_ESQ, HIGH);
  }
  else
  {
    mcp.digitalWrite(FRENTE_DIR, frenteDir ? HIGH : LOW);
    mcp.digitalWrite(FRENTE_ESQ, frenteEsq ? HIGH : LOW);
    mcp.digitalWrite(TRAS_DIR, trasDir ? HIGH : LOW);
    mcp.digitalWrite(TRAS_ESQ, trasEsq ? HIGH : LOW);
  }

  bool piscaDir = alerta ? true : setaDir;
  bool piscaEsq = alerta ? true : setaEsq;

  mcp.digitalWrite(SETA_DIR, piscaDir ? (estadoPisca ? HIGH : LOW) : LOW);
  mcp.digitalWrite(SETA_ESQ, piscaEsq ? (estadoPisca ? HIGH : LOW) : LOW);
}

// ---------- FUNÇÕES DE MOVIMENTO ----------
void parar()
{
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 2; j++)
    {
      ledcWrite(chMotor[i][j], 0);
    }
  }
  Serial.println("Motores parados.");
}

void frente()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(30));
  ledcWrite(chMotor[1][1], Velocidade(30));
  ledcWrite(chMotor[2][1], Velocidade(30));
  ledcWrite(chMotor[3][1], Velocidade(30));

  Serial.println("Movendo para frente.");
}

void tras()
{
  parar();
  ledcWrite(chMotor[0][0], Velocidade(30));
  ledcWrite(chMotor[1][0], Velocidade(30));
  ledcWrite(chMotor[2][0], Velocidade(30));
  ledcWrite(chMotor[3][0], Velocidade(30));
  Serial.println("Movendo para trás.");
}

void direita()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(30));
  ledcWrite(chMotor[1][0], Velocidade(30));
  ledcWrite(chMotor[2][0], Velocidade(30));
  ledcWrite(chMotor[3][1], Velocidade(30));
  Serial.println("Movendo para direita.");
}

void esquerda()
{
  parar();
  ledcWrite(chMotor[0][0], Velocidade(30));
  ledcWrite(chMotor[1][1], Velocidade(30));
  ledcWrite(chMotor[2][1], Velocidade(30));
  ledcWrite(chMotor[3][0], Velocidade(30));
  Serial.println("Movendo para esquerda.");
}

void diagonalFrenteDir()
{
  parar();
  ledcWrite(chMotor[1][1], Velocidade(30));
  ledcWrite(chMotor[2][1], Velocidade(30));
  Serial.println("Movendo diagonal frente-direita.");
}

void diagonalFrenteEsq()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(30));
  ledcWrite(chMotor[3][1], Velocidade(30));
  Serial.println("Movendo diagonal frente-esquerda.");
}

void diagonalTrasEsq()
{
  parar();
  ledcWrite(chMotor[1][0], Velocidade(30));
  ledcWrite(chMotor[2][0], Velocidade(30));
  Serial.println("Movendo diagonal trás-esquerda.");
}

void diagonalTrasDir()
{
  parar();
  ledcWrite(chMotor[0][0], Velocidade(30));
  ledcWrite(chMotor[3][0], Velocidade(30));
  Serial.println("Movendo diagonal trás-direita.");
}

void GirarParaDireita()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(30));
  ledcWrite(chMotor[1][0], Velocidade(30));
  ledcWrite(chMotor[2][1], Velocidade(30));
  ledcWrite(chMotor[3][0], Velocidade(30));
  Serial.println("Girando para direita.");
}

void GirarParaEsquerda()
{
  parar();
  ledcWrite(chMotor[0][0], Velocidade(30));
  ledcWrite(chMotor[1][1], Velocidade(30));
  ledcWrite(chMotor[2][0], Velocidade(30));
  ledcWrite(chMotor[3][1], Velocidade(30));
  Serial.println("Girando para esquerda.");
}

void CurvaSuaveParaDireita()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(25));
  ledcWrite(chMotor[1][1], Velocidade(10));
  ledcWrite(chMotor[2][1], Velocidade(25));
  ledcWrite(chMotor[3][1], Velocidade(10));
  Serial.println("Curva suave para direita.");
}

void CurvaSuaveParaEsquerda()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(10));
  ledcWrite(chMotor[1][1], Velocidade(25));
  ledcWrite(chMotor[2][1], Velocidade(10));
  ledcWrite(chMotor[3][1], Velocidade(25));
  Serial.println("Curva suave para esquerda.");
}

void lateralFrenteDir()
{
  parar();
  ledcWrite(chMotor[0][0], Velocidade(30));
  ledcWrite(chMotor[1][1], Velocidade(30));
  Serial.println("Movimento lateral frente-direita.");
}

void lateralFrenteEsq()
{
  parar();
  ledcWrite(chMotor[0][1], Velocidade(30));
  ledcWrite(chMotor[1][0], Velocidade(30));
  Serial.println("Movimento lateral frente-esquerda.");
}

void mostrarMenu()
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_RED);
  tft.setCursor(10, 20);
  tft.println("C-ONE");
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(10, 70);
  tft.println("> Sensores");
  tft.setTextColor(TFT_RED);
  tft.setCursor(10, 180);
  tft.println("Pressione o botao");
}

void mostrarTelaSensores()
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(2);
  tft.setTextColor(TFT_RED);
  tft.setCursor(10, 10);
  tft.println("Sensores");

  tft.setTextColor(TFT_WHITE);
  tft.setCursor(10, 50);
  tft.printf("Usuario: %s\n", usuario.c_str());
  tft.setCursor(10, 80);
  tft.printf("Dist: %d mm\n", distancia_mm);
  tft.setCursor(10, 110);
  // Note que o valor de motor0 foi dividido por 18 no PUB. Verifique se é isso mesmo que você quer exibir.
  tft.printf("M1: %.1f M2: %.1f\n", motor0 / 18, motor1);
  tft.setCursor(10, 140);
  tft.printf("M3: %.1f M4: %.1f\n", motor2, motor3);

  tft.setTextColor(TFT_RED);
  tft.setCursor(10, 190);
  tft.println("Pressione p/ voltar");
}

// #include <Arduino.h>
// #include <ArduinoJson.h>
// #include <PubSubClient.h>
// #include "Internet.h"
// #include "certificados.h"
// #include <WiFiClientSecure.h>
// #include <Bounce2.h>

// // --- Pinos do joystick ---
// #define BotaoA  1
// #define BotaoB  2
// #define BotaoC  42
// #define BotaoD  41
// #define BotaoF  40

// #define pinX 3
// #define pinY 8

// WiFiClientSecure espClient;
// PubSubClient mqtt(espClient);
// JsonDocument doc;

// Bounce botaoA, botaoB, botaoC, botaoD, botaoF;

// // MQTT
// const int mqtt_port = 8883;
// const char *mqtt_id = "adrianNAOPRESTAATENCAO";
// const char *mqtt_sub = "C-ONE/connect";
// const char *mqtt_pub = "C-ONE/status";

// // Controle do analógico
// int valorAnteriorX = 0;

// // --- Funções ---
// void conectaMQTT();
// void Callback(char *topic, byte *payload, unsigned int length);

// // --- Setup ---
// void setup()
// {
//   Serial.begin(115200);
//   conectaWiFi();

//   espClient.setCACert(AWS_ROOT_CA);
//   espClient.setCertificate(AWS_CERT);
//   espClient.setPrivateKey(AWS_KEY);

//   mqtt.setServer(AWS_BROKER, mqtt_port);
//   mqtt.setCallback(Callback);

//   botaoA.attach(BotaoA, INPUT_PULLUP);
//   botaoB.attach(BotaoB, INPUT_PULLUP);
//   botaoC.attach(BotaoC, INPUT_PULLUP);
//   botaoD.attach(BotaoD, INPUT_PULLUP);
//   botaoF.attach(BotaoF, INPUT_PULLUP);

//   botaoA.interval(5);
//   botaoB.interval(5);
//   botaoC.interval(5);
//   botaoD.interval(5);
//   botaoF.interval(5);

//   pinMode(pinX, INPUT);

//   Serial.println("Joystick MQTT pronto!");
// }

// // ====================== LOOP ======================
// // ====================== LOOP ======================
// // ====================== LOOP ======================
// void loop()
// {
//   checkWiFi();
//   if (!mqtt.connected()) conectaMQTT();
//   mqtt.loop();

//   botaoA.update();
//   botaoB.update();
//   botaoC.update();
//   botaoD.update();
//   botaoF.update();

//   // APERTAR
//   bool pressA = botaoA.fell();
//   bool pressB = botaoB.fell();
//   bool pressC = botaoC.fell();
//   bool pressD = botaoD.fell();
//   bool pressF = botaoF.fell();

//   // SOLTAR
//   bool releaseA = botaoA.rose();
//   bool releaseB = botaoB.rose();
//   bool releaseC = botaoC.rose();
//   bool releaseD = botaoD.rose();
//   bool releaseF = botaoF.rose();

//   // ---------- ANALÓGICO SEM RUÍDO ----------
//   int leituraX = analogRead(pinX);
//   static int filtroX = leituraX;
//   filtroX = (filtroX * 7 + leituraX) / 8;
//   int AnX = map(filtroX, 0, 4095, -100, 100);
//   if (abs(AnX) < 5) AnX = 0;

//   // envia apenas ao apertar/soltar botão
//   if (pressA || pressB || pressC || pressD || pressF ||
//       releaseA || releaseB || releaseC || releaseD || releaseF)
//   {
//     doc.clear();

//     // ================= APERTOU =================
//     if (pressA)
//     {
//       doc["d1"] = 1;
//       doc["frenteDir"] = 1;
//       doc["frenteEsq"] = 1;
//     }

//     if (pressB)
//     {
//       doc["d3"] = 1;
//       doc["setaEsq"] = 0;
//       doc["frenteDir"] = 1;
//       doc["frenteEsq"] = 1;
//       doc["setaDir"] = 1;
//     }

//     if (pressC)
//     {
//       doc["d2"] = 1;
//       doc["trasDir"] = 1;
//       doc["trasEsq"] = 1;

//     }

//     if (pressD)
//     {
//       doc["d4"] = 1;
//       doc["setaDir"] = 0;
//       doc["frenteDir"] = 1;
//       doc["frenteEsq"] = 1;
//       doc["setaEsq"] = 1;
//     }

//     if (pressF)
//     {
//       doc["d10"] = 1;
//       doc["setaDir"] = 1;
//       doc["frenteDir"] = 1;
//       doc["frenteEsq"] = 1;
//       doc["setaEsq"] = 1;
//       doc["trasEsq"] = 1;
//       doc["trasDir"] = 1;
//     }

//     // ================= SOLTOU =================
//     if (releaseA)
//     {
//       doc["d1"] = 0;
//       doc["frenteDir"] = 0;
//       doc["frenteEsq"] = 0;
//     }

//     if (releaseB)
//     {
//       doc["d3"] = 0;
//       doc["setaDir"] = 0;
//       doc["frenteDir"] = 0;
//       doc["frenteEsq"] = 0;
//       doc["setaEsq"] = 0;
//     }

//     if (releaseC)
//     {
//       doc["d2"] = 0;
//       doc["trasDir"] = 0;
//       doc["trasEsq"] = 0;
//     }

//     if (releaseD)
//     {
//       doc["d4"] = 0;
//       doc["setaEsq"] = 0;
//       doc["frenteDir"] = 0;
//       doc["frenteEsq"] = 0;
//       doc["setaDir"] = 0;
//     }

//     if (releaseF)
//     {
//       doc["d10"] = 0;
//       doc["setaDir"] = 0;
//       doc["frenteDir"] = 0;
//       doc["frenteEsq"] = 0;
//       doc["setaEsq"] = 0;
//       doc["trasEsq"] = 0;
//       doc["trasDir"] = 0;
//     }

//     // envia
//     String payload;
//     serializeJson(doc, payload);
//     Serial.print("Enviando: ");
//     Serial.println(payload);
//     mqtt.publish(mqtt_pub, payload.c_str());
//   }

//   // --------- ANALÓGICO (CURVA) ---------
//   if (AnX > 20)
//   {
//     doc.clear();
//     doc["d11"] = 1;  // curva direita
//     mqtt.publish(mqtt_pub, "{\"d11\":1}");
//   }
//   // else if (AnX < -20)
//   // {
//   //   doc.clear();
//   //   doc["d12"] = 1;  // curva esquerda
//   //   mqtt.publish(mqtt_pub, "{\"d12\":1}");
//   // }
// }

// void conectaMQTT()
// {
//   while (!mqtt.connected())
//   {
//     Serial.print("Conectando ao AWS IoT...");
//     if (mqtt.connect(mqtt_id))
//     {
//       Serial.println(" Conectado!");
//       mqtt.subscribe(mqtt_sub);
//     }
//     else
//     {
//       Serial.printf(" Falhou (%d). Tentando em 5s...\n", mqtt.state());
//       delay(5000);
//     }
//   }
// }

// void Callback(char *topic, byte *payload, unsigned int length)
// {
//   String msg((char *)payload, length);
//   Serial.printf(" [%s]: %s\n", topic, msg.c_str());
// }
