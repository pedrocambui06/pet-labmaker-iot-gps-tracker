/*
    Segunda versão do codigo
    Adicionados LEDs e botão de acionamento
    
    Azul (piscando) -> procurando sinais de satélite
    Azul (ligado) -> satélites encontrados e localização válida gerada
    Verde -> ligado por 1s quando o botão é acionado e a localizacao é enviada ao ESP32
    Vermelho -> ligado por 1s quando o botão é acionando e não há localização válida
*/

#include <TinyGPSPlus.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2); // RX2 = GPIO 16, TX2 = GPIO 17

// Pinos dos LEDs e Botão
const int PIN_LED_AZUL     = 13;
const int PIN_LED_VERDE    = 14;
const int PIN_LED_VERMELHO = 27;
const int PIN_BOTAO        = 26;

// Controle de debounce do botão e temporização
int estadoBotaoAnterior = HIGH;
unsigned long ultimoClique = 0;
const unsigned long DEBOUNCE_MS = 250;

unsigned long ultimoPiscaAzul = 0;
bool estadoLedAzul = false;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  pinMode(PIN_LED_AZUL, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_VERMELHO, OUTPUT);
  pinMode(PIN_BOTAO, INPUT_PULLUP); // Usa resistor pull-up interno (apertado = LOW)

  digitalWrite(PIN_LED_AZUL, LOW);
  digitalWrite(PIN_LED_VERDE, LOW);
  digitalWrite(PIN_LED_VERMELHO, LOW);

  Serial.println("Sistema IoT UVR iniciado! Aguardando sinal GPS e acionamento do botao...");
}

void loop() {
  // 1. Alimenta continuamente o parser NMEA do GPS
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // 2. LED Azul indica status do GPS (aceso = pronto, piscando = buscando)
  if (gps.location.isValid()) {
    digitalWrite(PIN_LED_AZUL, HIGH);
  } else if (millis() - ultimoPiscaAzul >= 500) {
    ultimoPiscaAzul = millis();
    estadoLedAzul = !estadoLedAzul;
    digitalWrite(PIN_LED_AZUL, estadoLedAzul);
  }

  // 3. Leitura do botão físico com debounce
  int leituraBotao = digitalRead(PIN_BOTAO);

  if (leituraBotao == LOW && estadoBotaoAnterior == HIGH && (millis() - ultimoClique >= DEBOUNCE_MS)) {
    ultimoClique = millis();

    if (gps.location.isValid()) {
      // Sinal GPS válido: envia JSON e sinaliza com LED Verde
      digitalWrite(PIN_LED_VERDE, HIGH);
      digitalWrite(PIN_LED_VERMELHO, LOW);

      Serial.print("{\"status\":\"OK\"");
      Serial.print(",\"lat\":");
      Serial.print(gps.location.lat(), 6);
      Serial.print(",\"lon\":");
      Serial.print(gps.location.lng(), 6);
      Serial.print(",\"alt\":");
      Serial.print(gps.altitude.meters(), 2);
      Serial.print(",\"sats\":");
      Serial.print(gps.satellites.value());
      Serial.print(",\"data\":\"");
      Serial.printf("%04d-%02d-%02d", gps.date.year(), gps.date.month(), gps.date.day());
      Serial.print("\",\"hora_utc\":\"");
      Serial.printf("%02d:%02d:%02d", gps.time.hour(), gps.time.minute(), gps.time.second());
      Serial.println("\"}");

      delay(800);
      digitalWrite(PIN_LED_VERDE, LOW);
    } else {
      // Sem fix GPS: alerta no serial e acende LED Vermelho
      digitalWrite(PIN_LED_VERMELHO, HIGH);
      digitalWrite(PIN_LED_VERDE, LOW);

      Serial.print("{\"status\":\"SEM_FIX\",\"sats\":");
      Serial.print(gps.satellites.value());
      Serial.println("}");

      delay(800);
      digitalWrite(PIN_LED_VERMELHO, LOW);
    }
  }

  estadoBotaoAnterior = leituraBotao;
}