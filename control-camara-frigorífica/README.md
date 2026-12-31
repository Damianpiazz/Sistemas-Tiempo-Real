# Sistema de Control de una Camara Frigorifica

## 1. Especificacion del Sistema

El Sistema de Control de una Camara Frigorifica es un sistema embebido de regulacion de temperatura implementado sobre microcontrolador Arduino UNO (ATmega328P). El dispositivo monitoriza de forma continua la temperatura interna mediante un sensor TMP36 y detecta la apertura de la puerta mediante un sensor de ultrasonido PING))), accionando un LED indicador de alarma y mostrando las medidas en una pantalla LCD 16×2. El objetivo es mantener la temperatura dentro del rango optimo de conservacion de carne (-15 °C a 3 °C) con una precision de +/- 0,5 °C y un tiempo de respuesta inferior a 1 minuto, optimizando el consumo energetico del sistema de refrigeracion.

El firmware ejecuta un ciclo de lectura periodica cada 1000 ms que adquiere la temperatura y el estado de la puerta, evalua las condiciones de control y actualiza la interfaz LCD y el LED indicador.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer cada 1000 ms la temperatura del sensor TMP36 conectado a `A1` y convertir el valor del ADC (0–1023) a grados Celsius. |
| RF2 | Leer cada 1000 ms la distancia del sensor ultrasonico PING))) conectado a `D7` y determinar si la puerta esta abierta o cerrada segun el umbral de 335 unidades de distancia. |
| RF3 | Si la temperatura esta fuera del rango objetivo (-15 °C a 3 °C), encender el LED rojo de alarma (`D13 = HIGH`); dentro del rango, mantener el LED apagado (`D13 = LOW`). |
| RF4 | Ante la deteccion de puerta abierta, encender el LED rojo (`D13 = HIGH`) y mostrar "Puerta Abierta" en la pantalla LCD. |
| RF5 | Visualizar en la pantalla LCD 16×2 la temperatura actual en °C y el estado de la puerta (abierta/cerrada), actualizado cada segundo. |
| RF6 | Mantener el sistema operativo ciclicamente para detectar oportunamente aperturas de puerta y variaciones de temperatura. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Muestreo nominal de 1000 ms para temperatura y estado de puerta, con actualizacion de la interfaz en el mismo ciclo. |
| RNF2 | Prioridad a la deteccion de apertura de puerta sobre la visualizacion normal de temperatura, para reaccionar inmediatamente ante eventos de puerta. |
| RNF3 | Declarar explicitamente que el sensor de ultrasonido es una aproximacion de apertura de puerta y no sustituye un sensor mecanico o de contacto real de puerta. |
| RNF4 | La lectura de sensores y el control del LED no deben depender de la pantalla LCD; la pantalla es solo interfaz de usuario y no interviene en la logica de control. |

## 2. Arquitectura y Diagrama en Bloques del Sistema

### 2.1 Estructura Funcional por Bloques

El sistema se organiza en tres grandes etapas siguiendo el flujo de izquierda a derecha: **Entradas → Controlador → Salidas**.

```mermaid
flowchart LR
    %% Estilos
    classDef default fill:#ffffff,stroke:#333333,stroke-width:1.5px,color:#000000;
    classDef mcu fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px,color:#000000;

    %% Entradas (Izquierda)
    subgraph Entradas [" "]
        direction TB
        TMP["Sensor de temperatura TMP36<br/>(0–1023 → °C)<br/>pin A1 analogico"]
        PING["Sensor de ultrasonido PING)))<br/>(deteccion de puerta)<br/>pin D7 digital"]
        PWR["Alimentacion 5 V / GND<br/>(desde la placa Arduino Uno)"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Uno)"]
        direction TB
        ADC["ADC de 10 bits<br/>(0–1023)"]
        LOGICA["Logica de control<br/>ciclo cada 1000 ms<br/>Rango objetivo: -15 °C a 3 °C<br/>Umbral de puerta: 335 unidades"]
        TEMP["Temporizacion<br/>ciclo de lectura 1 s<br/>actualizacion LCD 1 s"]
    end

    ADC --> LOGICA
    LOGICA <--> TEMP

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        LED["LED indicador rojo<br/>(con R = 220 Ω)<br/>pin D13<br/>ENCENDIDO: fuera de rango o puerta abierta<br/>APAGADO: temperatura en rango y puerta cerrada"]
        LCD["Pantalla LCD 16×2<br/>(paralelo 4 bits)<br/>pins D2–D7, D11 (EN), D12 (RS)<br/>muestra temperatura y estado de puerta"]
    end

    %% Conexiones Entradas -> MCU
    TMP -->|"A1 analogico"| MCU
    PING -->|"D7 digital"| MCU
    PWR --> MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin 13"| LED
    MCU -->|"D2–D7, D11, D12"| LCD

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable.

### Esquema de conexiones (Tinkercad / Arduino UNO)

```mermaid
flowchart LR
    subgraph SENSORES [Entradas / Sensores]
        PING["Sensor Ultrasonico PING)))<br/>(GND, 5V, SIG)"]
        TMP["Sensor de Temperatura TMP<br/>(5V, Vout, GND)"]
    end

    subgraph ARDUINO [Arduino UNO]
        D13["Pin D13"]
        D12["Pin D12 (RS)"]
        D11["Pin D11 (EN)"]
        D7["Pin D7 (SIG)"]
        D5_D2["Pines D5, D4, D3, D2 (D4-D7)"]
        A1["Pin A1"]
        PWR["5V / GND"]
    end

    subgraph SALIDAS [Salidas / Actuadores]
        LED["LED Indicador (Rojo)"]
        LCD["Pantalla LCD 16x2<br/>(con resistencia en LED/Anodo)"]
    end

    PING --> D7
    TMP --> A1
    D13 --> LED
    D12 --> LCD
    D11 --> LCD
    D5_D2 --> LCD
    PWR -.-> PING
    PWR -.-> TMP
    PWR -.-> LCD
    PWR -.-> LED
```

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| Sensor de temperatura TMP36 | Ingresa por el pin analogico **A1**; se convierte de ADC (0–1023) a °C |
| Sensor de ultrasonido PING))) | Deteccion de puerta por distancia; pin **D7** (SIG); umbral de 335 unidades |
| Alimentacion 5 V / GND | Suministrada desde la placa Arduino UNO hacia sensores, LCD y LED |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| ADC de 10 bits | Digitaliza la entrada analogica de A1 (0–1023) para la lectura de temperatura |
| Logica de control | Ciclo cada 1000 ms; evalua rango de temperatura (-15 °C a 3 °C) y estado de la puerta (umbral 335) |
| Temporizacion | Ciclo de lectura y actualizacion de LCD cada 1000 ms (`delay(1000)`) |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Funcion y comportamiento |
|--------|-----|--------------------------|
| LED indicador rojo | **D13** | ON ante temperatura fuera de rango o puerta abierta; OFF en condiciones normales |
| Pantalla LCD 16×2 | **D2–D7, D11, D12** | Paralelo 4 bits; muestra `Temp: XX C` y `Puerta Abierta/Cerrada` |

### 2.1.4 Notas al pie

1. **Polaridad del LED:** `HIGH` = alarma encendida; `LOW` = LED apagado.
2. **Umbral de puerta:** el sensor de ultrasonido interpreta distancia > 335 como puerta abierta y <= 335 como puerta cerrada. Es una aproximacion, no un sensor de contacto mecánico real.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor TMP36 | `A1` (Analogico) | Lectura ADC (0–1023) y conversion lineal a °C |
| Sensor PING))) | `D7` (Digital) | Lectura de distancia y comparacion con umbral de 335 unidades |
| Arduino UNO (ATmega328P) | CPU / Reloj | Ejecucion del ciclo periodico de 1000 ms y evaluacion de umbrales |
| LED indicador rojo | `D13` (+ 220 Ω) | Senalizacion de alarma: fuera de rango termico o puerta abierta |
| Pantalla LCD 16×2 | `D2–D7`, `D11` (EN), `D12` (RS) | Gestion mediante `LiquidCrystal`; refresco de temperatura y estado cada 1 s |

### 2.3 Diagrama de Estado (Maquina de Control)

```mermaid
stateDiagram-v2
    [*] --> INICIO

    INICIO --> LEER_SENSORES : inicio del ciclo (1000 ms)

    LEER_SENSORES --> PUERTA_EVAL : sensor de puerta
    PUERTA_EVAL --> PUERTA_ABIERTA : distancia > 335
    PUERTA_EVAL --> PUERTA_CERRADA : distancia <= 335

    PUERTA_CERRADA --> TEMP_EVAL : sensor de temperatura
    PUERTA_ABIERTA --> TEMP_EVAL : sensor de temperatura (prioridad puerta)

    TEMP_EVAL --> TEMP_EN_RANGO : -15 °C <= T <= 3 °C
    TEMP_EVAL --> TEMP_FUERA_RANGO : T < -15 °C o T > 3 °C

    TEMP_EN_RANGO --> CICLO : LED OFF; LCD normal
    TEMP_FUERA_RANGO --> CICLO : LED rojo ON; LCD con alarma
    PUERTA_ABIERTA --> CICLO : LED rojo ON; LCD Puerta Abierta

    CICLO --> LEER_SENSORES : cada 1000 ms

    note right of PUERTA_ABIERTA: Evento de puerta detectado.<br/>Se indica en LCD y LED.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Control de Camara Frigorifica

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6, p_7, p_8\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9, t_{10}\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0, 0, 0, 0, 0)$, ubicando el unico token inicial en $p_0$ (`INICIO` / ciclo de control).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas y mensajes en la pantalla LCD:

| Marcado | Plaza Activa | Estado del Sistema | LED (D13) | Mensaje LCD |
|---------|--------------|--------------------|-----------|-------------|
| $M_0$ | $p_0$ | `INICIO` / inicio de ciclo | OFF | — |
| $M_1$ | $p_1$ | `MICROCONTROLADOR` activo | OFF | — |
| $M_2$ | $p_2$ | `SENSOR_PUERTA` | OFF | — |
| $M_3$ | $p_3$ | `PUERTA_ABIERTA` | ON | `Puerta Abierta` |
| $M_4$ | $p_4$ | `PUERTA_CERRADA` | segun temperatura | — |
| $M_5$ | $p_5$ | `SENSOR_TEMP` | OFF | — |
| $M_6$ | $p_6$ | `EVALUAR_TEMP` | OFF | — |
| $M_7$ | $p_7$ | `TEMP_EN_RANGO` | OFF | `Temp: XX C` |
| $M_8$ | $p_8$ | `TEMP_FUERA_RANGO` | ON | `Temp: XX C - ALARMA` |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_0\}$ | $\{p_1\}$ | Inicio del ciclo de control (cada 1000 ms) |
| $t_1$ | $\{p_1\}$ | $\{p_2\}$ | Activar lectura del sensor de puerta (PING))) |
| $t_2$ | $\{p_2\}$ | $\{p_3\}$ | Distancia > 335 unidades -> puerta abierta |
| $t_3$ | $\{p_2\}$ | $\{p_4\}$ | Distancia <= 335 unidades -> puerta cerrada |
| $t_4$ | $\{p_3\}$ | $\{p_5\}$ | Puerta abierta: LED ON y LCD `Puerta Abierta`; continuar a temperatura |
| $t_5$ | $\{p_4\}$ | $\{p_5\}$ | Puerta cerrada: continuar a lectura de temperatura |
| $t_6$ | $\{p_5\}$ | $\{p_6\}$ | Leer sensor de temperatura TMP36 (A1) y convertir a °C |
| $t_7$ | $\{p_6\}$ | $\{p_7\}$ | -15 °C <= T <= 3 °C -> temperatura en rango |
| $t_8$ | $\{p_6\}$ | $\{p_8\}$ | T < -15 °C o T > 3 °C -> temperatura fuera de rango |
| $t_9$ | $\{p_7\}$ | $\{p_0\}$ | LED OFF; LCD muestra temperatura normal; retornar al ciclo |
| $t_{10}$ | $\{p_8\}$ | $\{p_0\}$ | LED ON (alarma); LCD muestra temperatura con alarma; retornar al ciclo |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($p_0$ marcada). Cada 1000 ms se dispara $t_0$ llevando el token a $p_1$ (microcontrolador activo). Desde $p_1$, $t_1$ activa el sensor de puerta ($p_2$). Si la distancia supera las 335 unidades, $t_2$ transita a $p_3$ (puerta abierta), donde se enciende el LED y se indica en el LCD; si no, $t_3$ transita a $p_4$ (puerta cerrada) y continua hacia el sensor de temperatura. Desde $p_5$ (sensor temperatura) se llega a $p_6$ (evaluar temperatura). Si la temperatura esta en el rango objetivo -15 °C a 3 °C, $t_7$ lleva a $p_7$ (temperatura en rango, LED apagado); si esta fuera, $t_8$ lleva a $p_8$ (temperatura fuera de rango, LED encendido como alarma). Ambas ramas retornan a $p_0$ ($t_9$, $t_{10}$) para iniciar un nuevo ciclo.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transicion $t_j \in T$ consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{8} \mu(p_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Ciclo de control**: el modelo retorna siempre a $p_0$ tras atender puerta y temperatura, por lo que el ciclo de control no se bloquea y se repite periodicamente cada 1000 ms.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware configura el pin de temperatura como entrada, el pin de puerta como salida (trigger del ultrasonido), el pin del LED como salida e inicializa la pantalla LCD 16×2 con `lcd.begin(16,2)`.

El nucleo de decision del programa se implementa en `loop()`, invocado ciclicamente cada 1000 ms. La estructura de `loop()` materializa el orden exacto: primero lee la temperatura del sensor TMP36 (`A1`) y la convierte a grados Celsius; luego evalua si esta dentro del rango objetivo (-15 °C a 3 °C) para apagar o encender el LED rojo (`D13`); a continuacion lee la distancia del sensor PING))) (`D7`) y determina si la puerta esta abierta (distancia > 335) o cerrada, encendiendo el LED ante puerta abierta; finalmente muestra en el LCD la temperatura y el estado de la puerta, con un retardo de 1 segundo entre ciclos.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware opera con un ciclo de control de 1000 ms. Cada ciclo realiza: lectura de temperatura, conversion a °C, evaluacion de umbrales, lectura de distancia del sensor de puerta, actualizacion del LED y refresco de la pantalla LCD.

El tiempo de respuesta del sistema es inferior a 1 minuto ante cambios en la demanda termica (por ejemplo, apertura de la puerta), cumpliendo el requisito de especificacion. La desviacion permitida en el mantenimiento de temperatura es de +/- 0,5 °C dentro del rango objetivo -15 °C a 3 °C.

### 4.3 Casos de Prueba y Verificacion de Bordes del ADC

La siguiente tabla define los escenarios de verificacion que recorren los estados de temperatura en rango/fuera de rango y los estados de puerta abierta/cerrada:

| Caso de Prueba | Temperatura | Distancia (puerta) | LED D13 | LCD | Estado Esperado |
|----------------|-------------|--------------------|---------|-----|-----------------|
| Temperatura en rango: 0 °C | 0 °C | <= 335 (cerrada) | OFF | `Temp: 0 C` / `Puerta Cerrada` | `TEMP_EN_RANGO` |
| Temperatura alta: 10 °C | 10 °C | <= 335 (cerrada) | ON | `Temp: 10 C` / `Puerta Cerrada` | `TEMP_FUERA_RANGO` |
| Temperatura baja: -20 °C | -20 °C | <= 335 (cerrada) | ON | `Temp: -20 C` / `Puerta Cerrada` | `TEMP_FUERA_RANGO` |
| Temperatura en rango: -10 °C | -10 °C | > 335 (abierta) | ON | `Temp: -10 C` / `Puerta Abierta` | `PUERTA_ABIERTA` |
| Borde inferior del rango: -15 °C | -15 °C | <= 335 (cerrada) | OFF | `Temp: -15 C` / `Puerta Cerrada` | `TEMP_EN_RANGO` (limite inferior incluido) |
| Borde superior del rango: 3 °C | 3 °C | <= 335 (cerrada) | OFF | `Temp: 3 C` / `Puerta Cerrada` | `TEMP_EN_RANGO` (limite superior incluido) |
| Umbral de puerta: distancia = 335 | 0 °C | 335 | OFF | `Temp: 0 C` / `Puerta Cerrada` | `PUERTA_CERRADA` (limite inferior de puerta cerrada) |
| Umbral de puerta: distancia = 336 | 0 °C | 336 | ON | `Temp: 0 C` / `Puerta Abierta` | `PUERTA_ABIERTA` (primer valor interpretado como abierta) |

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Sensado de temperatura sin compensacion de referencia**: el sensor TMP36 se lee directamente por el ADC de 10 bits sin acondicionamiento adicional ni calibracion punto-a-punto contra un termometro de referencia.
* **Deteccion de puerta por ultrasonido aproximada**: el sensor PING))) estima la apertura de la puerta a partir de una distancia umbral (335 unidades); no es un sensor de contacto mecanico ni detecta el estado real del cierre hermético.
* **Control por umbral simple**: el sistema enciende/apaga el LED segun umbrales de temperatura y puerta; no implementa un algoritmo PID ni regulacion proporcional de la potencia de refrigeracion.
* **Pantalla LCD sin gestion de contraste**: la LCD se muestra en paralelo 4 bits sin control de contraste dinamico ni gestion de la resistencia del LED/anodo mas alla del montaje basico.
* **Ausencia de comunicaciones y registros historicos**: el prototipo no incluye interfaz UART, aplicacion movil ni almacenamiento de registros historicos de temperatura y consumo energetico, a diferencia de lo sugerido en la especificacion inicial.
* **Ciclo bloqueante con `delay(1000)`**: el firmware usa `delay()` entre lecturas, por lo que no es una arquitectura de super-loop sin esperas bloqueantes; eventos muy breves entre ciclos podrían no detectarse.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Periodo de muestreo | 1000 | ms | Lectura de sensores, evaluacion de estado, actualizacion de salidas y LCD |
| Rango objetivo de temperatura | -15 a 3 | °C | Banda de conservacion optima de carne |
| Desviacion permitida | +/- 0,5 | °C | Precision de mantenimiento de temperatura |
| Tiempo de respuesta | < 60 | s | Adaptacion ante apertura de puerta o cambios termicos |
| Umbral de puerta abierta | distancia > 335 | unidades | Lectura del sensor PING))) interpretada como puerta abierta |
| Umbral de puerta cerrada | distancia <= 335 | unidades | Lectura del sensor PING))) interpretada como puerta cerrada |
| Pin sensor temperatura | A1 | — | Entrada analogica del sensor TMP36 |
| Pin sensor puerta | D7 | — | Salida trigger / entrada echo del sensor PING))) |
| Pin LED alarma | D13 | — | LED indicador rojo; ON = fuera de rango o puerta abierta |
| Pantalla LCD | 16×2 | — | Paralelo 4 bits (RS D12, EN D11, D4–D7 en D5–D2) |
