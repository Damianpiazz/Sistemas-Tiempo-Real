# Fermentacion Ideal

## 1. Especificacion del Sistema

El Sistema de Fermentacion Ideal es un sistema de control de clima embebido diseñado para mantener las condiciones ambientales ideales de fermentacion de productos panificados (masa, pan, croissant) en una panaderia ubicada en Ushuaia, Argentina, donde las temperaturas exteriores son extremadamente bajas durante todo el ano. El sistema monitorea de forma continua la temperatura ambiente, la humedad relativa y la presencia de fugas de gas, y acciona una valvula termostatica WiFi sobre la caldera de condensacion para mantener la temperatura dentro del rango de 32 a 35 °C y la humedad entre el 75% y el 90%, ademas de generar alarmas sonoras y notificaciones ante condiciones criticas.

El firmware ejecuta un ciclo de sondeo de 1 segundo en el que lee los sensores, evalua las condiciones de seguridad y confort, actualiza el estado de la valvula termostatica y el buzzer, y transmite la informacion por protocolo MQTT a una Raspberry conectada por WiFi, desde la cual los datos son visualizados en dashboards de Ubidots y reenviados al almacenamiento en la nube.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer cada 1 segundo la temperatura ambiente mediante el sensor termico (DHT11/DHT22 en el sistema real; sensor TMP simulado en Tinkercad conectado al pin analogico A0). |
| RF2 | Leer cada 1 segundo la humedad relativa del ambiente (sensor DHT en el sistema real; potenciometro simulado en Tinkercad conectado al pin A1, mapeado a 0–100 %). |
| RF3 | Leer cada 1 segundo la presencia de gas mediante el sensor MQ2 (pin analogico A2), mapeando el valor de 0 a 100. |
| RF4 | Si la temperatura es menor a 32 °C o mayor a 35 °C, activar el buzzer a 700 Hz durante 1 s, mostrar advertencia por pantalla/serie y enviar un mail a los empleados de la panaderia. |
| RF5 | Si la humedad es menor al 75 % o mayor al 90 %, activar el buzzer a 350 Hz durante 1 s como advertencia de humedad fuera de rango. |
| RF6 | Si el valor de gas supera 20 (escala 0–100), activar el buzzer a 500 Hz durante 1 s para indicar deteccion de gas fuera del limite permitido. |
| RF7 | Cuando la temperatura llegue al minimo permitido (32 °C), modificar la variable de la valvula para abrir la valvula termostatica WiFi y que la caldera caliente el ambiente; cuando llegue a 35 °C, cerrar la valvula. |
| RF8 | Transmitir cada 1 segundo por protocolo MQTT a una Raspberry (router WiFi, puerto 1880): humedad, sensacion termica, temperatura ambiente y dos parametros booleanos (valvula y caldera); convertir las mediciones al formato JSON para publicarlas en la aplicacion Ubidots. |
| RF9 | Visualizar los datos en dashboards de Ubidots: "Estado de Caldera" (temperatura ambiente, radiadores, estado de la caldera, temperaturas minima y maxima del dia) y "Calidad del Aire" (voltajes del sensor de gas, humedad, sensacion termica), con configuracion de envio de mails ante casos criticos (caldera apagada, fuga de gas o temperatura ambiente fuera de los valores aceptados). |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Ciclo de sondeo nominal de 1 segundo para compartir la informacion de todos los parametros (humedad, sensacion termica, temperatura ambiente, valvula y caldera). |
| RNF2 | Otorgar prioridad a las condiciones de seguridad (fuga de gas y temperatura/humedad fuera de rango) mediante activacion inmediata del buzzer y envio de mail a los empleados. |
| RNF3 | Declarar explicitamente que los sensores de simulacion en Tinkercad (sensor TMP, potenciometro para humedad y nube de gas integrada) no sustituyen sensores reales de temperatura, humedad ni deteccion de gas, y que la simulacion omite la funcionalidad IoT. |
| RNF4 | Almacenar la informacion de los tableros de forma local por 1 dia y luego en storage en la nube, debido a que no se cuenta con un servidor fisico. |
| RNF5 | Permitir el acceso a los dashboards mediante la IP de la Raspberry y el puerto 1880 o mediante un dispositivo conectado a internet (telefono celular o computadora) a traves de la aplicacion Ubidots. |

## 2. Arquitectura y Diagrama en Bloques del Sistema

### 2.1 Estructura Funcional por Bloques

El sistema se organiza en tres grandes etapas siguiendo el flujo de izquierda a derecha: **Entradas → Controlador → Salidas**.

```mermaid
flowchart LR
    %% Estilos
    classDef default fill:#ffffff,stroke:#333333,stroke-width:1.5px,color:#000000;
    classDef mcu fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px,color:#000000;
    classDef dashed fill:#ffffff,stroke:#333333,stroke-width:1.5px,stroke-dasharray: 5 5,color:#000000;
    classDef alert fill:#ffffff,stroke:#c00000,stroke-width:1.5px,color:#000000;

    %% Entradas (Izquierda)
    subgraph Entradas [" "]
        direction TB
        TMP["Sensor de temperatura TMP<br/>(simula temperatura ambiente)<br/>pin A0, 5 V / GND"]
        POT_H["Potenciometro de humedad<br/>(simula 0–100 %)<br/>pin A1"]
        MQ2["Sensor de gas MQ2<br/>(detecta gas, humo y CO)<br/>pin A2"]
        PWR["Alimentacion 5 V / GND<br/>(desde la placa Arduino)"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>Arduino ESP8266 (WiFi integrado)"]
        direction TB
        ADC["Lectura analogica<br/>A0, A1, A2"]
        LOGICA["Logica de control<br/>ciclo de 1 s<br/>Rango temperatura: 32–35 °C<br/>Rango humedad: 75–90 %<br/>Umbral gas: > 20"]
        TEMP["Temporizacion<br/>delay(1000) / ciclo de 1 s<br/>tone() buzzer 700/350/500 Hz"]
        REGLAS["T < 32 o T > 35 -> buzzer 700 Hz<br/>Humedad < 75 o > 90 -> buzzer 350 Hz<br/>Gas > 20 -> buzzer 500 Hz<br/>Valvula termostatica WiFi: abre en 32, cierra en 35"]

        ADC --> LOGICA
        LOGICA <--> TEMP
        TEMP --- REGLAS
    end

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        BUZZER["Buzzer piezoelectrico<br/>pin digital 7<br/>700 Hz: temperatura<br/>350 Hz: humedad<br/>500 Hz: gas<br/>pulso de 1 s"]:::alert
        VALVULA["Valvula termostatica WiFi<br/>control inalambrico de la caldera<br/>abre para calentar, cierra para detener"]
        UART["Monitor serie<br/>Serial 9600 baudios<br/>reporte cada 1 s"]
        MQTT["Protocolo MQTT<br/>JSON hacia Raspberry (puerto 1880)<br/>publicacion en Ubidots"]
        DASH["Dashboards Ubidots<br/>Estado de Caldera<br/>Calidad del Aire<br/>alertas por mail a empleados"]
    end

    %% Conexiones Entradas -> MCU
    TMP -->|"A0 analogico"| MCU
    POT_H -->|"A1 analogico"| MCU
    MQ2 -->|"A2 analogico"| MCU
    PWR --> MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin 7"| BUZZER
    MCU -->|"WiFi"| VALVULA
    MCU -->|"TX/RX"| UART
    MCU -->|"MQTT / JSON"| MQTT
    MQTT -->|"puerto 1880"| DASH

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable. Las entradas son simuladas en Tinkercad para validar la logica de control sin hardware real.

### Circuito en Tinkercad

*Circuito simulado en Tinkercad: Arduino UNO, sensor de temperatura TMP (A0), potenciometro de humedad (A1), sensor de gas MQ2 con nube de gas (A2) y buzzer (pin digital 7). La funcionalidad IoT (valvula WiFi, Raspberry, Ubidots) se describe a nivel logico y no se incluye en la simulacion de Tinkercad.*

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| Sensor de temperatura TMP | Mide la temperatura ambiente simulada; pin analogico **A0** con alimentacion 5 V y GND |
| Potenciometro de humedad | Simula el porcentaje de humedad relativa; pin analogico **A1**, mapeado de 0–1023 a 0–100 % |
| Sensor de gas MQ2 | Detecta concentracion de gas en el ambiente; pin analogico **A2**, mapeado de 0–100 con nube de gas modificable en Tinkercad |
| Alimentacion 5 V / GND | Suministrada desde la placa Arduino hacia los sensores y el buzzer |

### 2.1.2 Bloque central: Controlador (Arduino ESP8266 / Arduino UNO en simulacion)

| Sub-bloque | Detalle |
|------------|---------|
| Lectura analogica (A0, A1, A2) | Digitaliza temperatura, humedad simulada y gas. Conversion de voltaje a grados Celsius para el sensor TMP: `tempC = (Voltage - 500) * 0.1` |
| Logica de control | Ciclo de 1 segundo. Compara temperatura contra el rango 32–35 °C, humedad contra 75–90 % y gas contra el umbral 20 |
| Temporizacion | `delay(1000)` entre iteraciones; `tone(pin, frecuencia, 100)` para pulsos del buzzer; `tone(7, 700, 100)` para alarma de temperatura |
| Umbrales y criterios de control | Temperatura fuera de rango: **< 32 °C o > 35 °C**; humedad fuera de rango: **< 75 % o > 90 %**; gas fuera de limite: **> 20** (escala 0–100) |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin / Interface | Funcion y comportamiento |
|--------|-----------------|--------------------------|
| Buzzer piezoelectrico | Pin digital **7** | `tone(7, 700, 100)` alarma de temperatura; `tone(7, 350, 100)` alarma de humedad; `tone(7, 500, 100)` alarma de gas; pulso de 1 s |
| Valvula termostatica WiFi | WiFi / inalambrico | Regula el flujo de agua caliente de la caldera de condensacion; se abre al alcanzar 32 °C y se cierra al alcanzar 35 °C |
| Monitor serie | Serial 9600 baudios | Imprime temperatura, valor del gas y humedad cada 1 s |
| Protocolo MQTT | WiFi hacia Raspberry | Envia mensajes en formato JSON (humedad, sensacion termica, temperatura ambiente, valvula, caldera) al puerto 1880 |
| Dashboards Ubidots | Aplicacion web / movil | "Estado de Caldera" y "Calidad del Aire"; alertas por mail ante casos criticos |

### 2.1.4 Notas al pie

1. **Simulacion en Tinkercad:** el sensor termico real (DHT11/DHT22), el sensor de humedad real y la valvula termostatica WiFi no se modelan en la simulacion; se reemplazan por sensor TMP, potenciometro y logica de control interna, respectivamente.
2. **Exclusion de IoT en simulacion:** la simulacion de Tinkercad omite el envio de datos por MQTT, la comunicacion con la Raspberry y la publicacion en Ubidots; se centra en el control y la monitorizacion interna del sistema.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor de temperatura TMP | `A0` (Analogico) | Lectura ADC, conversion de voltaje a temperatura Celsius y deteccion de rango 32–35 °C |
| Potenciometro de humedad | `A1` (Analogico) | Lectura ADC y mapeo de 0–1023 a 0–100 % de humedad relativa |
| Sensor de gas MQ2 | `A2` (Analogico) | Lectura ADC, mapeo de 300–750 a 0–100 y deteccion de umbral > 20 |
| Arduino (ESP8266 / UNO en simulacion) | CPU | Ejecucion del ciclo de 1 s, logica de control de temperatura, humedad y gas, manejo del buzzer |
| Buzzer piezoelectrico | `D7` (Digital) | Generacion de tonos de alarma (700 Hz temperatura, 350 Hz humedad, 500 Hz gas) con `tone()` |
| Valvula termostatica WiFi | WiFi (inalambrico) | Control remoto de la caldera de condensacion para mantener la temperatura de fermentacion |
| Interfaz serie USB/UART | `TX` / `RX` (9600 bps) | Emision de lecturas de sensores cada 1 segundo |
| Protocolo MQTT / Ubidots | WiFi, puerto 1880 | Publicacion de mediciones en formato JSON y visualizacion en dashboards |

### 2.3 Diagrama de Estado (Logica de Control)

```mermaid
stateDiagram-v2
    [*] --> T_Ambiente

    T_Ambiente --> Procesador : lectura de sensores
    Procesador --> Condicion : datos procesados listos

    Condicion --> BuzzerON : temperatura menor a 32 grados C o mayor a 35 grados C
    Condicion --> BuzzerON : humedad menor a 75 por ciento o mayor a 90 por ciento
    Condicion --> BuzzerON : gas mayor a 20
    Condicion --> BuzzerOFF : temperatura entre 32 y 35 grados C

    BuzzerON --> BuzzerOFF : pulso de 1 s transcurrido
    BuzzerOFF --> T_Ambiente : realimentacion al ciclo de medicion

    note right of Condicion
        Fuera de rango: alarma sonora
        Dentro de rango: buzzer desactivado
        Valvula: abre en 32 grados C, cierra en 35 grados C
    end note
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Fermentacion

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas, compuesta por 3 plazas y 7 transiciones.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{P_0, P_1, P_2\}$
* **Conjunto de transiciones**: $T = \{T_0, T_1, T_4, T_5, T_6, T_7, T_8\}$
* **Marcado inicial**: $M_0 = (1, 0, 0)`, ubicando el unico token inicial en $P_0$ (`T. Ambiente`).

Cada plaza representa una etapa del ciclo de medicion y control:

| Marcado | Plaza Activa | Estado del Sistema | Sensores y Actuadores |
|---------|--------------|--------------------|-----------------------|
| $M_0$ | $P_0$ | `T. Ambiente` (inicial) | Lectura de temperatura, humedad y gas por los sensores |
| $M_1` | $P_1$ | `Procesador` | Procesamiento de los datos leidos y conversion a unidades fisicas |
| $M_2` | $P_2$ | `Condicion` | Evaluacion contra rangos aceptados (32–35 °C, 75–90 %, gas <= 20) |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $T_0` | $\{P_0\}$ | $\{P_1\}$ | Lectura de los valores de sensores (temperatura, humedad, gas) |
| $T_1` | $\{P_1\}$ | $\{P_2\}$ | Datos procesados listos para la evaluacion de condiciones |
| $T_4` | $\{P_2\}$ | $\{Buzzer\}$ | Temperatura fuera de rango ($T < 32$ °C o $T > 35$ °C), humedad fuera de rango o gas > 20 |
| $T_5` | $\{BuzzerOFF\}$ | $\{P_0\}$ | Realimentacion al ciclo de medicion tras desactivar el buzzer |
| $T_6` | $\{P_2\}$ | $\{BuzzerOFF\}$ | Condicion dentro de rango (temperatura y humedad aceptables, gas seguro) |
| $T_7` | $\{BuzzerOFF\}$ | $\{P_0\}$ | Realimentacion al ciclo de medicion |
| $T_8` | $\{Buzzer\}$ | $\{BuzzerOFF\}$ | Transcurso de 1 segundo; se desactiva el buzzer tras el pulso de alarma |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al iniciarse el sistema, la red esta en $M_0` ($P_0$ marcada). La transition $T_0` lee los sensores de temperatura, humedad y gas y lleva el token a $P_1$ (`Procesador`). En $P_1`, los datos se procesan y convierten (voltaje a grados Celsius, mapeo de humedad y gas a escala 0–100), y $T_1` transfiere el token a $P_2$ (`Condicion`).

En $P_2` el sistema bifurca:
* Si la temperatura esta fuera de 32–35 °C, la humedad fuera de 75–90 % o el gas supera 20, se dispara $T_4` activando el buzzer (700 Hz, 350 Hz o 500 Hz segun el caso). Tras 1 segundo, $T_8` desactiva el buzzer y $T_5` retorna el token a $P_0`.
* Si todas las variables estan dentro de los rangos aceptados, se dispara $T_6`, que desactiva el buzzer y, mediante $T_7`, retorna el token a $P_0`, iniciando un nuevo ciclo de medicion.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: cada transición consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, manteniendo la suma de marcas invariante ($\sum \mu(P_i) = 1$). El modelo es estrictamente acotado y 1-seguro.
* **Exclusion mutua de etapas**: al existir un unico token en circulacion, nunca coexisten dos etapas del ciclo activas simultaneamente.
* **Ciclo de operacion**: el sistema opera en un ciclo continuo de medicion cada 1 segundo, sin estado de bloqueo permanente; las alarmas son temporales (pulso de 1 s) y el sistema vuelve siempre a la lectura de sensores.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware inicia la comunicacion serie a 9600 baudios (`Serial.begin(9600)`), configura el pin A1 como entrada y el pin digital 7 como salida para el buzzer.

El nucleo de decision del programa se implementa en `loop()`, invocado cada 1 segundo mediante `delay(1000)`. En cada ciclo se leen el sensor de gas (A2), el sensor de temperatura (A0, conversion de voltaje a Celsius) y el potenciometro de humedad (A1, mapeado a porcentaje). Luego se evalúan las tres condiciones de alarma: temperatura fuera de 32–35 °C (buzzer 700 Hz), humedad fuera de 75–90 % (buzzer 350 Hz) y gas mayor a 20 (buzzer 500 Hz), cada una con un pulso de 100 ms mediante `tone()`.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware instrumenta un ciclo de sondeo de 1 segundo en el que se comparten todas las mediciones: humedad, sensacion termica, temperatura ambiente y los parametros booleanos de valvula y caldera. El reporte por puerto serie se imprime cada 1 segundo con el formato: temperatura, valor del gas y humedad.

En regimen de operacion se observan ciclos de aproximadamente 1000 ms entre lecturas, y el registro por consola evidencia cada activacion del buzzer, como `Buzzer por temperatura`, `Buzzer activado por humedad` o `Buzzer activado por gas`, junto con los valores medidos que provocaron la alarma.

### 4.3 Casos de Prueba y Verificacion de Bordes

La siguiente tabla define los escenarios de verificacion que recorren las condiciones de alarma, los valores frontera del rango de fermentacion y los umbrales de humedad y gas:

| Caso de Prueba | Buzzer / Alarma | Valvula | Estado Esperado |
|----------------|-----------------|---------|-----------------|
| Temperatura 25 °C | 700 Hz, 1 s | Abre (calentar) | Fuera de rango (bajo) |
| Temperatura 32 °C | Ninguna | Abre (limite minimo) | Dentro de rango |
| Temperatura 35 °C | Ninguna | Cierra (limite maximo) | Dentro de rango |
| Temperatura 36 °C | 700 Hz, 1 s | Cierra | Fuera de rango (alto) |
| Humedad 74 % | 350 Hz, 1 s | — | Fuera de rango (baja) |
| Humedad 75 % | Ninguna | — | Dentro de rango |
| Humedad 90 % | Ninguna | — | Dentro de rango |
| Humedad 91 % | 350 Hz, 1 s | — | Fuera de rango (alta) |
| Gas valor 19 | Ninguna | — | Dentro del limite |
| Gas valor 21 | 500 Hz, 1 s | — | Fuga de gas detectada |

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Sensado simulado en Tinkercad:** el sensor TMP reemplaza al sensor termico real (DHT11/DHT22), el potenciometro simula la humedad relativa y la nube de gas de Tinkercad simula el sensor MQ2; no hay acondicionamiento de senales reales ni sensores fisicos certificados.
* **Exclusion de la funcion IoT en la simulacion:** la simulacion de Tinkercad omite la valvula termostatica WiFi, la comunicacion MQTT, la Raspberry y la publicacion en Ubidots; estos elementos se describen a nivel logico en el diseno del sistema real.
* **Mapeo de valores:** el sensor de gas se mapea de 300–750 (ADC) a 0–100, con umbral de alarma en 20; la humedad se mapea de 0–1023 a 0–100 %. Estos rangos son de referencia para la simulacion y deben calibrarse con sensores reales.
* **Control de caldera:** la apertura y cierre de la valvula termostatica se implementa como logica de control sobre la caldera de condensacion, sin validacion de capacidad de calefaccion real ni tiempos de respuesta del sistema termico de la panaderia.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Periodo de sondeo / ciclo | 1000 | ms | Lectura de sensores, evaluacion de condiciones y reporte de datos |
| Rango optimo de temperatura de fermentacion | 32–35 | °C | Temperatura ambiente ideal para masas, panes y croissants |
| Rango optimo de humedad relativa | 75–90 | % | Humedad ideal para el periodo de leudado de productos panificados |
| Umbral de alarma de temperatura | $T < 32$ o $T > 35$ | °C | Activa el buzzer a 700 Hz durante 1 s |
| Umbral de alarma de humedad | $H < 75$ o $H > 90$ | % | Activa el buzzer a 350 Hz durante 1 s |
| Umbral de alarma de gas | $> 20$ | (escala 0–100) | Activa el buzzer a 500 Hz durante 1 s |
| Frecuencia de alarma temperatura | 700 | Hz | Senal sonora ante temperatura fuera de rango |
| Frecuencia de alarma humedad | 350 | Hz | Senal sonora ante humedad fuera de rango |
| Frecuencia de alarma gas | 500 | Hz | Senal sonora ante deteccion de gas |
| Duracion del pulso del buzzer | 100 | ms | Duracion de cada tono generado con `tone()` |
| Pin sensor de temperatura (simulacion) | `A0` | — | Sensor TMP, conversion de voltaje a Celsius |
| Pin potenciometro de humedad (simulacion) | `A1` | — | Simulacion de humedad relativa 0–100 % |
| Pin sensor de gas (simulacion) | `A2` | — | Sensor MQ2, mapeo 300–750 a 0–100 |
| Pin del buzzer | `D7` | — | Salida digital de alarma sonora |
| Baud rate serial | 9600 | bps | Velocidad de comunicacion serie para reporte de mediciones |
| Protocolo de transmision IoT | MQTT | — | Envio de mensajes JSON hacia la Raspberry |
| Puerto dashboard Raspberry | 1880 | — | Acceso local a nodos de red de la Raspberry |
| Plataforma de visualizacion | Ubidots | — | Dashboards "Estado de Caldera" y "Calidad del Aire" |
