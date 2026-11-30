// ==============================================================================
//  PROYECTO NANONAUTA - ESTACIÓN TERRENA (RECEPTOR NRF24L01)
//  Transceptor: NRF24L01 (2.4 GHz)
//  Compatible con la telemetría del satélite (Canal 76, 250 kbps, SAT01)
// ==============================================================================

#include <SPI.h>
#include <RF24.h>

// Ajusta los pines CE y CSN según tu placa receptora:
// - Para Arduino Uno / Nano: CE = 9, CSN = 10 (SPI estándar: SCK=13, MISO=12, MOSI=11)
// - Para Raspberry Pi Pico: ajusta a tus pines SPI correspondientes
#define NRF_CE_PIN   9
#define NRF_CSN_PIN  10

RF24 radio(NRF_CE_PIN, NRF_CSN_PIN);
const byte DIRECCION_RADIO[6] = "SAT01";

String bufferMensaje = "";

void setup() {
  Serial.begin(9600);

  // Espera máx. 2 segundos si hay PC conectada; no se queda bloqueado indefinidamente
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0 < 2000));

  Serial.println("\n==========================================");
  Serial.println("  ESTACIÓN TERRENA - RECEPTOR NRF24L01   ");
  Serial.println("==========================================");

  if (!radio.begin()) {
    Serial.println("[ERROR]: No se detectó el módulo NRF24L01. Revisa conexiones físicas.");
    while (1);
  }

  radio.setChannel(76);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MAX);
  radio.openReadingPipe(1, DIRECCION_RADIO);
  radio.enableDynamicPayloads();
  radio.setAutoAck(false);
  radio.setCRCLength(RF24_CRC_16);
  radio.startListening();

  Serial.println("Receptor listo en Canal 76 (250kbps, SAT01).");
  Serial.println("Esperando telemetría del satélite...\n");
}

void loop() {
  if (radio.available()) {
    char payload[33];
    uint8_t bytesLeidos = radio.getDynamicPayloadSize();
    if (bytesLeidos > 32) bytesLeidos = 32;

    radio.read(payload, bytesLeidos);
    payload[bytesLeidos] = '\0';

    // Procesar caracteres hasta encontrar el salto de línea '\n' que envía el satélite
    for (uint8_t i = 0; i < bytesLeidos; i++) {
      char c = payload[i];
      if (c == '\n') {
        Serial.print("[TELEMETRIA RECIBIDA]: ");
        Serial.println(bufferMensaje);
        bufferMensaje = "";
      } else {
        bufferMensaje += c;
      }
    }
  }
}