/*
    Primeira versão do código a funcionar
    Conexão máxima à 6 satélites durante os testes
    Utilizar ArduinoIDE
*/

#include <TinyGPSPlus.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2); // RX2 = GPIO 16, TX2 = GPIO 17

unsigned long ultimoEnvio = 0;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  Serial.println("GPS conectado! Aguardando sinal de satelites...");
}

void loop() {
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  if (millis() - ultimoEnvio >= 2000) {
    ultimoEnvio = millis();

    if (gps.location.isValid()) {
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
    } else {
      Serial.print("Buscando satelites... Satelites visiveis: ");
      Serial.println(gps.satellites.value());
    }
  }
}