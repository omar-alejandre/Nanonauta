<div align="center">

# 🛰️ Nanonauta

**Picosatélite educativo tipo CanSat — Equipo Nanonauta**

![Competencia](https://img.shields.io/badge/InnovaTecNM-2026-green)
![Categoría](https://img.shields.io/badge/Concurso-InnoB%C3%B3tica-orange)
![Language](https://img.shields.io/badge/Lenguaje-C%2B%2B%20(Arduino)-blue)
![Platform](https://img.shields.io/badge/Plataforma-RP2040--Zero-purple)
![Radio](https://img.shields.io/badge/Radio-NRF24L01%2BPA%2BLNA-red)

---

*Picosatélite que mide aceleración, rotación, presión, altitud, campo magnético y posición GPS durante el vuelo, transmite la telemetría en tiempo real a una estación de tierra y la respalda en una tarjeta microSD.*

</div>

---

## 🏆 Evento

Este proyecto se desarrolló para **InnovaTecNM 2026**, en el concurso **InnoBótica**, realizado del 23 al 27 de noviembre de 2026 en el Centro Expositor del Instituto Tecnológico de Puebla, en Puebla, México.

<div align="center">
<img src="docs/IMG/IMAGEN-INNOVATECNM-2026.jpeg" width="320" alt="Logo de InnovaTecNM 2026">
</div>

---

## ⚠️ Aviso sobre el uso de inteligencia artificial

Este repositorio tiene **dos versiones del código**, y en las dos se usó IA, pero de formas distintas:

| Rama | Cómo se hizo | Contenido |
|---|---|---|
| `main` | **Programación asistida con IA**: el equipo escribió el código y usó la IA como apoyo. | Versión anterior al código final. |
| `nanonauta-final-ia` | **Vibe coding**: un agente de IA terminó el código. | Agregó la máquina de estados, la opción de desactivar los `Serial.print`, la multitarea para que el botón de cambio de modo siguiera respondiendo mientras el satélite lee sensores, transmite y guarde datos, cambió el archivo TXT por un CSV y agregó una opción para borrar el archivo al arrancar, de modo que solo queden los datos del último vuelo. **Esta fue la versión que voló en la competencia.** |

Debido a la falta de tiempo al final del proyecto, el equipo decidió que un agente de IA terminara el código. Esa versión **se probó en el hardware y funciona, pero no fue revisada línea por línea por el autor** y puede contener partes innecesarias o un monton de basura.

---

## 📋 Descripción general

**Nanonauta** es un picosatélite (CanSat) que adquiere telemetría durante un vuelo y la envía a una estación de tierra. Mide aceleración, rotación, temperatura, presión, altitud barométrica, campo magnético y posición GPS. Cada paquete se transmite por radio y también se guarda en una microSD como respaldo si falla la comunicación.

| Aspecto | Detalle |
|---|---|
| **Microcontrolador** | Waveshare RP2040-Zero |
| **Radio** | NRF24L01+ con PA+LNA y antena |
| **Sensores** | MPU6050 (IMU), BMP280 (barómetro), QMC5883P (magnetómetro), GPS |
| **Almacenamiento** | microSD por SPI, comparte el bus SPI1 con el radio |
| **Alimentación** | Una pila de 7.4 V con dos reguladores MP1584 y un divisor FZ0430 para medir la batería |
| **Identificador de equipo** | 72524-17 |

---

## 🏗️ Arquitectura del sistema

<div align="center">
<img src="docs/IMG/diagrama-conexion-completo.svg" width="1200" alt="Diagrama de conexión completo de Nanonauta">
</div>

Los sensores I2C y los módulos SPI se conectaron **en cadena** (*daisy chain*): en lugar de llevar un cable desde la RP2040 hasta cada módulo, los cables salen de un módulo y llegan al siguiente.

- **I2C:** los cables SDA y SCL salen de la RP2040 al QMC5883P y de ahí pasan al MPU6050. Del MPU6050 salen, por sus pines auxiliares **XDA y XCL**, hacia el BMP280. 
- **SPI:** los cables SCK, MOSI y MISO salen de la RP2040 al lector microSD y de ahí pasan al módulo NRF24. Los cables CS (microSD), CSN y CE (NRF24) sí van directos a la RP2040, porque cada módulo necesita su propia señal de selección y un pin que es de radio de la antena.

**El BMP280 y los pines auxiliares del MPU6050.** En este montaje el BMP280 se conectó a los pines auxiliares **XDA y XCL** del MPU6050. También se pudo haber conectado directamente a los pines **SDA y SCL** del MPU6050 sin usar los auxiliares, y funcionaría igual. Se usaron los auxiliares por curiosidad, para probar esa función del MPU6050.

**Alimentación en cadena.** La misma idea se usó para la alimentación: el **3.3 V** y el **GND** pasan de un módulo a otro. Por eso en el diagrama el cable rojo sale de un sensor o módulo hacia el siguiente, en lugar de llegar cada uno desde el regulador. Solo el GPS, el QMC5883P y el lector microSD toman su 3.3 V directamente del regulador, en el pin 3V3 de cada módulo.

---

## 🔧 Hardware utilizado

### Picosatélite

| Componente | Modelo | Interfaz | Función |
|---|---|---|---|
| Microcontrolador | Waveshare RP2040-Zero | — | Procesamiento central |
| IMU | MPU6050 | I2C | Aceleración, giroscopio y temperatura |
| Barómetro | BMP280 | I2C (pines auxiliares XDA/XCL del MPU6050) | Temperatura, presión y altitud barométrica |
| Magnetómetro | QMC5883P | I2C | Campo magnético en 3 ejes |
| GPS | NEO-6M (módulo GY-GPS6MU2) con antena cerámica externa | UART (Serial1) | Posición, altitud y satélites |
| Radio | NRF24L01+ PA+LNA | SPI1 | Transmisión de telemetría |
| Almacenamiento | Módulo lector microSD (3.3 V, sin regulador) | SPI1 | Respaldo local de datos |
| Batería | 2 × celdas Li-Ion 18650 en serie (2S, 7.4 V) | — | Alimentación principal |
| Protección | BMS de 2S | — | Protección de la batería |
| Reguladores | 2 × MP1584EN | — | Uno reduce a 5 V (RP2040-Zero) y otro a 3.3 V (sensores, GPS, NRF24 y microSD) |
| Interruptores | 2 | — | El 1 es general; el 2 conecta el regulador de 5 V con la RP2040-Zero |
| Medición de batería | Módulo FZ0430 | ADC (GP29) | Divisor de tensión (÷5) |

### Estación de tierra

| Componente | Modelo | Función |
|---|---|---|
| Microcontrolador | Arduino UNO Q | Recepción y decodificación de paquetes |
| Radio | NRF24L01+ PA+LNA | Recepción a 2.4 GHz |

---

## 📌 Mapa de pines

| Función | Pin | Modulo o Sensor|
|---|---|---|
| SDA (I2C) | GP4 | QMC5883P → MPU6050 → BMP280 |
| SCL (I2C) | GP5 | QMC5883P → MPU6050 → BMP280 |
| SCK (SPI1) | GP10 | microSD y NRF24 (compartido) |
| MOSI (SPI1) | GP11 | microSD y NRF24 (compartido) |
| MISO (SPI1) | GP12 | microSD y NRF24 (compartido) |
| CS | GP13 | microSD |
| CSN | GP3 | NRF24 |
| CE | GP2 | NRF24 |
| TX (Serial1) | GP0 | RX del GPS |
| RX (Serial1) | GP1 | TX del GPS |
| Botón | GP8 | Cambio entre modo normal y simulación (`INPUT_PULLUP`) |
| ADC | GP29 | Medición de batería (FZ0430, divisor ÷5) |
| LED RGB | GP16 | LED integrado de la RP2040-Zero |

### Pinout de la RP2040-Zero

<div align="center">
<img src="docs/Pinout-RP2040-ZERO.jpg" width="600" alt="Pinout de la RP2040-Zero">
</div>

<div align="center">
*Imagen: pinout de la RP2040-Zero (Waveshare).*
</div>

---

## 🔌 Alimentación

La energía viene de una batería de **dos celdas Li-Ion 18650 en serie (7.4 V)** con un BMS de 2S. De ahí sale a un bus de 7.4 V con dos interruptores y dos reguladores:

- **Interruptor 1 (general):** corta el positivo de la batería. Con él apagado, el satélite queda sin energía.
- **Regulador MP1584EN a 5 V:** alimenta la RP2040-Zero por su pin 5V, a través del **interruptor 2**.
- **Regulador MP1584EN a 3.3 V:** alimenta el GPS, los sensores I2C, el radio NRF24 y el lector microSD.
- **Divisor FZ0430:** reduce el voltaje de la batería entre 5 para poder leerlo en el ADC de la RP2040-Zero (GP29).
- **Interruptor 2 (placa):** va entre el regulador de 5 V y el pin 5V de la RP2040-Zero. Con él apagado, la placa queda desconectada del regulador, se apaga antes de conectarla al USB para programarla, asi los sensores siguen alimentados cuando el interruptor general sigue encendido.

<div align="center">
<img src="docs/IMG/diagrama-alimentacion.svg" width="900" alt="Diagrama de alimentación de Nanonauta">
</div>

> **Nota:** el GND de la batería, el de los sensores y módulos y el de la RP2040-Zero deben estar unidos (GND común). Sin una referencia de tierra compartida, las señales y las lecturas no funcionan bien.

----

## 🔄 Comportamiento de la máquina de estados

El reglamento pide reportar el estado del vuelo en la telemetría con tres códigos:

- **`WAIT`**: el satélite está en tierra o subiendo, antes de la caída.
- **`DESC`**: el satélite está en descenso. Se detecta cuando la altitud medida por el BMP280, ya filtrada, baja de forma sostenida respecto a la que había un segundo antes.
- **`LAND`**: el satélite ya aterrizó. Se detecta cuando la altitud casi no cambia durante unos segundos y está cerca del suelo.

El flujo es de un solo sentido: `WAIT` → `DESC` → `LAND`.

> Esta parte del código fue generada por un agente de IA (ver [aviso](#️-aviso-sobre-el-uso-de-inteligencia-artificial)). Aquí solo se describe su comportamiento observado.
---

## 📡 Formato de telemetría

> 🚧 **Pendiente:** pegar aquí el formato real de la trama de la versión que voló (campos, orden, unidades y separadores), un ejemplo real y los códigos de `STATE`. El reglamento pide una frecuencia de al menos 1 Hz.

---

## 🖥️ Estación de tierra y página web

La estación de tierra recibe los paquetes con un Arduino UNO Q y un NRF24L01+ y los muestra en una página web.

> 🚧 **Pendiente:** capturas de pantalla de la página (por ejemplo `docs/img/estacion-web-1.png`) y una descripción de qué muestra: gráficas, mapa, estado, etc.

<!-- Ejemplo para insertar una captura:
![Estación de tierra](docs/img/estacion-web-1.png)
-->

---

## 💻 Requisitos e instalación

### Software necesario

| Herramienta | Versión recomendada | Propósito |
|---|---|---|
| Arduino IDE | 2.x | Compilación y carga |
| Board Manager RP2040 | Última estable | Soporte para la RP2040-Zero |

### Board Manager

Agregar la URL del board manager para RP2040 en Arduino IDE:

```
Archivo → Preferencias → URLs Adicionales de Gestor de Tarjetas
```

URL:
```
https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
```

Luego instalar: `Herramientas → Placa → Gestor de Tarjetas → Raspberry Pi Pico/RP2040`

### Librerías necesarias

Instalar desde el Gestor de Librerías de Arduino IDE (`Sketch → Incluir librería → Administrar bibliotecas`):

| Librería | Autor | Función |
|---|---|---|
| `RF24` | TMRh20 | Comunicación con el NRF24L01+ |
| `Adafruit BMP280 Library` | Adafruit | Presión, temperatura y altitud |
| `Adafruit Unified Sensor` | Adafruit | Dependencia de sensores Adafruit |
| `Adafruit QMC5883P` | Adafruit | Magnetómetro QMC5883P |
| `TinyGPSPlus` | Mikal Hart | Interpretación de sentencias NMEA |
| `SD` | Arduino | Lectura y escritura en microSD |
| `Wire` / `SPI` | Arduino | I2C y SPI (incluidas) |

> 🚧 **Pendiente:** confirmar la lista contra los `#include` de cada versión del código, porque la rama de la IA puede usar librerías adicionales.

### Compilar y subir el firmware

1. Abrir `picosatelite/CodigoCompleto_Satelite/CodigoCompleto_Satelite.ino` en Arduino IDE. Arduino compila todos los `.ino` de esa carpeta.
2. Seleccionar la placa:
   ```
   Herramientas → Placa → Raspberry Pi RP2040 → Waveshare RP2040-Zero
   ```
3. **Opción A — Archivo UF2:**
   - `Sketch → Exportar binario compilado`
   - Presionar **BOOT** en la placa y conectar el USB (aparece como unidad de almacenamiento).
   - Copiar el archivo `.uf2` generado a esa unidad.
4. **Opción B — Subir directamente:** hacer clic en **Subir** (→).

> ⚠️ Puede aparecer un error al abrir el Monitor Serie tras la primera carga. Ignorarlo y reabrirlo manualmente.

### Ajustes antes del vuelo (rama `nanonauta-final-ia`)

El código de la rama de la IA tiene opciones al inicio del archivo. Para un vuelo real deben quedar así:

- `DEBUG` en `0`
- `MODO_PRUEBA_MESA` en `0`
- `BORRAR_AL_ARRANCAR` en `0`, para no borrar los datos guardados al encender

### Receptor (estación de tierra)

1. Abrir `estacion_tierra/Receptor/Receptor.ino` en Arduino IDE.
2. Seleccionar la placa correspondiente.
3. Subir el sketch.
4. Abrir el Monitor Serie para ver los paquetes recibidos.

---

## 🧊 Diseño 3D

La estructura del satélite es una carcasa en forma de huevo impresa en 3D. Se rompió durante las pruebas y está pendiente su rediseño.

> 🚧 **Pendiente:** agregar fotos de la carcasa, los archivos del modelo (STL o similares) si se quieren compartir y las medidas reales. El nuevo modelo del huevo se agrega cuando esté listo.

---

## 📈 Resultados del vuelo

> 🚧 **Pendiente:** describir cómo salió el vuelo, qué datos se recibieron en tierra y cuáles quedaron en la microSD. Es buen lugar para el GIF de la caída y alguna gráfica.

---

## 📸 Nuestra experiencia en el evento

> 🚧 **Pendiente:** fotos del stand y del lanzamiento, el GIF de la caída y un texto honesto sobre cómo fue la experiencia: qué funcionó, qué no y qué se aprendió.

<!-- Ejemplo:
![Nuestro stand](docs/img/stand.jpg)
![Caída del satélite](docs/img/caida.gif)
-->

---

## 🤝 Gente y proyectos que conocimos

En el evento conocimos otros equipos. Los nombramos aquí para que, si alguno de sus integrantes busca el nombre de su proyecto en internet, pueda encontrarlo en este repositorio.

- **Manus-Dexa**: brazo robótico creado por estudiantes de Cananea, Sonora. 

> 🚧 **Pendiente:** confirmar el nombre exacto de su institución y agregar otros equipos y proyectos que conociste, con el nombre que ellos le dan.

---

## 🧠 Lecciones aprendidas

- **PCBs diseñadas y no utilizadas.** Se fabricaron placas para el satélite, pero no se usaron: al montar los sensores y módulos en ellas, el circuito completo no funcionaba. La causa no se determinó.
- **Componentes dañados al inicio.** Al principio del proyecto se quemaron una microSD, un módulo de antena y varios sensores. No se determinó la causa.
- **Antena y alcance.** Los paquetes llegaban cortados o dejaban de llegar según se tocara la antena. La hipótesis es que influyeron dos cosas: el receptor tenía el nivel de potencia en `RF24_PA_LOW`, y el ACK del NRF24 se transmite con la potencia del receptor; y los adaptadores SMA en ángulo recto podían estar defectuosos. Se subió el receptor a `RF24_PA_MAX`. La hipótesis de los adaptadores no se confirmó. Una lección práctica: un módulo PA+LNA nunca debe transmitir sin antena.
- **Alimentación por USB con el interruptor apagado.** Con el interruptor principal apagado, al conectar el USB los sensores se encendían. La hipótesis es que el pin de 5 V de la placa está conectado al riel de los MP1584 y el USB alimenta el sistema por ahí. Una solución posible es un diodo Schottky entre el riel y el pin de 5 V. No se implementó ni se confirmó.
- **Interferencia.** En el encuentro nacional les explicaron que la radiofrecuencia y el magnetismo pueden afectar a los componentes, y que una jaula metálica sobre las PCBs ayuda. No se probó, y aun así habría que hacer pruebas antes de darla por cierta.

---

## 🚀 Mejoras a futuro

- **Limpiar el código de la rama `nanonauta-final-ia`:** quedó con elementos innecesarios (generado con vibe coding). Hay que revisarlo, quitar lo que sobra y ordenarlo.
- **Optimizar ese código** y adaptarlo al estilo del equipo, entendiendo cómo funciona, sobre todo la máquina de estados y la multitarea, y documentarlo.
- Diseñar un nuevo modelo 3D para la carcasa en forma de huevo.
- Probar la jaula de protección contra radiofrecuencia y magnetismo, midiendo antes y después.
- Diagnosticar con mediciones por qué el circuito no funcionaba al montarlo en las PCBs, revisándolas en conjunto con quien las fabricó.
- Verificar voltajes con el multímetro antes de conectar cada módulo y agregar protección contra retorno de corriente por USB.
- Usar un cable corto con conector SMA (pigtail) para la antena en lugar de adaptadores en ángulo recto.
- Agregar capacitores de desacoplo cerca de cada módulo y del radio.
- Considerar un watchdog para que la placa se reinicie si el programa se congela.

---

## 📂 Estructura del repositorio

```
Nanonauta/
├── picosatelite/
│   └── CodigoCompleto_Satelite/
│       └── CodigoCompleto_Satelite.ino   ← Firmware de vuelo
├── estacion_tierra/
│   └── Receptor/
│       └── Receptor.ino                  ← Firmware del receptor
├── docs/                                 ← Anexos y documentos de la competencia
├── README.md
└── LICENSE
```

---

## 👥 Equipo

<table> <!-- abre la tabla que va a contener a todo el equipo -->
<tr> <!-- abre una fila, todo lo que este dentro de esta fila se vera horizontal -->

<td align="center"> <!-- abre una celda dentro de la fila, centrada, sera la celda de omar-alejandre -->
<a href="https://github.com/omar-alejandre"> <!-- abre el link que lleva al perfil de omar-alejandre -->
<img src="https://github.com/omar-alejandre.png" width="100"><br> <!-- muestra la foto de perfil de omar-alejandre a 100px, y el br salta de linea para que el nombre quede debajo -->
</a> <!-- cierra el link de omar-alejandre -->
<b>omar-alejandre</b> <!-- muestra el nombre en negritas debajo de la foto -->
</td> <!-- cierra la celda de omar-alejandre -->

<td align="center"> <!-- abre la celda de ErickRodriguezR -->
<a href="https://github.com/ErickRodriguezR"> <!-- abre el link que lleva al perfil de ErickRodriguezR -->
<img src="https://github.com/ErickRodriguezR.png" width="100"><br> <!-- foto de perfil de ErickRodriguezR y salto de linea -->
</a> <!-- cierra el link de ErickRodriguezR -->
<b>ErickRodriguezR</b> <!-- nombre en negritas debajo de la foto -->
</td> <!-- cierra la celda de ErickRodriguezR -->

<td align="center"> <!-- abre la celda de gustavocalderon067 -->
<a href="https://github.com/gustavocalderon067"> <!-- abre el link que lleva al perfil de gustavocalderon067 -->
<img src="https://github.com/gustavocalderon067.png" width="100"><br> <!-- foto de perfil de gustavocalderon067 y salto de linea -->
</a> <!-- cierra el link de gustavocalderon067 -->
<b>gustavocalderon067</b> <!-- nombre en negritas debajo de la foto -->
</td> <!-- cierra la celda de gustavocalderon067 -->

<td align="center"> <!-- abre la celda de robertytocerva -->
<a href="https://github.com/robertytocerva"> <!-- abre el link que lleva al perfil de robertytocerva -->
<img src="https://github.com/robertytocerva.png" width="100"><br> <!-- foto de perfil de robertytocerva y salto de linea -->
</a> <!-- cierra el link de robertytocerva -->
<b>robertytocerva</b> <!-- nombre en negritas debajo de la foto -->
</td> <!-- cierra la celda de robertytocerva -->

</tr> <!-- cierra la fila -->
</table> <!-- cierra la tabla completa -->

<!-- https://github.com/NOMBREDEUSUARIO.png
GitHub te permite acceder directamente a la foto de perfil de cualquier usuario con esa URL — sin tener que subir ninguna imagen tú mismo.
-->

---

## 📄 Licencia

Este proyecto está bajo la licencia **MIT**. Consulta el archivo [LICENSE](LICENSE) para más detalles.

Copyright © 2026 Omar

---

<div align="center">

*Desarrollado con fines educativos — Proyecto CanSat, InnovaTecNM 2026*

</div>
