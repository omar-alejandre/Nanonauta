//librerias 
#include <Adafruit_QMC5883P.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <TinyGPS++.h>
#include <SPI.h> 
#include <SD.h>
#include <RF24.h>
#include <Adafruit_NeoPixel.h>

Adafruit_BMP280 bmp;//objeto para el BMP280
Adafruit_QMC5883P qmc; //objeto para el magnetometro
TinyGPSPlus gps; //objeto para el gps

#define PIN 16 // pin del led RGB
#define NUMPIXELS 1// el numero quiere decir cuantos leds hay conectados en cadena, en este caso la RP2040 solo tiene uno
Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);// la pasamos el numero de leds que hay, el pin donde esta el led RGB y el orden en que va a recibir los colores, NEO_KHZ800 es la velocidad a la que la placa le manda los datos al LED
// NEO_GRB + NEO_KHZ800 se suman porque el constructor solo tiene un parámetro para estas dos ultimas, el orden de colores y la velocidad. La forma de juntar dos opciones en un solo número es sumarlas

#define PIN_BOTON 8 // para alternar entre modos, simulacion y normal

#define MPU_ADDR 0x68 // es la direccion del sesnor MPU-6050 con la que nos vamos a comunicar 

#define CS_PIN 13 // es el pin para controlar la coneccion de MOSI,MISO  y CLK de el lector SD

#define NRF_CE  2   // el que usabas como LORA_RST, CE activa el circuito de radiofrecuencia
#define NRF_CSN 3   // el que usabas como LORA_NSS, es el pin para controlar la coneccion de MOSI,MISO y CLK de la antena 
RF24 radio(NRF_CE, NRF_CSN);// le pasamos los pines CE y CSN para que configure esos pines el constructor

#define TEAM_ID "72524-17" // numero de equipo

#define PIN_BATERIA 29// pin analogico para leer el voltaje de la bateria GP29, ADC3

// ===== Variables globales donde se guardan los datos ya listos =====

// variable de paquetes enviados
unsigned long paquetesEnviados = 1;

//variables de MPU-6050
float aceleracionX, aceleracionY, aceleracionZ;
float giroX, giroY, giroZ;
float TemperaturaMPU; // temperatura del MPU

// variables de BMP280
float bmpTemp, presion, altitud;
float presionReferencia;

//variables de QMC5883P(Magnetometro)
int16_t magX = 0, magY = 0, magZ = 0;

//variables para la maquina de estaodos
float alturaMaxima = 0;
float margenTolerancia = 0.70; 

//variable para leer el voltaje de la bateria
float voltajeBateria = 0.0;
float referenciaReal = 13.04;
float factorDivisor = 5.0;

//variable para leer el estado del satelite
String estado = "WAIT";

//variable global para los modos, normal o simulado
bool modoNormal = true;// empieza en true para tener por defecto el modo normal activado

//funciones para el mpu
void escribirRegistro(byte registro, byte valor) {
  Wire.beginTransmission(MPU_ADDR); 
  Wire.write(registro);
  Wire.write(valor);
  Wire.endTransmission();
}

void leerRegistros(byte registroInicial, byte *datos, byte cantidad) {
  Wire.beginTransmission(MPU_ADDR); 
  Wire.write(registroInicial);
  Wire.endTransmission(false); 

  Wire.requestFrom(MPU_ADDR, cantidad);

  byte i = 0;

  while (Wire.available() && i < cantidad) { 
    datos[i] = Wire.read(); 
    i++; 
  }
}

// ======= modo normal =========
void ModoNormal(){
  //===================== MPU-6050 ===============================================
  byte datos[14];

  leerRegistros(0x3B, datos, 14);

  int16_t ax = (datos[0] << 8) | datos[1];
  int16_t ay = (datos[2] << 8) | datos[3];
  int16_t az = (datos[4] << 8) | datos[5];

  int16_t temperaturaRaw = (datos[6] << 8) | datos[7];

  int16_t gx = (datos[8] << 8) | datos[9];
  int16_t gy = (datos[10] << 8) | datos[11];
  int16_t gz = (datos[12] << 8) | datos[13];

  aceleracionX = ax / 2048.0;
  aceleracionY = ay / 2048.0;
  aceleracionZ = az / 2048.0;

  giroX = gx / 131.0;
  giroY = gy / 131.0;
  giroZ = gz / 131.0;

  TemperaturaMPU = temperaturaRaw / 340.0 + 36.53;

//================ BMP280 =========================

  bmpTemp = bmp.readTemperature();
  presion = bmp.readPressure() / 100.0F;// dividimos entre 100.0f para convertir de Pascales a hectopascales
  altitud = bmp.readAltitude(presionReferencia);// se le pasa un valor de referencia de presion, para calcular la altitud, no le pasamos constantemente la presion porque no pudieramos ver la distancia que a subido el satelite

  // ============== para la maquina de estados =================

  if (altitud > alturaMaxima) {// si la altitud que se lea en el momento es mayor a alturamaxima
    alturaMaxima = altitud; // actualiza la altura maxima con el valor leido actual
  }
  
  if ((alturaMaxima - altitud) > margenTolerancia) { 
   /*

   se resta la altitudMaxima menos la altitud que se lea en el momento
   esto se hace para saber si esta callendo el satelite, por ejemplo:

   500 - 480 = 20 metros 

   ha bajado 20 metros desde su punto más alto

   se pone un margen por que la altitud tiene ruido electrico y no tendria chiste si solo se pone 
   altitud < alturaMaxima porque altiud puede cambiar con poco movimiento y puede hacer que el para caidas se abra con algun movimiento 

   asi que si el resultado de la resta es mayor a 3.0 m podemos decir que si bajo realmente el satelite
   */

  }

//=============== Magnetometro =====================
  if (qmc.isDataReady()) {// si los datos estan listos para leer
    if (!qmc.getRawMagnetic(&magX, &magY, &magZ)) {// guarda los datos en las variables de 16 bits, la funcion ocupa las direcciones de memoria de las variables, luego el if pregunta, no se leyeron correctamenete los datos? la misma funcion qmc.getRawMagnetic regresa true o false si no se leyeron correctamente
    Serial.println("Advertencia: fallo en lectura del magnetometro");
    }
  }
//================= Reloj ==========================
  unsigned long ms = millis();
  unsigned long segundosTotales = ms / 1000;
  int horas = segundosTotales / 3600;
  int minutos = (segundosTotales % 3600) / 60;
  int segundos = segundosTotales % 60;

  String horaTexto = String(horas);// convertimos a horas en string
if (horas < 10) {// si horas es menor de 10
  horaTexto = "0" + horaTexto;// le concatenamos 0 al inicio de la hora convertida en string
}

String minutoTexto = String(minutos);// convertimos a minutos a string
if (minutos < 10) {// si minutos es menor de 10
  minutoTexto = "0" + minutoTexto; //le concatenamos  0 al inicio de los minitos convertidos en string
}

String segundoTexto = String(segundos); // convertimos a segundos en string
if (segundos < 10) { // si segundos es menor de 10
  segundoTexto = "0" + segundoTexto;// concatenamos 0 al inicio de los segundos convertdios en string
}

String tiempoTexto = horaTexto + ":" + minutoTexto + ":" + segundoTexto;

String paquetesEnviadosTex = String(paquetesEnviados);// convertir paquetes enviados a string para enviarlo por lora y poderlo concatenar 
String TEAM_IDTex = String(TEAM_ID ); //convertimos el numero de equipo a string para enviarlo por lora y poderlo concatenar

// ======= Leer el voltaje de la bateria ==============

int lectura = analogRead(PIN_BATERIA);
float voltajeADC = (lectura / 4095.0) * referenciaReal;
float voltaje = voltajeADC * factorDivisor;
String voltajeTexto = String(voltaje, 2);// convertimos el valor del volaje a string para enviarlo por lora y poderlo concatenar, y dejamos solo dos decimales

// serial temporal 
  Serial.println("---Numero de equipo---");
  Serial.println("         "+TEAM_IDTex);
  Serial.println("---MPU-6050---                     ---BMP280---                 ---Magnetometro---");
  Serial.println("Acelerometro en g: X:              Temperatura: " + String(bmpTemp, 1)+ " °C         X:" + String(magX) + " Y:" + String(magY) + " Z:" + String(magZ));
  Serial.println(String(aceleracionX, 2) + "  Y:" + String(aceleracionY, 2) + "  Z:" + String(aceleracionZ, 2) +"            Presion: " + String(presion) + " hPa");
  Serial.println("Giroscopio en grados/s: X:         Altitud: " + String(altitud, 1) + " m");
  Serial.println(String(giroX) + " Y:" + String(giroY) + " Z:" + String(giroZ));
  Serial.println("Temp del MPU: " + String(TemperaturaMPU) + " °C");

    
    while (Serial1.available() > 0) {
    gps.encode(Serial1.read());
  }
    Serial.println("\n---GPS---");
  if (gps.location.isUpdated()) {//accedemos al sub-objeto del obejo gps, dentro del sub-objeto accdemos a la funcion isUpdated(), la funcion nos dice si tenemos o no una posicion nueva 
    Serial.print("Latitud: ");
    Serial.println(gps.location.lat(), 6);//obtenemos latitud, y le decimos que queremos 6 decimales
    Serial.print("Longitud: ");
    Serial.println(gps.location.lng(), 6);//obtenemos longitud, y le decimos que queremos 6 decimales
    Serial.print("Altitud: ");
    Serial.print(gps.altitude.meters()); // obtenemos altitud
    Serial.println(" m");
  } else {// caso contrario si no tenemos una posicion 
    Serial.print("Sin fix aun | Satelites: ");
    Serial.print(gps.satellites.value()); // la funcion value() regresa un número entero con la cantidad de satélites que el GPS está usando actualmente para calcular la posición
    Serial.print(" | Caracteres procesados: ");
    Serial.println(gps.charsProcessed());//la funcion charsProcessed() es un contador acumulativo, cuenta todos los caracteres que le hemoss ido pasando a gps.encode() desde que arrancó el programa
    //sin importar si tiene o no posicion
  }
  Serial.println("\n---Tiempo transcurrido---         ---Paquetes enviados---         ---Volataje de la bateria---");
  Serial.println("      "+tiempoTexto+"                               "+paquetesEnviadosTex+"                               "+voltajeTexto);
  Serial.println("----------------------------------------------------------------------------------\n");

//================ Antena NRF24 =====================

  while (Serial1.available() > 0) { // mientras serial1 tenga datos por leer 
    gps.encode(Serial1.read());     // lee byte por byte y se lo entrega a la funcion encode
  }

  String trama = TEAM_IDTex + "," + tiempoTexto + "," + paquetesEnviadosTex + "," + String(altitud, 1) + "," + String(bmpTemp, 1) + "," + voltajeTexto + "," + String(aceleracionX, 2) + "," + String(aceleracionY, 2) + "," + String(aceleracionZ, 2) + "," + estado + "," + String(giroX, 2) + "," + String(giroY, 2) + "," + String(giroZ, 2) + "," + String(TemperaturaMPU, 1) + "," + String(presion, 1) + "," + String(magX) + "," + String(magY) + "," + String(magZ) + "," + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6) + "," + String(gps.satellites.value()) + "," + "01";

  char mensaje[200];
  trama.toCharArray(mensaje, sizeof(mensaje));

  int longitud = strlen(mensaje);
  int offset = 0;
  bool enviado = true;

  while (offset < longitud) {
    int chunkLen = longitud - offset;
    if (chunkLen > 32) chunkLen = 32;

    if (!radio.write(mensaje + offset, chunkLen)) {
      enviado = false;
    }

    offset += chunkLen;
    delay(4);
  }

/*
Antes:
Estructura: claveEntre antenas: acelerómetro eje X, acelerómetro eje Y, acelerómetro eje Z, giroscopio eje X, giroscopio eje Y, giroscopio eje Z, TemperaturaMPU, temperatura del BMP280, presión atmosférica, altitud calculada por presión, magnetómetro eje X, magnetómetro eje Y, magnetómetro eje Z, latitud GPS, longitud GPS, satélites GPS

Despues:
Estructura: TEAM_ID, MISSION_TIME, PACKET_COUNT, ALTITUDE, TEMPERATURA, VOLTAGE, ACCEL_X, ACCEL_Y, ACCEL_Z, STATE, giroscopio eje X, giroscopio eje Y, giroscopio eje Z, TemperaturaMPU, presión atmosférica, magnetómetro eje X, magnetómetro eje Y, magnetómetro eje Z, latitud GPS, longitud GPS, satélites GPS, modo
*/

  if (enviado) {
    Serial.print("Enviado: ");
    Serial.println(mensaje);
    paquetesEnviados++; // incrementa 1 para el siguiente paquete enviado
  } else {
    Serial.println("Error al enviar");
  }

  Serial.println("----------------------------------------------------------------------------------");
// ===== Serial =====
//volver a poner aqui los prints

//=================== lector SD =============================================

if (SD.exists("DatosSatelite.txt")) {
  SD.remove("DatosSatelite.txt"); // se quito |O_TRUNC y se puso la funcion SD.remove
}

  File archivo;
  if (!(archivo = SD.open("DatosSatelite.txt", O_WRITE | O_CREAT))) { // si el archivo no se abrio correctamente, si no existe lo crea con O_CREAT, le da permisos para escribir en el archivo con O_WRITE

  Serial.println("El archivo no abrio");
  delay(500);
}
else{ // caso contrario si el archivo abrio correctamente

// con la funcion archivo.println escribimos en el archivo
  archivo.println("---Numero de equipo---");
  archivo.println("         "+TEAM_IDTex);
  archivo.println("---MPU-6050---                     ---BMP280---                 ---Magnetometro---");
  archivo.println("Acelerometro en g: X:              Temperatura: " + String(bmpTemp, 1)+ "           X: " + String(magX) + " Y: " + String(magY) + " Z:" + String(magZ));
  archivo.println(String(aceleracionX, 2) + "  Y:" + String(aceleracionY, 2) + "  Z:" + String(aceleracionZ, 2) +"            Presion: " + String(presion) + " hPa");
  archivo.println("Giroscopio en grados/s: X:         Altitud: " + String(altitud, 1) + " m");
  archivo.println(String(giroX) + " Y:" + String(giroY) + " Z:" + String(giroZ));
  archivo.println("Temp del MPU: " + String(TemperaturaMPU) + " °C");

  while (Serial1.available() > 0) {
  gps.encode(Serial1.read());
}

archivo.println("\n---GPS---");
if (gps.location.isUpdated()) {
  archivo.print("Latitud: ");
  archivo.println(gps.location.lat(), 6);
  archivo.print("Longitud: ");
  archivo.println(gps.location.lng(), 6);
  archivo.print("Altitud: ");
  archivo.print(gps.altitude.meters());
  archivo.println(" m");
} else {
  archivo.print("Sin fix aun | Satelites: ");
  archivo.print(gps.satellites.value());
  archivo.print(" | Caracteres procesados: ");
  archivo.println(gps.charsProcessed());
}
  archivo.println("\n---Tiempo transcurrido---         ---Paquetes enviados---         ---Volataje de la bateria---");
  archivo.println("      "+tiempoTexto+"                               "+paquetesEnviadosTex+"                               "+voltajeTexto);
  archivo.println("----------------------------------------------------------------------------------\n");

  archivo.close(); // importante cerrar el archivo simepre que tenerminemos de escirbir en el archivo
  delay(200); // delay antes de leer
}

// Leer archivo
  archivo = SD.open("DatosSatelite.txt");// abrimos el archivo 
  if (archivo) {// verfica si el archivo abrio bien 
  Serial.println("Datos del satelite en la SD:");
    while (archivo.available()) {//miestra el archivos todavia tenda datos por leer 
    byte caracter = archivo.read();
      Serial.write(caracter); // la funcion archivo.read() lee caracter por caracter y los imprimimos, el bucle while se repite asta que ya no tenga datos por leer
    }
    archivo.close();// despues de leer el archivo completo se cierra el archivo
  } else { // si el archivo no abre manda un mensaje de error
    Serial.println("Error al abrir archivo para leer");
  }
    delay(1000);
}

// ===== modo de simulacion =======
void ModoSimulacion(){

  // ===== Generamos un perfil de vuelo simulado, basado en el tiempo transcurrido =====
  unsigned long tiempoSimulado = millis() / 1000; // segundos desde que se activó

  float altitudSimulada;

  if (tiempoSimulado < 15) {
    // Fase de ascenso: sube rápido durante los primeros 15 segundos
    altitudSimulada = tiempoSimulado * 20.0; // sube ~20m por segundo, simulado
  } else {
    // Fase de descenso: después de 15s, empieza a bajar
    altitudSimulada = 300.0 - ((tiempoSimulado - 15) * 8.0); // baja ~8m por segundo
    if (altitudSimulada < 0) altitudSimulada = 0; // no dejamos que baje de 0
  }

  altitud = altitudSimulada; // sobreescribimos la variable global de altitud con el dato simulado

  // ===== El resto de los sensores, con valores simulados razonables =====
  aceleracionX = random(-10, 10) / 100.0; // pequeño ruido, entre -0.10 y 0.10
  aceleracionY = random(-10, 10) / 100.0;
  aceleracionZ = 1.0 + (random(-5, 5) / 100.0); // cercano a 1g (reposo), con ruido

  giroX = random(-50, 50) / 10.0;
  giroY = random(-50, 50) / 10.0;
  giroZ = random(-50, 50) / 10.0;

  TemperaturaMPU = 25.0 + (random(-20, 20) / 10.0); // entre 23 y 27 aprox
  bmpTemp = 24.0 + (random(-20, 20) / 10.0);
  presion = 1013.25 - (altitudSimulada / 8.3); // aproximación simple presión-altitud

  magX = random(-2000, 2000);
  magY = random(-2000, 2000);
  magZ = random(-2000, 2000);

  voltajeBateria = 4.0 - (tiempoSimulado / 1000.0); // simula descarga lenta de batería
  String voltajeTexto = String(voltajeBateria, 2);

  // ===== Reutilizamos la misma lógica de detección de apogeo, con los datos simulados =====
  if (altitud > alturaMaxima) {
    alturaMaxima = altitud;
  }

  if ((alturaMaxima - altitud) > margenTolerancia) {
    estado = "DESC";
  }

  // ===== Reloj (igual que en ModoNormal) =====
  unsigned long ms = millis();
  unsigned long segundosTotales = ms / 1000;
  int horas = segundosTotales / 3600;
  int minutos = (segundosTotales % 3600) / 60;
  int segundos = segundosTotales % 60;

  String horaTexto = String(horas);
  if (horas < 10) horaTexto = "0" + horaTexto;

  String minutoTexto = String(minutos);
  if (minutos < 10) minutoTexto = "0" + minutoTexto;

  String segundoTexto = String(segundos);
  if (segundos < 10) segundoTexto = "0" + segundoTexto;

  String tiempoTexto = horaTexto + ":" + minutoTexto + ":" + segundoTexto;

  paquetesEnviados++;
  String paquetesEnviadosTex = String(paquetesEnviados);
  String TEAM_IDTex = String(TEAM_ID);

  // ===== Print final en el mismo formato CSV que usa LoRa =====
  Serial.println("=== MODO SIMULACION ===");

  String trama = TEAM_IDTex + "," + tiempoTexto + "," + paquetesEnviadosTex + "," + String(altitud, 1) + "," + String(bmpTemp, 1) + "," + voltajeTexto + "," + String(aceleracionX, 2) + "," + String(aceleracionY, 2) + "," + String(aceleracionZ, 2) + "," + estado + "," + String(giroX, 2) + "," + String(giroY, 2) + "," + String(giroZ, 2) + "," + String(TemperaturaMPU, 1) + "," + String(presion, 1) + "," + String(magX) + "," + String(magY) + "," + String(magZ) + "," + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6) + "," + String(gps.satellites.value())+ "," + "00";

  char mensaje[200];
  trama.toCharArray(mensaje, sizeof(mensaje));

  int longitud = strlen(mensaje);
  int offset = 0;

  while (offset < longitud) {
    int chunkLen = longitud - offset;
    if (chunkLen > 32) chunkLen = 32;
    radio.write(mensaje + offset, chunkLen);
    offset += chunkLen;
    delay(4);
  }

  Serial.println(mensaje);
}

// ===== setup ===========
void setup() {
  Serial.begin(9600);
  while(!Serial);
  pixels.begin();// prepara el LED para usarse, pone el pin 16 como salida

  pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // Verde
  pixels.show();// manda los colores al LED y lo muestra, una vez que se ejecuta no cambia el color

  Serial1.setRX(1);// le decimos al pin 1 como debe comportarse
  Serial1.setTX(0); //le decimos al pin 0 como debe comportarse
  Serial1.begin(9600); //inicializamos la comunicacion serial1

  Wire.setSDA(4);  // le decimos al pin 4 como debe comportarse
  Wire.setSCL(5);  // le decimos al pin 5 como debe comportarse

  Wire.begin();// ocupamos inicializar manualmente la comunicacion SPI

// Sacar el MPU del modo suspensión, es decir lo activa 
  escribirRegistro(0x6B, 0x00);

// Configurar el rango del acelerómetro a ±16g
  escribirRegistro(0x1C, 0x18);

// se desactiva el modo maestro para que los datos pasen por XDA y XCL, esto permite que el MPU deje de controlar esos pines para que ahora lleguen datos por ahi
  escribirRegistro(0x6A, 0x00);

// Activar BYPASS_EN, significa que hay que conectar el SCL y SDA del arduino con XDA y XCL del MPU para que alla paso de datos
  escribirRegistro(0x37, 0x02);

  Serial.println("Iniciando BMP280...");

   if (!bmp.begin()) { // si no inicia correctamente 
    Serial.println("No se encontró el BMP280");
  }
  else{// si incia correctamente toma una muestra de referencia de la presion 
  Serial.println("BMP280 iniciado");

  //tomar una muestra de la presion una sola vez
  presionReferencia = bmp.readPressure() / 100.0F;
  }

  if (!qmc.begin()) {// si no inicia correctamente
    Serial.println("No se encontró el QMC5883P");
  }
  else{ // si inicia correctamente 
    Serial.println("QMC5883P iniciado");
  }
  

// Configuración deseada del magnetometro
  qmc.setMode(QMC5883P_MODE_NORMAL); // se usa QMC5883P_MODE_NORMAL para activar el sensor, si se pone QMC5883P_MODE_STANDBY se apaga el sensor
  qmc.setRange(QMC5883P_RANGE_8G); // Esto define el rango de sensibilidad del sensor, en Gauss (unidad de campo magnético), si se pone QMC5883P_RANGE_2G etecta campos magnéticos pequeños, con más precisión, 
  //si se pone QMC5883P_RANGE_8G  detecta campos magnéticos más grandes, con menos precisión

  SPI1.setRX(12); // le decimos al pin 12 como debe comportarse (como MISO)
  SPI1.setTX(11); // le decimos al pin 11 como debe comportarse (como MOSI)
  SPI1.setSCK(10); // le decimos al pin 10 como debe comportarse
  SPI1.begin();// inicializa la comunicacion SPI1 con los pines ya definidos

  //configurar los pines cs de la antena y el lector sd
  pinMode(CS_PIN, OUTPUT);// del lector
  pinMode(NRF_CSN, OUTPUT);// declaramos el pin CSN como salida

// se les manda una señal para que ambos empiezen desconectados de MOSI,MISO y CLK, para que los dispositivos no esten conectados al mismo tiempo y no alla confictos
  digitalWrite(CS_PIN, HIGH);    
  digitalWrite(NRF_CSN, HIGH);// ponemos el pi CSN del lora como HIGH para que inicie desconectado de los pines SPI

  Serial.println("Iniciando NRF24...");
  if (!radio.begin(&SPI1)) {
    Serial.println("NRF24L01 no detectado");
  }
  else{
  Serial.println("NRF24 detectado correctamente!");

  radio.setChannel(76);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MAX);
  radio.openWritingPipe((const byte*)"SAT01");
  radio.stopListening();

  Serial.println("Transmisor listo");
  }

//iniciar lector SD
   if (!SD.begin(CS_PIN, SPI1)) {  // si no inicia correctamente 
    Serial.println("Error al iniciar la SD");
    delay(500);
  }
  else{ // caso contrario si el lector SD inicia correctamente
    Serial.println("SD iniciada correctamente");
  }

  pinMode(PIN_BOTON, INPUT_PULLUP);// ponemos al pin en modo INPUT_PULLUP para el boton
}

void loop() {
  if (digitalRead(PIN_BOTON) == LOW) { // si está presionado
    modoNormal = !modoNormal; // invierte el valor (true pasa a false, o viceversa)
    delay(300); // evita que un solo clic cuente varias veces
  }
  if (modoNormal) {// si pasa a ser true 
    ModoNormal();
  } 
  else {// si esta en false desactiva el modo de simulacion
    ModoSimulacion();
  }
}
/*
Se comparten (los dos módulos al mismo pin de la RP2040):

SCK (CLK en la SD) va a GP10. cable Azul
MOSI (DI en la SD) va a GP11. Cable verde
MISO (DO en la SD) va a GP12. Cable Morado

No se comparten (cada módulo tiene el suyo):

CS de la SD va a GP13. cable blanco
CSN del NRF24 va a GP3. cable naranja
CE del NRF24 va a GP2. Este no es parte del SPI, es un control propio del radio. cable amarillo
*/

/*
NOS SOBRO MEMORIA FLASH Y RAM:
Flash:  5% usado   95% libre para código
RAM:    4% usado   96% libre para trabajo temporal

*/