# Sistema para Controlar Estacionamientos

## 1. Especificacion del Sistema

El Sistema para Controlar Estacionamientos es un sistema embebido de gestion de lugares disponibles implementado sobre microcontrolador Arduino. El dispositivo monitoriza de forma continua la distancia al objeto mas cercano mediante un sensor ultrasonico HC-SR04 y, segun la distancia medida, senaliza la disponibilidad del lugar mediante un LED RGB (verde para disponible, rojo para ocupado) y brinda asistencia al conductor durante la maniobra de estacionamiento mediante un buzzer pasivo cuyo sonido varia en frecuencia e intermitencia segun la proximidad a la pared. Adicionalmente, el sistema provee informacion a traves de una pantalla en la entrada del estacionamiento indicando las ubicaciones disponibles.

El firmware ejecuta un ciclo de lectura del sensor ultrasonico, evaluacion de criterios de distancia y actualizacion de salidas (LED RGB y buzzer) en cada iteracion del bucle principal.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Indicar al usuario la disponibilidad del lugar mediante un LED RGB: verde cuando el lugar esta disponible y rojo cuando esta ocupado. |
| RF2 | Proveer alertas auditivas al usuario mediante un Buzzer pasivo durante el proceso de estacionamiento. |
| RF3 | Proveer al usuario informacion a traves de la pantalla en la entrada del estacionamiento, indicando las ubicaciones disponibles. |
| RF4 | Encender el LED en verde y apagar el buzzer cuando la distancia al objeto mas cercano sea mayor a 50 cm (lugar disponible). |
| RF5 | Encender el LED en rojo y activar el buzzer a 350 Hz cuando la distancia este entre 20 cm y 30 cm. |
| RF6 | Encender el LED en rojo y activar el buzzer a 550 Hz cuando la distancia este entre 10 cm y 20 cm. |
| RF7 | Encender el LED en rojo y activar el buzzer a 700 Hz cuando la distancia sea menor o igual a 10 cm. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | El tiempo de respuesta del Buzzer debe ser igual o inferior a 1 ms. |
| RNF2 | Los criterios de decision para los sonidos seran: entre 30 cm y 20 cm sonido grave con intermitencia baja; entre 20 cm y 10 cm sonido agudo con intermitencia baja; menor o igual a 10 cm sonido agudo con intermitencia alta. |
| RNF3 | Los criterios de decision para las luces del LED RGB seran: a 50 cm o menos de la pared el color sera rojo (ocupado); a una distancia mayor de 50 cm el color sera verde (disponible). |
| RNF4 | El sistema debe ser escalable y economico, apto para centros comerciales y estacionamientos privados. |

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
        HC_SR04["Sensor ultrasonico HC-SR04<br/>distancia al objeto mas cercano<br/>Trigger pin 7, Echo pin 6"]
        PWR["Alimentacion 5 V / GND<br/>(desde la placa Arduino)"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Controladora<br/>Arduino UNO"]
        direction TB
        LECTURA["Lectura del sensor ultrasonico<br/>medicion de distancia en cm"]
        LOGICA["Logica de decisiones por distancia<br/>LED RGB: rojo <= 50 cm, verde > 50 cm<br/>Buzzer: 350 / 550 / 700 Hz segun rango"]
    end

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        BUZZER["Buzzer pasivo<br/>pin 8<br/>sonido segun proximidad a la pared"]:::alert
        LED_RGB["LED RGB<br/>pin 12 (verde), pin 13 (rojo)<br/>resistencia 100 Ω<br/>verde: disponible / rojo: ocupado"]
        PANTALLA["Pantalla en la entrada<br/>muestra ubicaciones disponibles<br/>del estacionamiento"]
    end

    %% Conexiones Entradas -> MCU
    HC_SR04 -->|"Trigger / Echo"| MCU
    PWR --> MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin 8"| BUZZER
    MCU -->|"Pin 12 / 13"| LED_RGB
    MCU -->|"Pantalla"| PANTALLA

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable.

### Circuito en Tinkercad

*Circuito simulado en Tinkercad: Arduino UNO, sensor ultrasonico HC-SR04 (Trigger pin 7, Echo pin 6), buzzer pasivo (pin 8) y LED RGB (pin 12 verde, pin 13 rojo con resistencia 100 Ω). La pantalla en la entrada se describe a nivel logico y no se modela en la simulacion de Tinkercad.*

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| Sensor ultrasonico HC-SR04 | Mide la distancia al objeto mas cercano; Trigger pin **7**, Echo pin **6** |
| Alimentacion 5 V / GND | Suministrada desde la placa Arduino hacia el sensor, el buzzer y el LED RGB |

### 2.1.2 Bloque central: Controladora (Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| Lectura del sensor ultrasonico | Medicion de distancia mediante `pulseIn` del pin Echo y conversion a centímetros |
| Logica de decisiones por distancia | Evalua los criterios de encendido de LED RGB y activacion del buzzer segun rangos de distancia |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Función y comportamiento |
|--------|-----|--------------------------|
| Buzzer pasivo | **D8** | Emitir sonido para alarmar al conductor de la cercania a la pared; 350 Hz, 550 Hz o 700 Hz segun el rango de distancia |
| LED RGB verde | **D12** | Con resistencia 100 Ω; se enciende cuando la distancia es mayor a 50 cm (lugar disponible) |
| LED RGB rojo | **D13** | Con resistencia 100 Ω; se enciende cuando la distancia es de 50 cm o menos (lugar ocupado) |
| Pantalla en la entrada | — | Muestra de forma clara y visual los lugares disponibles en el estacionamiento |

### 2.1.4 Notas al pie

1. **Resistencia del LED RGB:** se utiliza una resistencia de 100 Ω para el LED RGB en el circuito de simulacion.
2. **Pantalla de entrada:** la pantalla que muestra las ubicaciones disponibles forma parte de los requisitos funcionales del sistema real, pero no se detalla en el codigo de simulacion de Tinkercad.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor ultrasonico HC-SR04 | Trigger pin 7, Echo pin 6 | Medicion de distancia y conversion a centímetros |
| Arduino UNO | CPU / Reloj | Ejecucion del bucle principal, lectura del sensor y evaluacion de criterios de distancia |
| Buzzer pasivo | Pin 8 (Digital) | Generacion de tonos de alarma (350 Hz, 550 Hz, 700 Hz) mediante `tone()` y `noTone()` |
| LED RGB verde | Pin 12 (+ 100 Ω) | Senalizacion de lugar disponible (distancia > 50 cm) |
| LED RGB rojo | Pin 13 (+ 100 Ω) | Senalizacion de lugar ocupado (distancia <= 50 cm) |
| Pantalla en la entrada | Interfaz de visualizacion | Muestra las ubicaciones disponibles del estacionamiento |

### 2.3 Diagrama de Estado (Logica de Control)

```mermaid
stateDiagram-v2
    [*] --> P0

    P0 --> P1 : lectura de distancia del sensor ultrasonico
    P1 --> P2 : analisis de los valores obtenidos

    P2 --> P4 : distancia menor o igual a 50 cm (vehiculo presente)
    P2 --> P3 : distancia mayor a 50 cm (lugar disponible)

    P4 --> P5 : deteccion de presencia y activacion de LED RGB rojo (ocupado)
    P5 --> P6 : evaluacion de distancia para definir el sonido del buzzer

    P6 --> P7 : distancia entre 20 cm y 30 cm -> buzzer 350 Hz
    P6 --> P8 : distancia entre 10 cm y 20 cm -> buzzer 550 Hz
    P6 --> P9 : distancia menor o igual a 10 cm -> buzzer 700 Hz

    P7 --> P0 : realimentacion mediante T9
    P8 --> P0 : realimentacion mediante T10
    P9 --> P0 : realimentacion mediante T11

    P3 --> P10 : activacion de LED RGB verde (disponible)
    P10 --> P0 : realimentacion mediante T13

    note right of P2
        P0: entrada de valores de distancia
        P1: procesador de informacion
        P2: analisis de valores y bifurcacion
    end note

    note right of P6
        P5: LED RGB rojo (ocupado)
        P3: lugar disponible sin vehiculo
        P10: LED RGB verde (disponible)
    end note
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Estacionamiento

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas, compuesta por 11 plazas y 14 transiciones.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $n$:

* **Conjunto de plazas**: $P = \{P_0, P_1, P_2, P_3, P_4, P_5, P_6, P_7, P_8, P_9, P_{10}\}$
* **Conjunto de transiciones**: $T = \{T_0, T_1, T_2, T_3, T_4, T_5, T_6, T_7, T_8, T_9, T_{10}, T_{11}, T_{12}, T_{13}\}$
* **Marcado inicial**: $n = (1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)`, ubicando el unico token inicial en $P_0$.

Cada plaza representa una etapa del ciclo de control:

| Marcado | Plaza Activa | Estado del Sistema | Sensores y Actuadores |
|---------|--------------|--------------------|-----------------------|
| $n_0$ | $P_0$ | Entrada de valores de distancia | Lectura de la distancia con el objeto mas cercano |
| $n_1$ | $P_1$ | Procesador de informacion | Procesamiento de los valores obtenidos del sensor |
| $n_2$ | $P_2$ | Analisis de valores | Evaluacion de la distancia y bifurcacion del flujo |
| $n_3$ | $P_3$ | Lugar disponible | Distancia mayor a 50 cm |
| $n_4$ | $P_4$ | Vehiculo presente | Distancia menor o igual a 50 cm |
| $n_5$ | $P_5$ | LED RGB rojo activado | Lugar ocupado, senalizacion roja |
| $n_6` | $P_6` | Evaluacion de distancia para el buzzer | Definicion del sonido segun proximidad |
| $n_7$ | $P_7` | Buzzer 350 Hz | Distancia entre 20 cm y 30 cm |
| $n_8` | $P_8` | Buzzer 550 Hz | Distancia entre 10 cm y 20 cm |
| $n_9` | $P_9` | Buzzer 700 Hz | Distancia menor o igual a 10 cm |
| $n_{10}` | $P_{10}` | LED RGB verde activado | Lugar disponible, senalizacion verde |

### 3.2 Funciones de Entrada, Salida y Guardas de las 14 Transiciones

| Transicion | Entrada $I(T)$ | Salida $O(T)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $T_0` | $\{P_0\}$ | $\{P_1\}$ | Lectura de los valores de distancia del sensor |
| $T_1` | $\{P_1\}$ | $\{P_2\}$ | Datos procesados listos para el analisis |
| $T_2` | $\{P_2\}$ | $\{P_4\}$ | Distancia menor o igual a 50 cm (presencia de vehiculo) |
| $T_3` | $\{P_2\}$ | $\{P_3\}$ | Distancia mayor a 50 cm (lugar disponible) |
| $T_4` | $\{P_4\}$ | $\{P_5\}$ | Activacion del estado LED RGB rojo (lugar ocupado) |
| $T_5` | $\{P_5\}$ | $\{P_6\}$ | Transicion hacia evaluacion de distancia para el buzzer |
| $T_6` | $\{P_6\}$ | $\{P_7\}$ | Distancia entre 20 cm y 30 cm |
| $T_7` | $\{P_6\}$ | $\{P_8\}$ | Distancia entre 10 cm y 20 cm |
| $T_8` | $\{P_6\}$ | $\{P_9\}$ | Distancia menor o igual a 10 cm |
| $T_9` | $\{P_7\}$ | $\{P_0\}$ | Buzzer 350 Hz activado; realimentacion al sistema |
| $T_{10}` | $\{P_8\}$ | $\{P_0\}$ | Buzzer 550 Hz activado; realimentacion al sistema |
| $T_{11}` | $\{P_9\}$ | $\{P_0\}$ | Buzzer 700 Hz activado; realimentacion al sistema |
| $T_{12}` | $\{P_3\}$ | $\{P_{10}\}$ | Activacion del estado LED RGB verde (lugar disponible) |
| $T_{13}` | $\{P_{10}\}` | $\{P_0\}$ | Realimentacion del sistema al estado inicial |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al iniciarse el sistema, la red esta en $n_0$ ($P_0$ marcada). La transition $T_0` lee los valores de distancia del sensor ultrasonico y lleva el token a $P_1$ (procesador). En $P_1`, los datos se procesan y $T_1` transfiere el token a $P_2` (analisis de valores).

En $P_2` el sistema bifurca segun la distancia medida:
* Si la distancia es menor o igual a 50 cm, se dispara $T_2` hacia $P_4` (vehiculo presente), luego $T_4` hacia $P_5` (LED RGB rojo activado, lugar ocupado), y $T_5` hacia $P_6` donde se evalua la distancia para definir el sonido del buzzer:
  - Entre 20 cm y 30 cm: $T_6` hacia $P_7` (buzzer 350 Hz), realimentacion mediante $T_9` a $P_0`.
  - Entre 10 cm y 20 cm: $T_7` hacia $P_8` (buzzer 550 Hz), realimentacion mediante $T_{10}` a $P_0`.
  - Menor o igual a 10 cm: $T_8` hacia $P_9` (buzzer 700 Hz), realimentacion mediante $T_{11}` a $P_0`.
* Si la distancia es mayor a 50 cm, se dispara $T_3` hacia $P_3` (lugar disponible), luego $T_{12}` hacia $P_{10}` (LED RGB verde activado), y realimentacion mediante $T_{13}` a $P_0`.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: cada transición consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, manteniendo la suma de marcas invariante ($\sum \mu(P_i) = 1$). El modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Ciclo de operacion**: el sistema opera en un ciclo continuo de medicion de distancia, sin estado de bloqueo permanente; tras cada accion (activacion de LED o buzzer) el token retorna a $P_0` para una nueva lectura.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware configura el pin 8 como salida para el buzzer, el pin 12 como salida para el componente verde del LED RGB y el pin 13 como salida para el componente rojo del LED RGB.

El nucleo de decision del programa se implementa en `loop()`. En cada ciclo se captura la distancia medida por el sensor ultrasonico HC-SR04 mediante la funcion `readUltrasonicDistance(7, 6)`, que genera el pulso de trigger, lee el echo con `pulseIn` y convierte el resultado a centímetros. Luego se evalúan los criterios de control:
* Si la distancia es mayor a 50 cm: se enciende el LED verde (pin 12 HIGH), se apaga el LED rojo (pin 13 LOW) y se silencia el buzzer (`noTone(8)`).
* Si la distancia está entre 20 cm y 30 cm: se enciende el LED rojo y se activa el buzzer a 350 Hz (`tone(8, 350)`).
* Si la distancia está entre 10 cm y 20 cm: se enciende el LED rojo y se activa el buzzer a 550 Hz (`tone(8, 550)`).
* Si la distancia es menor o igual a 10 cm: se enciende el LED rojo y se activa el buzzer a 700 Hz (`tone(8, 700)`).

Al final de cada iteracion se incluye un `delay(10)` para mejorar el rendimiento de la simulacion.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware lee el sensor ultrasonico y actualiza las salidas en cada ciclo del bucle principal, con un retardo de 10 ms entre iteraciones para mejorar el rendimiento de la simulacion. Los casos probados en la simulación evidencian el comportamiento esperado: a distancia mayor a 50 cm el LED se enciende en verde y el buzzer queda apagado; a distancias menores o iguales a 50 cm el LED se enciende en rojo y el buzzer suena a 350 Hz, 550 Hz o 700 Hz segun el rango de proximidad.

### 4.3 Casos de Prueba y Verificacion de Bordes

La siguiente tabla define los escenarios de verificacion que recorren los rangos de distancia, los colores del LED RGB y las frecuencias del buzzer:

| Caso de Prueba (distancia) | LED RGB | Buzzer | Estado Esperado |
|----------------------------|---------|--------|-----------------|
| Mayor a 50 cm (ej. 50.7 cm) | Verde | Apagado | Lugar disponible |
| Entre 20 cm y 30 cm (ej. 27.4 cm) | Rojo | 350 Hz | Vehiculo presente, alarma grave |
| Entre 10 cm y 20 cm (ej. 18.5 cm) | Rojo | 550 Hz | Vehiculo cercano, alarma aguda |
| Menor o igual a 10 cm (ej. 2.3 cm) | Rojo | 700 Hz | Vehiculo muy cerca, alarma aguda alta |
| Exactamente 50 cm | Rojo | — | Límite de lugar ocupado |
| Exactamente 30 cm | Rojo | 350 Hz | Limite superior del primer rango de buzzer |
| Exactamente 20 cm | Rojo | 550 Hz | Limite inferior del primer rango / superior del segundo |
| Exactamente 10 cm | Rojo | 700 Hz | Limite inferior del segundo rango / superior del tercero |

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Simulacion en Tinkercad:** el circuito se valida en Tinkercad con sensor ultrasonico HC-SR04, buzzer pasivo y LED RGB; la pantalla en la entrada que muestra las ubicaciones disponibles no se modela en la simulacion.
* **Tiempo de respuesta del buzzer:** el requisito no funcional establece un tiempo de respuesta igual o inferior a 1 ms; este valor debe verificarse experimentalmente en hardware real.
* **Criterios de decisión:** los rangos de distancia para el LED RGB (<= 50 cm rojo, > 50 cm verde) y para el buzzer (350/550/700 Hz segun proximidad) se implementan tal como se especifica en el informe y deben calibrarse segun el entorno real del estacionamiento.
* **Escalabilidad:** el sistema esta disenado para ser replicable en múltiples lugares de estacionamiento, pero el informe y la simulación contemplan un lugar individual.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Pin Trigger HC-SR04 | 7 | — | Pulso de trigger del sensor ultrasonico |
| Pin Echo HC-SR04 | 6 | — | Lectura del eco del sensor ultrasonico |
| Pin buzzer pasivo | 8 | — | Salida de tono de alarma sonora |
| Pin LED RGB verde | 12 | — | Senalizacion de lugar disponible |
| Pin LED RGB rojo | 13 | — | Senalizacion de lugar ocupado |
| Resistencia LED RGB | 100 | Ω | Limitacion de corriente del LED RGB |
| Umbral de lugar ocupado | <= 50 | cm | Distancia a partir de la cual el lugar se considera ocupado |
| Umbral de lugar disponible | > 50 | cm | Distancia a partir de la cual el lugar se considera disponible |
| Rango buzzer grave | 20 – 30 | cm | Buzzer a 350 Hz, intermitencia baja |
| Rango buzzer agudo | 10 – 20 | cm | Buzzer a 550 Hz, intermitencia baja |
| Rango buzzer agudo alta | <= 10 | cm | Buzzer a 700 Hz, intermitencia alta |
| Frecuencia buzzer rango 1 | 350 | Hz | Sonido grave para distancia 20–30 cm |
| Frecuencia buzzer rango 2 | 550 | Hz | Sonido agudo para distancia 10–20 cm |
| Frecuencia buzzer rango 3 | 700 | Hz | Sonido agudo para distancia <= 10 cm |
| Tiempo de respuesta del buzzer | <= 1 | ms | Tiempo maximo de respuesta del buzzer (requerimiento no funcional) |
| Retardo entre lecturas | 10 | ms | Delay entre iteraciones del bucle principal en simulacion |
