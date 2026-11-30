<<<<<<< HEAD
//librerias
#include <Adafruit_QMC5883P.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <TinyGPS++.h>
#include <SPI.h>
#include <SD.h>
=======
// ==============================================================================
//  SKETCH DE PRUEBA DEDICADO PARA MÓDULO/ANTENA NRF24L01 (RP2040)
//  Baudrate Monitor Serie: 115200
// ==============================================================================

#include <SPI.h>
>>>>>>> 266cd5f6ea1100784776b727c35d2e957193a293
#include <RF24.h>
#include <Adafruit_NeoPixel.h>

// Asignación de pines SPI1 y Control NRF24
#define SPI1_SCK_PIN  10
#define SPI1_MOSI_PIN 11
#define SPI1_MISO_PIN 12
#define CS_SD_PIN     13  // Pin CS de MicroSD (Se desactivará para no interferir)
#define NRF_CE_PIN    2
#define NRF_CSN_PIN   3

<<<<<<< HEAD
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

// ===== Estados del satelite (son los textos que van en el campo STATE de la trama) =====
// el reglamento (TR-02 / Anexo A ICD) documenta WAIT/DESC/LAND, por eso se transmiten asi.
// si se cambian a codigos de 4 caracteres en español (por ejemplo ESPE/DESC/ATER) hay que
// documentarlo en el Anexo A y cambiar SOLO estas 3 lineas, el resto del codigo usa estos nombres
#define ESTADO_ESPERA "WAIT"      // en espera, en tierra o subiendo
#define ESTADO_DESCENSO "DESC"    // ya paso el apogeo y va bajando
#define ESTADO_ATERRIZAJE "LAND"  // ya llego al suelo

// ===== Opciones de compilacion =====
// ##################################################################################
// IMPORTANTE: poner en 0 antes de cargar el codigo final de competencia
// ##################################################################################
#define DEBUG 0 // 1 = imprime por el monitor serial (solo para pruebas con USB), 0 = no se usa Serial para nada (modo competencia)

// ##################################################################################
// IMPORTANTE: poner en 0 antes de cargar el codigo final de competencia
// ##################################################################################
#define MODO_PRUEBA_MESA 1 // 1 = umbrales chicos para probar con la mano o en la mesa, 0 = umbrales de competencia (dron a 50 m)
#define BORRAR_AL_ARRANCAR 1 // 1 = borra VUELO.CSV en cada encendido, 0 = conserva el historial y solo marca el arranque (asi un reinicio en pleno vuelo no borra los datos)
#define ARCHIVO_CSV "VUELO.CSV" // nombre del archivo donde se guardan los datos en la SD

// ===== Periodos de las tareas (en milisegundos), se controlan con millis() en lugar de delay() =====
const unsigned long PERIODO_SENSORES = 100;       // cada cuanto se leen los sensores y se actualiza la maquina de estados
const unsigned long PERIODO_ENVIO = 900;          // cada cuanto se arma la trama, se manda por radio y se guarda en la SD
// el reglamento (FSR-01) pide AL MENOS 1 Hz (una trama por segundo), se usa 900 ms y no 1000 ms para tener margen:
// si alguna vuelta del loop se atrasa (por ejemplo radio.write esperando los ACK) igual se mandan mas de 1 trama por segundo
const unsigned long PERIODO_REVISAR_RADIO = 1000; // cada cuanto se revisa si el NRF24 se reinicio (por ejemplo por una caida de voltaje)
const unsigned long PERIODO_REINTENTO_SD = 30000; // cada cuanto se vuelve a intentar SD.begin si la SD fallo (solo en espera, ver enviarDatos)
const unsigned long TIEMPO_BLOQUEO_BOTON = 300;   // despues de un cambio del boton se ignora durante 300 ms (reemplaza al delay(300), evita que un clic cuente varias veces)
const unsigned long PERIODO_PARPADEO = 250;       // medio periodo del parpadeo del LED cuando hay una falla (250 ms prendido, 250 ms apagado)

// ===== Constantes de la maquina de estados =====
const int MUESTRAS_PROMEDIO = 5;                  // numero de muestras del promedio movil de la altitud (5 muestras x 100 ms = 0.5 s de ventana)
#if MODO_PRUEBA_MESA
// umbrales de prueba: levantarlo ~2 m con la mano y bajarlo al piso ya pasa por los 3 estados
const float ALTURA_MIN_DESPEGUE = -1000.0;  // desactivado en pruebas de mano (el cero del BMP se mueve)
const float MARGEN_DESCENSO = 0.4;          // metros que debe BAJAR en 1 s para considerar descenso
#else
// umbrales de competencia: el dron lo sube a 50 m (AGL) y lo suelta
const float ALTURA_MIN_DESPEGUE = 20.0;     // metros, la altura maxima debe pasar de esto para considerar que si despego
const float MARGEN_DESCENSO = 2.0;          // metros que debe BAJAR en 1 s para considerar descenso
#endif
const unsigned long TIEMPO_CONFIRMA_DESCENSO = 300;   // ms, la condicion de descenso se debe cumplir este tiempo seguido para pasar a ESTADO_DESCENSO (en una caida corta de mano la condicion dura menos de 1 s)
const int MUESTRAS_HISTORIAL = 10;          // 10 muestras x 100 ms = 1 s hacia atras
const float CAMBIO_MAX_ATERRIZAJE = 1.0;              // metros, si la altitud se mueve menos que esto se considera que esta quieto
const unsigned long TIEMPO_CONFIRMA_ATERRIZAJE = 4000; // ms, debe estar quieto este tiempo seguido para pasar a ESTADO_ATERRIZAJE
const float ALTURA_MAX_ATERRIZAJE = 15.0;             // metros, solo puede aterrizar si esta cerca del suelo (por debajo de esta altitud)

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
float bufferAltitud[MUESTRAS_PROMEDIO]; // aqui se guardan las ultimas 5 altitudes para el promedio movil
int indiceAltitud = 0;                  // posicion del buffer donde se guarda la siguiente muestra
int muestrasAltitud = 0;                // cuantas muestras validas tiene el buffer (al inicio tiene menos de 5)
float altitudFiltrada = 0;              // altitud ya promediada, es la que se usa para decidir los estados
bool contandoDescenso = false;          // true mientras se esta cumpliendo la condicion de descenso
unsigned long inicioConfirmaDescenso = 0;   // momento en que empezo a cumplirse la condicion de descenso
float altitudReferenciaAterrizaje = 0;      // altitud contra la que se compara si se sigue moviendo
unsigned long inicioConfirmaAterrizaje = 0; // momento desde el que la altitud no se ha movido mas de 1 m
float historialAltitud[MUESTRAS_HISTORIAL]; // altitudes filtradas del ultimo segundo
int indiceHistorial = 0;
int muestrasHistorial = 0;
float cambio1s = 0;                         // cuanto cambio la altura en el ultimo segundo (negativo = bajando)

//variable para leer el voltaje de la bateria
float voltajeBateria = 0.0;
float referenciaReal = 13.04;
float factorDivisor = 5.0;

//variable para leer el estado del satelite
String estado = ESTADO_ESPERA;

//variable global para los modos, normal o simulado
bool modoNormal = true;// empieza en true para tener por defecto el modo normal activado
unsigned long inicioSimulacion = 0; // momento (millis) en que se entro al modo simulacion, para que el perfil siempre empiece desde cero

//variables para saber si la radio y la SD funcionan
bool radioOk = false;
bool sdOk = false;

//variables de tiempo de cada tarea, guardan la ultima vez que se ejecuto
unsigned long ultimoSensores = 0;
unsigned long ultimoEnvio = 0;
unsigned long ultimoRevisionRadio = 0;
unsigned long ultimoReintentoSD = 0;
unsigned long ultimoCambioBoton = 0;

//variable para el boton, true mientras se mantiene presionado, asi solo cambia de modo una vez por pulsacion
bool botonPresionado = false;

//variable para el LED, guarda el color que tiene ahorita para no mandarlo otra vez si no cambia
uint32_t colorActualLED = 0xFFFFFFFF;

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

// ============== para la maquina de estados =================
// la usan los dos modos (normal y simulacion), solo cambia de donde sale la variable altitud
// los estados solo avanzan en un sentido: espera -> descenso -> aterrizaje (ESTADO_ESPERA -> ESTADO_DESCENSO -> ESTADO_ATERRIZAJE)
void actualizarEstado() {

  // ===== promedio movil de 5 muestras para quitar el ruido del BMP280 =====
  bufferAltitud[indiceAltitud] = altitud; // guardamos la muestra nueva encima de la mas vieja
  indiceAltitud = (indiceAltitud + 1) % MUESTRAS_PROMEDIO; // avanzamos el indice y si llega a 5 regresa a 0
  if (muestrasAltitud < MUESTRAS_PROMEDIO) { // al inicio todavia no hay 5 muestras
    muestrasAltitud++;
  }

  float suma = 0;
  for (int i = 0; i < muestrasAltitud; i++) {
    suma += bufferAltitud[i];
  }
  altitudFiltrada = suma / muestrasAltitud; // promedio solo de las muestras que ya hay

  if (altitudFiltrada > alturaMaxima) {// si la altitud filtrada es mayor a alturamaxima
    alturaMaxima = altitudFiltrada; // actualiza la altura maxima con el valor filtrado
  }

  // ===== historial de 1 s para saber cuanto cambio la altura =====
  float altitudHace1s = historialAltitud[indiceHistorial]; // la muestra mas vieja, la de hace 1 s
  bool historialLleno = (muestrasHistorial >= MUESTRAS_HISTORIAL); // se evalua ANTES de guardar la nueva
  historialAltitud[indiceHistorial] = altitudFiltrada;
  indiceHistorial = (indiceHistorial + 1) % MUESTRAS_HISTORIAL;
  if (muestrasHistorial < MUESTRAS_HISTORIAL) {
    muestrasHistorial++;
  }
  cambio1s = altitudFiltrada - altitudHace1s; // negativo = esta bajando

  unsigned long ahora = millis();

  if (estado == ESTADO_ESPERA) { // en espera: revisamos si ya paso el apogeo y empezo a bajar
   /*
   se resta la altitud filtrada actual menos la altitud filtrada de hace 1 s (cambio1s)
   esto se hace para saber si esta callendo el satelite, por ejemplo:

   480 - 483 = -3 metros

   bajo 3 metros en el ultimo segundo, si baja mas de MARGEN_DESCENSO se considera descenso
   asi no importa que el cero del BMP se mueva con el tiempo, porque solo se compara contra 1 s atras

   el historial debe estar lleno (ya hay 1 s de muestras) para que la comparacion sea valida,
   ademas la altura maxima debe pasar de ALTURA_MIN_DESPEGUE (en pruebas de mano esta desactivado),
   y la condicion se debe mantener TIEMPO_CONFIRMA_DESCENSO seguidos para que un solo pico no cuente
   */
    bool bajando = historialLleno && (alturaMaxima > ALTURA_MIN_DESPEGUE) && (cambio1s < -MARGEN_DESCENSO);

    if (bajando) {
      if (!contandoDescenso) { // apenas empezo a cumplirse, arrancamos el temporizador
        contandoDescenso = true;
        inicioConfirmaDescenso = ahora;
      }
      else if (ahora - inicioConfirmaDescenso >= TIEMPO_CONFIRMA_DESCENSO) { // ya se cumplio el tiempo seguido
        estado = ESTADO_DESCENSO;
        altitudReferenciaAterrizaje = altitudFiltrada; // preparamos la deteccion de aterrizaje desde aqui
        inicioConfirmaAterrizaje = ahora;
      }
    }
    else { // si deja de cumplirse se reinicia el temporizador
      contandoDescenso = false;
    }
  }
  else if (estado == ESTADO_DESCENSO) { // en descenso: revisamos si ya llego al suelo
    // si se movio mas de 1 m o todavia esta alto, reiniciamos el temporizador desde la altitud actual
    if (fabs(altitudFiltrada - altitudReferenciaAterrizaje) > CAMBIO_MAX_ATERRIZAJE || altitudFiltrada >= ALTURA_MAX_ATERRIZAJE) {
      altitudReferenciaAterrizaje = altitudFiltrada;
      inicioConfirmaAterrizaje = ahora;
    }
    else if (ahora - inicioConfirmaAterrizaje >= TIEMPO_CONFIRMA_ATERRIZAJE) { // lleva 4 s quieto y cerca del suelo
      estado = ESTADO_ATERRIZAJE;
    }
  }
  // en aterrizaje ya no se hace nada, se queda ahi
}

// reinicia la maquina de estados, se usa al cambiar de modo con el boton
void reiniciarMaquinaEstados() {
  estado = ESTADO_ESPERA;
  alturaMaxima = 0;
  indiceAltitud = 0;
  muestrasAltitud = 0; // con esto el promedio movil empieza vacio otra vez
  altitudFiltrada = 0;
  contandoDescenso = false;
  inicioConfirmaDescenso = 0;
  altitudReferenciaAterrizaje = 0;
  inicioConfirmaAterrizaje = 0;
  indiceHistorial = 0;
  muestrasHistorial = 0;
  cambio1s = 0;
}

// ======= modo normal =========
// se llama en cada vuelta del loop, adentro decide con millis() si ya toca leer los sensores o enviar
void ModoNormal(){
  // ===== cada PERIODO_SENSORES (100 ms): leer los sensores reales y actualizar la maquina de estados =====
  if (millis() - ultimoSensores >= PERIODO_SENSORES) {
    ultimoSensores = millis();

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

  //=============== Magnetometro =====================
    if (qmc.isDataReady()) {// si los datos estan listos para leer
      if (!qmc.getRawMagnetic(&magX, &magY, &magZ)) {// guarda los datos en las variables de 16 bits, la funcion ocupa las direcciones de memoria de las variables, luego el if pregunta, no se leyeron correctamenete los datos? la misma funcion qmc.getRawMagnetic regresa true o false si no se leyeron correctamente
#if DEBUG
      Serial.println("Advertencia: fallo en lectura del magnetometro");
#endif
      }
    }

  // ======= Leer el voltaje de la bateria ==============

    int lectura = analogRead(PIN_BATERIA);
    float voltajeADC = (lectura / 4095.0) * referenciaReal;
    float voltaje = voltajeADC * factorDivisor;
    voltajeBateria = voltaje; // lo guardamos en la global para que la funcion de envio lo use igual en los dos modos

    // ============== para la maquina de estados =================
    actualizarEstado(); // decide espera, descenso o aterrizaje con la altitud que se acaba de leer
  }

  // ===== cada PERIODO_ENVIO (900 ms): reloj, trama, radio y SD =====
  if (millis() - ultimoEnvio >= PERIODO_ENVIO) {
    ultimoEnvio = millis(); // se guarda ANTES de enviar, asi lo que tarde el envio no atrasa la siguiente trama
    enviarDatos();
  }
}

// ===== modo de simulacion =======
// se llama en cada vuelta del loop igual que ModoNormal, pero en lugar de leer los sensores genera datos simulados
void ModoSimulacion(){

  // ===== cada PERIODO_SENSORES (100 ms): generar los datos simulados (igual que se leen los sensores en ModoNormal) =====
  if (millis() - ultimoSensores >= PERIODO_SENSORES) {
    ultimoSensores = millis();

    // ===== Generamos un perfil de vuelo simulado, basado en el tiempo transcurrido =====
    unsigned long tiempoSimulado = (millis() - inicioSimulacion) / 1000; // segundos desde que se activó el modo simulacion (siempre arranca en 0)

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

    // ===== Reutilizamos la misma lógica de detección de apogeo, con los datos simulados =====
    // con este perfil: espera mientras sube, descenso a los ~17 s y aterrizaje a los ~57 s
    actualizarEstado();
  }

  // ===== Reloj (igual que en ModoNormal) =====
  // el reloj, la trama (con modo "00"), el radio y la SD los hace enviarDatos(), la misma funcion que usa ModoNormal
  if (millis() - ultimoEnvio >= PERIODO_ENVIO) {
    ultimoEnvio = millis(); // se guarda ANTES de enviar, asi lo que tarde el envio no atrasa la siguiente trama
    enviarDatos();
  }
}

// ============== para la antena NRF24 =================
// configuracion del radio, se usa en el setup y cuando se detecta que el chip se reinicio
void configurarRadio() {
  radio.setChannel(76);
  radio.setDataRate(RF24_250KBPS);
  radio.setPALevel(RF24_PA_MAX);
  radio.openWritingPipe((const byte*)"SAT01");
  radio.stopListening();
}

// revisa si el NRF24 se reinicio (por ejemplo por un bajon de voltaje), si se reinicio pierde la configuracion y regresa al canal por defecto
void revisarRadio() {
  if (!radioOk || !radio.isChipConnected() || radio.getChannel() != 76) {
    radioOk = radio.begin(&SPI1); // lo volvemos a iniciar, si no estaba conectado al arrancar tambien lo intenta aqui
    if (radioOk) {
      configurarRadio();
    }
#if DEBUG
    Serial.println(radioOk ? "NRF24 reconfigurado" : "NRF24 sigue sin responder");
#endif
  }
}

// ============== para el lector SD =================
// monta la SD y prepara VUELO.CSV, regresa true si todo salio bien
bool iniciarSD(bool esArranque) {
  if (!SD.begin(CS_PIN, SPI1)) {  // si no inicia correctamente
#if DEBUG
    Serial.println("Error al iniciar la SD");
#endif
    return false;
  }

#if BORRAR_AL_ARRANCAR
  if (esArranque && SD.exists(ARCHIVO_CSV)) {
    SD.remove(ARCHIVO_CSV); // solo se borra en el setup, nunca en un reintento
  }
#endif

  bool archivoNuevo = !SD.exists(ARCHIVO_CSV); // el encabezado solo se escribe si el archivo no existe, para no repetirlo en cada encendido

  File archivo = SD.open(ARCHIVO_CSV, FILE_WRITE); // FILE_WRITE abre en modo agregar (escribe al final) y si no existe lo crea
  if (!archivo) {
    return false;
  }

  if (archivoNuevo) {
    // encabezado con los nombres de las 22 columnas, en el mismo orden que la trama
    archivo.println("TEAM_ID,MISSION_TIME,PACKET_COUNT,ALTITUDE,TEMPERATURE,VOLTAGE,ACCEL_X,ACCEL_Y,ACCEL_Z,STATE,GYRO_X,GYRO_Y,GYRO_Z,TEMP_MPU,PRESSURE,MAG_X,MAG_Y,MAG_Z,GPS_LAT,GPS_LNG,GPS_SATS,MODE");
  }

#if !BORRAR_AL_ARRANCAR
  if (esArranque) {
    archivo.println("ARRANQUE," + String(millis())); // marca cada encendido para saber si hubo un reinicio en pleno vuelo
  }
#endif

  archivo.close(); // importante cerrar el archivo simepre que tenerminemos de escirbir en el archivo
#if DEBUG
  Serial.println("SD iniciada correctamente");
#endif
  return true;
}

// ============== envio de datos =================
// arma la trama, la manda por radio y la guarda en la SD, la usan los dos modos, se llama cada PERIODO_ENVIO
void enviarDatos() {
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
String voltajeTexto = String(voltajeBateria, 2);// convertimos el valor del volaje a string para enviarlo por lora y poderlo concatenar, y dejamos solo dos decimales

#if DEBUG
// serial temporal
  Serial.println("---Numero de equipo---");
  Serial.println("         "+TEAM_IDTex);
  Serial.println("---MPU-6050---                     ---BMP280---                 ---Magnetometro---");
  Serial.println("Acelerometro en g: X:              Temperatura: " + String(bmpTemp, 1)+ " °C         X:" + String(magX) + " Y:" + String(magY) + " Z:" + String(magZ));
  Serial.println(String(aceleracionX, 2) + "  Y:" + String(aceleracionY, 2) + "  Z:" + String(aceleracionZ, 2) +"            Presion: " + String(presion) + " hPa");
  Serial.println("Giroscopio en grados/s: X:         Altitud: " + String(altitud, 1) + " m");
  Serial.println(String(giroX) + " Y:" + String(giroY) + " Z:" + String(giroZ));
  Serial.println("Temp del MPU: " + String(TemperaturaMPU) + " °C");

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
  Serial.println("Estado: " + estado + "   Altitud filtrada: " + String(altitudFiltrada, 1) + " m   Altura maxima: " + String(alturaMaxima, 1) + " m");
  Serial.println("----------------------------------------------------------------------------------\n");
#endif

//================ Antena NRF24 =====================

  // el ultimo campo es el modo: "01" = normal, "00" = simulacion
  String modoTexto = "01"; // modo normal
  if (!modoNormal) { // si esta en modo simulacion
    modoTexto = "00";
  }

  // 22 campos, ejemplo: 72524-17,00:40:46,1719,1.8,24.5,7.95,0.45,0.86,0.29,WAIT,-14.67,4.16,5.39,42.2,844.3,273,1803,1090,0.000000,0.000000,0,01
  String trama = TEAM_IDTex + "," + tiempoTexto + "," + paquetesEnviadosTex + "," + String(altitud, 1) + "," + String(bmpTemp, 1) + "," + voltajeTexto + "," + String(aceleracionX, 2) + "," + String(aceleracionY, 2) + "," + String(aceleracionZ, 2) + "," + estado + "," + String(giroX, 2) + "," + String(giroY, 2) + "," + String(giroZ, 2) + "," + String(TemperaturaMPU, 1) + "," + String(presion, 1) + "," + String(magX) + "," + String(magY) + "," + String(magZ) + "," + String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6) + "," + String(gps.satellites.value()) + "," + modoTexto;

  char mensaje[200];
  trama.toCharArray(mensaje, sizeof(mensaje));

  int longitud = strlen(mensaje);
  int offset = 0;
  bool enviado = radioOk; // si el radio no inicio no se intenta transmitir, pero el resto del programa sigue funcionando

  while (radioOk && offset < longitud) {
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
Estructura: claveEntre antenas: acelerómetro eje X, aacelerómetro eje Y, acelerómetro eje Z, giroscopio eje X, giroscopio eje Y, giroscopio eje Z, TemperaturaMPU, temperatura del BMP280, presión atmosférica, altitud calculada por presión, magnetómetro eje X, magnetómetro eje Y, magnetómetro eje Z, latitud GPS, longitud GPS, satélites GPS

Despues:
Estructura: TEAM_ID, MISSION_TIME, PACKET_COUNT, ALTITUDE, TEMPERATURA, VOLTAGE, ACCEL_X, ACCEL_Y, ACCEL_Z, STATE, giroscopio eje X, giroscopio eje Y, giroscopio eje Z, TemperaturaMPU, presión atmosférica, magnetómetro eje X, magnetómetro eje Y, magnetómetro eje Z, latitud GPS, longitud GPS, satélites GPS, modo
*/

#if DEBUG
  if (!modoNormal) { // marca de modo antes de la trama, como en el ModoSimulacion original
    Serial.println("=== MODO SIMULACION ===");
  }
#endif

  if (enviado) {
#if DEBUG
    Serial.print("Enviado: ");
    Serial.println(mensaje); // la trama tal cual se mando, igual en los dos modos (solo cambia el ultimo campo 01/00)
#endif
    paquetesEnviados++; // incrementa 1 para el siguiente paquete enviado
  } else {
#if DEBUG
    Serial.print("Error al enviar: ");
    Serial.println(mensaje); // la trama que se intento mandar, para verla aunque el receptor este apagado
#endif
  }

//=================== lector SD =============================================
// se escribe despues del radio para que la SD nunca retrase la transmision

  if (sdOk) { // si la SD fallo no se intenta escribir
    File archivo = SD.open(ARCHIVO_CSV, FILE_WRITE); // abre en modo agregar, escribe al final del archivo
    if (archivo) {
      archivo.println(mensaje); // UNA linea CSV con los mismos campos que la trama
      archivo.close(); // importante cerrar el archivo simepre que tenerminemos de escirbir en el archivo
    } else { // si no abrio, probablemente se salio la SD, la marcamos como fallida para que se reintente
      sdOk = false;
#if DEBUG
      Serial.println("El archivo no abrio");
#endif
    }
  }
  // reintenta montar la SD cada 30 s, justo despues de transmitir, pero SOLO en espera (en tierra):
  // SD.begin puede bloquear hasta ~2 s con una tarjeta dañada y en vuelo eso retrasaria el radio,
  // asi que en descenso y aterrizaje se prefiere no tener SD a perder tramas de telemetria
  else if (estado == ESTADO_ESPERA && millis() - ultimoReintentoSD >= PERIODO_REINTENTO_SD) {
    ultimoReintentoSD = millis();
    SD.end(false); // false = no apaga SPI1, porque lo comparte con el radio
    sdOk = iniciarSD(false);
  }

#if DEBUG
  // una sola linea compacta por envio, para seguir el vuelo facil en el monitor serial
  // va al final para que radio y sd muestren como quedaron despues de este envio
  // cDesc = ms que lleva cumpliendose la condicion de descenso (pasa a DESC al llegar a TIEMPO_CONFIRMA_DESCENSO), 0 si no se cumple
  // refLand = altitud de referencia para detectar el aterrizaje (solo se usa en DESC)
  unsigned long tiempoContandoDescenso = contandoDescenso ? (millis() - inicioConfirmaDescenso) : 0;
  Serial.println("[" + tiempoTexto + "] ENVIO:" + (enviado ? "OK" : "ERROR") + " pkt:" + paquetesEnviadosTex
                 + " | alt:" + String(altitud, 1) + " filt:" + String(altitudFiltrada, 2) + " max:" + String(alturaMaxima, 2) + " cam1s:" + String(cambio1s, 2)
                 + " cDesc:" + String(tiempoContandoDescenso) + "ms refLand:" + String(altitudReferenciaAterrizaje, 2)
                 + " | " + estado
                 + " | modo:" + (modoNormal ? "NORMAL" : "SIM")
                 + " | T:" + String(bmpTemp, 1) + " P:" + String(presion, 1)
                 + " | acc:" + String(aceleracionX, 2) + "," + String(aceleracionY, 2) + "," + String(aceleracionZ, 2)
                 + " | gyr:" + String(giroX, 1) + "," + String(giroY, 1) + "," + String(giroZ, 1)
                 + " | mag:" + String(magX) + "," + String(magY) + "," + String(magZ)
                 + " | V:" + voltajeTexto
                 + " | sats:" + String(gps.satellites.value())
                 + " | radio:" + (radioOk ? "OK" : "FALLA") + " sd:" + (sdOk ? "OK" : "FALLA"));
#endif
}

// ============== LED indicador =================
// verde = espera, azul = descenso, rojo = aterrizaje, parpadeo magenta = falla el radio, parpadeo amarillo = falla la SD
void actualizarLED() {
  bool encendido = ((millis() / PERIODO_PARPADEO) % 2) == 0; // cambia entre true y false cada PERIODO_PARPADEO, sin delay
  uint32_t color;

  if (!radioOk) { // el radio tiene prioridad porque sin radio no llegan datos a tierra
    color = encendido ? pixels.Color(255, 0, 255) : 0; // magenta
  }
  else if (!sdOk) {
    color = encendido ? pixels.Color(255, 255, 0) : 0; // amarillo
  }
  else if (estado == ESTADO_ESPERA) {
    color = pixels.Color(0, 255, 0); // verde
  }
  else if (estado == ESTADO_DESCENSO) {
    color = pixels.Color(0, 0, 255); // azul
  }
  else {
    color = pixels.Color(255, 0, 0); // rojo fijo, ESTADO_ATERRIZAJE
  }

  if (color != colorActualLED) { // solo mandamos el color si cambio, para no estar actualizando el LED en cada vuelta del loop
    pixels.setPixelColor(0, color);
    pixels.show();
    colorActualLED = color;
  }
}

// ===== setup ===========
void setup() {
#if DEBUG
  Serial.begin(9600);// ya no se espera a que se abra el monitor serial, sin USB el satelite se quedaria congelado
#endif
  pixels.begin();// prepara el LED para usarse, pone el pin 16 como salida
  pixels.setBrightness(40);// baja el brillo para que no deslumbre ni gaste bateria

  pixels.setPixelColor(0, pixels.Color(0, 255, 0)); // Verde
  pixels.show();// manda los colores al LED y lo muestra, una vez que se ejecuta no cambia el color

  Serial1.setRX(1);// le decimos al pin 1 como debe comportarse
  Serial1.setTX(0); //le decimos al pin 0 como debe comportarse
  Serial1.setFIFOSize(1024);// buffer de recepcion mas grande, para no perder datos del GPS mientras se transmite o se escribe en la SD
  Serial1.begin(9600); //inicializamos la comunicacion serial1
=======
RF24 radio(NRF_CE_PIN, NRF_CSN_PIN);
const byte DIRECCION_CANAL[6] = "SAT01"; // Canal de prueba del satélite

unsigned long contadorPaquetes = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 4000); // Esperar Serial Monitor

  Serial.println("\n==============================================");
  Serial.println("  PRUEBA DEDICADA DE EMISIÓN NRF24L01 (RP2040)");
  Serial.println("==============================================\n");
>>>>>>> 266cd5f6ea1100784776b727c35d2e957193a293

  // 1. Desactivar pin CS de la MicroSD por seguridad si comparte el bus SPI1
  pinMode(CS_SD_PIN, OUTPUT);
  digitalWrite(CS_SD_PIN, HIGH);

  // 2. Configurar bus SPI1 en la Raspberry Pi Pico
  SPI1.setSCK(SPI1_SCK_PIN);
  SPI1.setTX(SPI1_MOSI_PIN);
  SPI1.setRX(SPI1_MISO_PIN);
  SPI1.begin();

<<<<<<< HEAD
// Sacar el MPU del modo suspensión, es decir lo activa
  escribirRegistro(0x6B, 0x00);

// Configurar el rango del acelerómetro a ±16g
  escribirRegistro(0x1C, 0x18);

// se desactiva el modo maestro para que los datos pasen por XDA y XCL, esto permite que el MPU deje de controlar esos pines para que ahora lleguen datos por ahi
  escribirRegistro(0x6A, 0x00);

// Activar BYPASS_EN, significa que hay que conectar el SCL y SDA del arduino con XDA y XCL del MPU para que alla paso de datos
  escribirRegistro(0x37, 0x02);

#if DEBUG
  Serial.println("Iniciando BMP280...");
#endif

   if (!bmp.begin()) { // si no inicia correctamente
#if DEBUG
    Serial.println("No se encontró el BMP280");
#endif
  }
  else{// si incia correctamente toma una muestra de referencia de la presion
#if DEBUG
  Serial.println("BMP280 iniciado");
#endif

  //tomar una muestra de la presion una sola vez
  presionReferencia = bmp.readPressure() / 100.0F;
  }

  if (!qmc.begin()) {// si no inicia correctamente
#if DEBUG
    Serial.println("No se encontró el QMC5883P");
#endif
  }
  else{ // si inicia correctamente
#if DEBUG
    Serial.println("QMC5883P iniciado");
#endif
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

#if DEBUG
  Serial.println("Iniciando NRF24...");
#endif
  for (int intento = 0; intento < 5 && !radioOk; intento++) { // hasta 5 intentos, a veces el NRF24 tarda en despertar al encender
    delay(200); // aqui si se vale delay porque es el setup
    radioOk = radio.begin(&SPI1);
  }

  if (!radioOk) {
#if DEBUG
    Serial.println("NRF24L01 no detectado");
#endif
  }
  else{
#if DEBUG
  Serial.println("NRF24 detectado correctamente!");
#endif

  configurarRadio();

#if DEBUG
  Serial.println("Transmisor listo");
#endif
  }

//iniciar lector SD
  sdOk = iniciarSD(true); // si falla, sdOk queda en false y enviarDatos lo reintenta cada 30 s (solo en espera)
  ultimoReintentoSD = millis();
  /*

  el pin DIO0
  En modo TRANSMISIÓN el DIO0 se activa cuando TERMINÓ de transmitir el paquete
  En modo RECEPCIÓN el DIO0 se activa cuando LLEGÓ un paquete nuevo, por ejemplo:

  en el emisor:
  Cuando llamamos LoRa.endPacket(), la funcion internamente puede usar el DIO0 para saber cuándo terminó realmente de transmitir el paquete por aire,
  en vez de solo asumir un tiempo fijo.

  en el receptor:
  Cuando llamamos LoRa.parsePacket(), la funcion puede usar el DIO0 para saber inmediatamente cuándo llegó un paquete nuevo,
  en vez de estar constantemente revisando registros internos del chip.
  */

  pinMode(PIN_BOTON, INPUT_PULLUP);// ponemos al pin en modo INPUT_PULLUP para el boton
}

void loop() {
  if (digitalRead(PIN_BOTON) == LOW) { // si está presionado
    if (!botonPresionado && millis() - ultimoCambioBoton >= TIEMPO_BLOQUEO_BOTON) { // solo la primera vez de esta pulsacion y si ya pasaron 300 ms (en lugar del delay(300))
      botonPresionado = true; // mientras lo mantengan presionado ya no vuelve a entrar aqui
      ultimoCambioBoton = millis();
      modoNormal = !modoNormal; // invierte el valor (true pasa a false, o viceversa)
      reiniciarMaquinaEstados(); // cada modo empieza en espera, sin altura maxima ni promedio viejo
      if (modoNormal) {
        presionReferencia = bmp.readPressure() / 100.0F; // al regresar al modo normal se vuelve a tomar la presion de referencia
#if DEBUG
        Serial.println("=== MODO NORMAL ==="); // se imprime una sola vez, al cambiar de modo
#endif
      }
      else {
        inicioSimulacion = millis(); // el perfil simulado empieza desde cero
#if DEBUG
        Serial.println("=== MODO SIMULACION ==="); // se imprime una sola vez, al cambiar de modo
#endif
      }
    }
  }
  else if (botonPresionado && millis() - ultimoCambioBoton >= TIEMPO_BLOQUEO_BOTON) { // lo soltaron: se libera, tambien con 300 ms de bloqueo para que el rebote al soltar no cuente como otro clic
    botonPresionado = false;
    ultimoCambioBoton = millis();
  }

  if (modoNormal) {// si pasa a ser true 
    ModoNormal(); // adentro lee los sensores cada 100 ms y envia cada PERIODO_ENVIO
  } 
  else {// si esta en false desactiva el modo de simulacion
    ModoSimulacion(); // igual que ModoNormal pero con datos simulados
  }

  // ===== tareas comunes a los dos modos =====

  // GPS, se le pasan los datos en cada vuelta para no perder caracteres
  while (Serial1.available()) { // mientras serial1 tenga datos por leer 
    gps.encode(Serial1.read());     // lee byte por byte y se lo entrega a la funcion encode
  }

  // cada 1 s: revisar si el NRF24 se reinicio
  if (millis() - ultimoRevisionRadio >= PERIODO_REVISAR_RADIO) {
    ultimoRevisionRadio = millis();
    revisarRadio();
  }

  actualizarLED(); // el LED se actualiza en cada vuelta, pero solo se manda si cambia el color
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
=======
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
>>>>>>> 266cd5f6ea1100784776b727c35d2e957193a293
