// ==============================================================================
//  SKETCH DE PRUEBA DEDICADO PARA MÓDULO/ANTENA NRF24L01 (RP2040)
//  Baudrate Monitor Serie: 115200
// ==============================================================================

#include <SPI.h>
#include <RF24.h>

// Asignación de pines SPI1 y Control NRF24
#define SPI1_SCK_PIN  10
#define SPI1_MOSI_PIN 11
#define SPI1_MISO_PIN 12
#define CS_SD_PIN     13  // Pin CS de MicroSD (Se desactivará para no interferir)
#define NRF_CE_PIN    2
#define NRF_CSN_PIN   3

RF24 radio(NRF_CE_PIN, NRF_CSN_PIN);
const byte DIRECCION_CANAL[6] = "SAT01"; // Canal de prueba del satélite

unsigned long contadorPaquetes = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 4000); // Esperar Serial Monitor

  Serial.println("\n==============================================");
  Serial.println("  PRUEBA DEDICADA DE EMISIÓN NRF24L01 (RP2040)");
  Serial.println("==============================================\n");

  // 1. Desactivar pin CS de la MicroSD por seguridad si comparte el bus SPI1
  pinMode(CS_SD_PIN, OUTPUT);
  digitalWrite(CS_SD_PIN, HIGH);

  // 2. Configurar bus SPI1 en la Raspberry Pi Pico
  SPI1.setSCK(SPI1_SCK_PIN);
  SPI1.setTX(SPI1_MOSI_PIN);
  SPI1.setRX(SPI1_MISO_PIN);
  SPI1.begin();

  // 3. Inicializar chip NRF24L01
  Serial.print("[1] Verificando comunicación SPI1 con NRF24L01... ");
  if (!radio.begin(&SPI1)) {
    Serial.println("¡ERROR GRAVE!");
    Serial.println("\n[!] El RP2040 NO detecta el chip NRF24L01.");
    Serial.println("    Revisa si los pines están bien conectados:");
    Serial.println("    - VCC  -> 3.3V (¡NUNCA a 5V!)");
    Serial.println("    - GND  -> GND");
    Serial.println("    - CE   -> GP2");
    Serial.println("    - CSN  -> GP3");
    Serial.println("    - SCK  -> GP10");
    Serial.println("    - MOSI -> GP11");
    Serial.println("    - MISO -> GP12");
    while (1) {
      delay(1000); // Detener ejecución si no hay módulo
    }
  }
  Serial.println("¡DETECTADO Y RESPONDIENDO!");

  // 4. Configurar parámetros de la antena
  // NOTA: Usamos RF24_PA_LOW para evitar que consuma picos de corriente altos.
  radio.setPALevel(RF24_PA_LOW); 
  radio.setDataRate(RF24_250KBPS); // 250 Kbps ofrece el mayor alcance y estabilidad
  radio.openWritingPipe(DIRECCION_CANAL);
  radio.stopListening(); // Modo Transmisor

  Serial.println("[2] Configuración de RF establecida:");
  Serial.println("    - Canal de emisión : SAT01");
  Serial.println("    - Nivel Potencia   : RF24_PA_LOW (Consumo controlado)");
  Serial.println("    - Tasa de Datos    : 250 Kbps (Máxima sensibilidad)");
  Serial.println("\n----------------------------------------------");
  Serial.println("  Iniciando bucle de emisión (1 paquete/seg)  ");
  Serial.println("----------------------------------------------\n");
}

void loop() {
  contadorPaquetes++;
  String paquete = "ANTENA_OK #" + String(contadorPaquetes);

  Serial.print("Emitiendo paquete #");
  Serial.print(contadorPaquetes);
  Serial.print(" (\"");
  Serial.print(paquete);
  Serial.print("\")... ");

  unsigned long tInicio = millis();
  // Transmitir trama por aire
  bool enviado = radio.write(paquete.c_str(), paquete.length() + 1);
  unsigned long tFin = millis();

  if (enviado) {
    Serial.print("¡ÉXITO! (Confirmado en ");
    Serial.print(tFin - tInicio);
    Serial.println(" ms)");
  } else {
    // Nota: Si da "Sin confirmación (ACK)", significa que el módulo emitió el paquete
    // pero no hay un receptor encendido respondiendo ACK. ¡Esto es NORMAL si no has prendido la estación de tierra!
    Serial.println("Transmitido (Sin receptor ACK).");
  }

  delay(1000);
}