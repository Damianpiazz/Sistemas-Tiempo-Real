# Sistema de Automatizacion de Invernadero Inteligente con Protocolo I2C

## 1. Especificacion del Sistema

El Sistema de Automatizacion de Invernadero Inteligente es un sistema embebido de control ambiental implementado sobre microcontroladores Arduino Uno (ATmega328P) que gestiona de forma autónoma la temperatura, humedad y luminosidad de uno o más invernaderos. Utiliza sensores TMP36 (temperatura), sensor de humedad del suelo y fotorresistencia (luminosidad), y acciona actuadores: servomotor de apertura de ventanas, ventilador, sistema de riego, calefacción y tira LED de iluminación. Implementa el protocolo I2C en arquitectura maestro-esclavo: dos Arduinos esclavos (invernaderos) proveen datos sensados a un Arduino maestro que los muestra en una pantalla LCD 16×2 mediante un teclado 4×4 para selección de invernadero.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer continuamente la temperatura mediante sensor TMP36 en `A0` y escalar el valor ADC a grados Celsius. |
| RF2 | Si la temperatura es mayor o igual a 30 °C, activar el servomotor moviéndolo a 180° (apertura de ventana) y poner en alto el pin de ventilación; si es menor a 30 °C, devolver el servomotor a 0°. |
| RF3 | Si la temperatura es menor a 15 °C, encender la lámpara de calefacción (pin 4). |
| RF4 | Leer el sensor de humedad del suelo en `A1` y escalar el valor ADC a porcentaje (0–100 %). Si la humedad es menor o igual a 60 %, accionar el sistema de riego (pin 8); si es mayor, desactivarlo. |
| RF5 | Leer el sensor de luz (fotorresistencia) en `A2` y escalar el valor ADC a porcentaje (1 %–100 %). Si la luminosidad es menor al 40 %, encender la tira LED NeoPixels; si es mayor, apagarla. |
| RF6 | Implementar comunicación I2C maestro-esclavo entre dos Arduinos esclavos (invernaderos) y un Arduino maestro, solicitando los datos de temperatura, humedad y luz al esclavo seleccionado y mostrándolos en una pantalla LCD 16×2 mediante un teclado 4×4. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Arquitectura maestro-esclavo mediante protocolo I2C (SDA en A4, SCL en A5) que permite independencia y escalabilidad a n invernaderos, cada uno con su propio microcontrolador. |
| RNF2 | Los Arduinos esclavos se encargan de sensar y actuar localmente según umbrales; el Arduino maestro solo solicita y muestra los datos en la pantalla LCD. |
| RNF3 | Declarar explícitamente que el prototipo se implementó en el simulador Tinkercad y que no se realizó simulación de hardware físico real. |
| RNF4 | La pantalla LCD y el teclado son interfaz de usuario para monitorización y selección de invernadero; no intervienen en las decisiones locales de control de los esclavos. |

## 2. Arquitectura y Diagrama en Bloques del Sistema

### 2.1 Estructura Funcional por Bloques

El sistema se organiza en tres grandes etapas siguiendo el flujo de izquierda a derecha: **Invernaderos esclavos → Bus I2C → Control central maestro**.

```mermaid
flowchart LR
    %% Estilos
    classDef default fill:#ffffff,stroke:#333333,stroke-width:1.5px,color:#000000;
    classDef mcu fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px,color:#000000;

    %% Invernadero 1 (Esclavo 1)
    subgraph INV1 ["Invernadero 1 (Esclavo I2C dir. 8)"]
        direction TB
        ST1["Sensor temperatura TMP36<br/>(pin A0)"]
        SH1["Sensor humedad suelo<br/>(pin A1)"]
        SL1["Sensor luz fotorresistencia<br/>(pin A2)"]
        E1["Arduino UNO esclavo 1<br/>direccion I2C: 8"]
        ACT1["Actuadores invernadero 1<br/>servo D13, ventilador D12,<br/>riego D8, calefaccion D4,<br/>tira LED D11"]
    end

    ST1 --> E1
    SH1 --> E1
    SL1 --> E1
    E1 --> ACT1

    %% Invernadero 2 (Esclavo 2)
    subgraph INV2 ["Invernadero 2 (Esclavo I2C dir. 7)"]
        direction TB
        ST2["Sensor temperatura TMP36<br/>(pin A0)"]
        SH2["Sensor humedad suelo<br/>(pin A1)"]
        SL2["Sensor luz fotorresistencia<br/>(pin A2)"]
        E2["Arduino UNO esclavo 2<br/>direccion I2C: 7"]
        ACT2["Actuadores invernadero 2<br/>servo D13, ventilador D12,<br/>riego D8, calefaccion D4,<br/>tira LED D11"]
    end

    ST2 --> E2
    SH2 --> E2
    SL2 --> E2
    E2 --> ACT2

    %% Control Central (Maestro)
    subgraph CENTRAL ["Control Central (Maestro I2C)"]
        direction TB
        TEC["Teclado 4x4<br/>filas 13,10,9,8 / columnas 7,6,5,4"]
        M["Arduino UNO maestro<br/>I2C maestro"]
        LCD["Pantalla LCD 16x2<br/>pines 12,11,5,4,3,2"]
    end

    TEC --> M
    M --> LCD

    %% Bus I2C
    E1 <-->|"I2C SDA A4 / SCL A5"| M
    E2 <-->|"I2C SDA A4 / SCL A5"| M

    style INV1 fill:none,stroke:none
    style INV2 fill:none,stroke:none
    style CENTRAL fill:none,stroke:none
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable. Las líneas dobles representan el bus I2C (SDA/SCL) entre esclavos y maestro.

### Esquema de conexiones (Tinkercad / Arduino UNO)

```mermaid
flowchart LR
    subgraph ESCLAVO ["Arduino UNO Esclavo (Invernadero)"]
        A0["A0 - Sensor temperatura TMP36"]
        A1["A1 - Sensor humedad suelo"]
        A2["A2 - Sensor luz fotorresistencia"]
        A4["A4 - SDA (I2C)"]
        A5["A5 - SCL (I2C)"]
        D4["D4 - Calefaccion"]
        D8["D8 - Riego"]
        D11["D11 - Tira LED NeoPixels"]
        D12["D12 - Ventilador"]
        D13["D13 - Servomotor ventanas"]
    end

    subgraph MAESTRO ["Arduino UNO Maestro (Control Central)"]
        K1["Teclado filas: 13, 10, 9, 8"]
        K2["Teclado columnas: 7, 6, 5, 4"]
        L1["LCD RS: 12, EN: 11, D4: 5, D5: 4, D6: 3, D7: 2"]
        M4["A4 - SDA (I2C)"]
        M5["A5 - SCL (I2C)"]
    end

    ESCLAVO <-->|"SDA/SCL"| MAESTRO
```

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| Sensor de temperatura TMP36 | Ingresa por el pin analogico **A0**; convierte ADC a °C (`Temperatura = -40 + 0.488155 * (analogRead(A0) - 20)`) |
| Sensor de humedad del suelo | Ingresa por el pin analogico **A1**; escala ADC a porcentaje (`map(..., 0, 117)`) |
| Sensor de luz (fotorresistencia) | Ingresa por el pin analogico **A2**; escala ADC a porcentaje (`map(..., 0, 152)`) |
| Teclado 4×4 (maestro) | Filas pines 13,10,9,8; columnas 7,6,5,4; selección de invernadero (1 o 2) |
| Alimentación 5 V / GND | Suministrada desde la placa Arduino UNO hacia sensores y actuadores |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| Arduino Esclavo (Invernadero 1 y 2) | Lectura de sensores locales (A0, A1, A2), control de actuadores locales (pins 4, 7, 8, 11, 12, 13), respuesta I2C al maestro (direcciones 8 y 7) |
| Arduino Maestro (Control Central) | Lectura del teclado 4×4, solicitud I2C de datos a esclavos (direcciones 8 y 7), visualización en LCD 16×2 (pines 12,11,5,4,3,2) |
| Protocolo I2C | SDA en A4, SCL en A5; arquitectura maestro-esclavo; transmisión de enteros (temperatura, humedad, luz) |
| Lógica de control por umbrales | Temp ≥ 30 °C → servo 180° + ventilación ON; Temp < 30 °C → servo 0°; Temp < 15 °C → calefacción ON; Humedad ≤ 60 % → riego ON; Luz ≤ 40 % → tira LED ON |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Función y comportamiento |
|--------|-----|--------------------------|
| Servomotor apertura de ventanas | **D13** (esclavo) | 0° cerrado / 180° abierto (temp ≥ 30 °C) |
| Ventilador | **D12** (esclavo) | HIGH cuando temp ≥ 30 °C |
| Sistema de riego (motor CC) | **D8** (esclavo) | HIGH cuando humedad ≤ 60 % |
| Calefacción (lámpara) | **D4** (esclavo) | HIGH cuando temp < 15 °C |
| Tira LED NeoPixels (iluminación) | **D11** (esclavo, 8 píxeles) | Violeta encendida cuando luz ≤ 40 %; apagada cuando luz > 40 % |
| Pantalla LCD 16×2 | **D12, D11, D5, D4, D3, D2** (maestro) | Muestra `Tempe.=XX C`, `Luz =XX %`, `Humedad =XX %` del invernadero seleccionado |
| Teclado 4×4 | Filas D13,D10,D9,D8 / Columnas D7,D6,D5,D4 (maestro) | Detección de tecla `1` (invernadero 1) o `2` (invernadero 2) para consulta I2C |

### 2.1.4 Notas al pie

1. **Direcciones I2C:** Esclavo 1 usa dirección 8, esclavo 2 usa dirección 7; el maestro solicita datos con `Wire.requestFrom` a dichas direcciones.
2. **Pin del servomotor:** el código del esclavo adjunta el servomotor al pin 13 (`servo_13.attach(13, 500, 2500)`).
3. **Umbrales estrictos:** temperatura ≥ 30 °C activa ventilación y apertura de ventana; < 30 °C cierra ventana; < 15 °C enciende calefacción. Humedad ≤ 60 % activa riego. Luz ≤ 40 % enciende tira LED.
4. **Tira LED NeoPixels:** 8 píxeles en color violeta (128, 0, 128) cuando se activa la iluminación; `pixels.clear()` al apagar.
5. **Pantalla LCD esclavo:** el código del esclavo instancia una LCD (`Adafruit_LiquidCrystal lcd_1(0)`) pero el informe indica que la visualización central se hace en el maestro.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor TMP36 | `A0` (Analogico) | Lectura ADC y conversion a °C (`Temperatura = -40 + 0.488155 * (analogRead(A0) - 20)`) |
| Sensor de humedad del suelo | `A1` (Analogico) | Lectura ADC y mapeo a porcentaje (`map(..., 0, 117)`) |
| Sensor de luz (fotorresistencia) | `A2` (Analogico) | Lectura ADC y mapeo a porcentaje (`map(..., 0, 152)`) |
| Arduino UNO Esclavo | I2C (A4 SDA, A5 SCL), direcciones 8 y 7 | Sensado local, actuado local por umbrales, respuesta I2C al maestro (`requestEvent` / `receiveEvent`) |
| Arduino UNO Maestro | I2C (A4 SDA, A5 SCL), teclado 4×4, LCD 16×2 | Selección de invernadero por teclado, solicitud I2C de datos, visualización en LCD |
| Servomotor ventanas | `D13` (esclavo) | 0° / 180° según temperatura ≥/< 30 °C |
| Ventilador | `D12` (esclavo) | HIGH cuando temperatura ≥ 30 °C |
| Motor de riego | `D8` (esclavo) | HIGH cuando humedad ≤ 60 % |
| Calefacción | `D4` (esclavo) | HIGH cuando temperatura < 15 °C |
| Tira LED NeoPixels | `D11` (esclavo, 8 px) | Violeta encendida cuando luz ≤ 40 %; apagada cuando > 40 % |
| Pantalla LCD 16×2 | `D12, D11, D5, D4, D3, D2` (maestro) | Muestra `Tempe.=XX C`, `Luz =XX %`, `Humedad =XX %` del invernadero seleccionado |
| Teclado 4×4 | Filas `13,10,9,8`, Columnas `7,6,5,4` (maestro) | Detección de tecla `1` (invernadero 1) o `2` (invernadero 2) para consulta I2C |

### 2.3 Diagrama de Estado (Maquina de Control)

```mermaid
stateDiagram-v2
    [*] --> EVALUAR

    EVALUAR --> TEMP_ALTA : temperatura >= 30 °C
    EVALUAR --> TEMP_NORMAL : temperatura < 30 °C
    TEMP_ALTA --> VENTANA_ABIERTA : servo a 180°
    TEMP_ALTA --> VENTILADOR_ON : pin 12 HIGH
    TEMP_NORMAL --> VENTANA_CERRADA : servo a 0°
    TEMP_NORMAL --> VENTILADOR_OFF : pin 12 LOW

    EVALUAR --> TEMP_BAJA : temperatura < 15 °C
    TEMP_BAJA --> CALEFACCION_ON : pin 4 HIGH

    EVALUAR --> HUMEDAD_BAJA : humedad <= 60 %
    EVALUAR --> HUMEDAD_OK : humedad > 60 %
    HUMEDAD_BAJA --> RIEGO_ON : pin 8 HIGH
    HUMEDAD_OK --> RIEGO_OFF : pin 8 LOW

    EVALUAR --> LUZ_BAJA : luz <= 40 %
    EVALUAR --> LUZ_OK : luz > 40 %
    LUZ_BAJA --> LED_ON : tira NeoPixels violeta
    LUZ_OK --> LED_OFF : tira NeoPixels apagada

    VENTANA_ABIERTA --> EVALUAR : fin de ciclo
    VENTILADOR_ON --> EVALUAR : fin de ciclo
    VENTANA_CERRADA --> EVALUAR : fin de ciclo
    VENTILADOR_OFF --> EVALUAR : fin de ciclo
    CALEFACCION_ON --> EVALUAR : fin de ciclo
    RIEGO_ON --> EVALUAR : fin de ciclo
    RIEGO_OFF --> EVALUAR : fin de ciclo
    LED_ON --> EVALUAR : fin de ciclo
    LED_OFF --> EVALUAR : fin de ciclo

    note right of TEMP_ALTA: Temperatura >= 30 °C.<br/>Ventana abierta y ventilador ON.
    note right of HUMEDAD_BAJA: Humedad <= 60 %.<br/>Riego activado.
    note right of LUZ_BAJA: Luz <= 40 %.<br/>Tira LED encendida.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Invernadero Inteligente

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6, p_7, p_8, p_9\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9, t_{10}, t_{11}, t_{12}\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0, 0, 0, 0, 0, 0)$, ubicando el unico token inicial en $p_0$ (`Set de Indicadores`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas:

| Marcado | Plaza Activa | Estado del Sistema | Servo (D13) | Ventilador (D12) | Riego (D8) | Calefaccion (D4) | Tira LED (D11) |
|---------|--------------|--------------------|-------------|------------------|------------|------------------|----------------|
| $M_0$ | $p_0$ | `SET_INDICADORES` (inicial) | — | — | — | — | — |
| $M_1$ | $p_1$ | `EVALUAR_INDICADORES` | — | — | — | — | — |
| $M_2$ | $p_2$ | `VENTANA_ABIERTA` (temp ≥ 30 °C) | 180° | — | — | — | — |
| $M_3$ | $p_3$ | `VENTILADOR_ON` (temp ≥ 30 °C) | — | ON | — | — | — |
| $M_4$ | $p_4$ | `VENTANA_CERRADA` (temp < 30 °C) | 0° | — | — | — | — |
| $M_5$ | $p_5$ | `VENTILADOR_OFF` (temp < 30 °C) | — | OFF | — | — | — |
| $M_6$ | $p_6$ | `RIEGO_ON` (humedad ≤ 60 %) | — | — | ON | — | — |
| $M_7$ | $p_7$ | `RIEGO_OFF` (humedad > 60 %) | — | — | OFF | — | — |
| $M_8$ | $p_8$ | `LED_ON` (luz ≤ 40 %) | — | — | — | — | ON (violeta) |
| $M_9$ | $p_9$ | `LED_OFF` (luz > 40 %) | — | — | — | — | OFF |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_0\}$ | $\{p_1\}$ | Inicio del sistema con seteo de valores máximos y mínimos de temperatura, luz y humedad |
| $t_1$ | $\{p_1\}$ | $\{p_2\}$ | Temperatura >= 30 °C |
| $t_1$ (rama 2) | $\{p_1\}$ | $\{p_3\}$ | Temperatura >= 30 °C (división: activar ventilador) |
| $t_2$ | $\{p_2, p_3\}$ | $\{p_1\}$ | Retorno a evaluación tras activar ventana y ventilador |
| $t_3$ | $\{p_1\}$ | $\{p_4\}$ | Temperatura < 30 °C |
| $t_3$ (rama 2) | $\{p_1\}$ | $\{p_5\}$ | Temperatura < 30 °C (división: desactivar ventilador) |
| $t_4$ | $\{p_4, p_5\}$ | $\{p_1\}$ | Retorno a evaluación tras desactivar ventana y ventilador |
| $t_5$ | $\{p_1\}$ | $\{p_6\}$ | Humedad <= 60 % |
| $t_6$ | $\{p_6\}$ | $\{p_1\}$ | Retorno a evaluación tras activar riego |
| $t_7$ | $\{p_1\}$ | $\{p_7\}$ | Humedad > 60 % |
| $t_8$ | $\{p_7\}$ | $\{p_1\}$ | Retorno a evaluación tras desactivar riego |
| $t_9$ | $\{p_1\}$ | $\{p_8\}$ | Luz <= 40 % |
| $t_{10}$ | $\{p_8\}$ | $\{p_1\}$ | Retorno a evaluación tras activar LED |
| $t_{11}$ | $\{p_1\}$ | $\{p_9\}$ | Luz > 40 % |
| $t_{12}$ | $\{p_9\}$ | $\{p_1\}$ | Retorno a evaluación tras desactivar LED |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($p_0$ marcada). Se dispara $t_0$ llevando el token a $p_1$ (evaluación de indicadores). Desde $p_1$, el sistema evalúa los tres indicadores de forma independiente:
* Si temperatura >= 30 °C, $t_1$ divide el token a $p_2$ (servomotor a 180°, ventana abierta) y $p_3$ (ventilador ON); ambos retornan a $p_1$ mediante $t_2$.
* Si temperatura < 30 °C, $t_3$ divide a $p_4$ (servomotor a 0°, ventana cerrada) y $p_5$ (ventilador OFF); ambos retornan mediante $t_4$.
* Si humedad <= 60 %, $t_5$ lleva a $p_6$ (riego ON) y retorna mediante $t_6$.
* Si humedad > 60 %, $t_7$ lleva a $p_7$ (riego OFF) y retorna mediante $t_8$.
* Si luz <= 40 %, $t_9$ lleva a $p_8$ (tira LED ON violeta) y retorna mediante $t_{10}$.
* Si luz > 40 %, $t_{11}$ lleva a $p_9$ (tira LED OFF) y retorna mediante $t_{12}$.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transicion consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{9} \mu(p_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Ciclo de control**: el modelo retorna siempre a $p_1$ tras atender cada indicador, por lo que el ciclo de evaluacion se repite continuamente.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()` del esclavo: inicia la tira NeoPixels (`pixels.begin()`), inicializa LCD, configura pines A0, A1, A2 como entradas y pines 8, 7, 4, 12, 13 como salidas, apaga todas las salidas iniciales, adjunta servomotor al pin 13 (`servo_13.attach(13, 500, 2500)`), configura LCD con retroiluminación, inicia I2C como esclavo (`Wire.begin(8)` para esclavo 1 o `Wire.begin(7)` para esclavo 2), asigna `receiveEvent` y `requestEvent`, abre puerto serie a 9600 baudios.

Durante `setup()` del maestro: inicia I2C (`Wire.begin()`), abre puerto serie a 9600 baudios, inicializa LCD 16×2 (`lcd_1.begin(16,2)`), configura teclado 4×4.

El nucleo de decision del esclavo se implementa en `loop()`: lee temperatura (A0), humedad (A1) y luz (A2); apaga todas las salidas por defecto; si temperatura >= 30 °C mueve servo a 180° y enciende ventilador (D12 HIGH), si no servo a 0°; si temperatura < 15 °C enciende calefacción (D4 HIGH); si humedad <= 60 % enciende riego (D8 HIGH); si luz <= 40 % enciende tira LED violeta, si no apaga. Los datos se envían al maestro mediante `requestEvent` (escribe Temperatura, Humedad, Luz por I2C).

El maestro en `loop()` lee el teclado 4×4; si se presiona `1` solicita datos al esclavo 1 (dirección 8) y si se presiona `2` al esclavo 2 (dirección 7); muestra en LCD temperatura, luz y humedad del invernadero seleccionado con retardos de 600 ms por pantalla, hasta que se presione una tecla para salir.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El esclavo opera en un ciclo continuo de lectura de sensores y actualización de actuadores sin retardo explícito entre lecturas (salvo el tiempo de ejecución del loop). El maestro muestra los datos en pantalla con retardos de 600 ms por pantalla (temperatura, luz, humedad) antes de volver a esperar tecla.

La simulación por software se realizó en Tinkercad. El informe no reporta métricas de jitter o latencia máxima.

### 4.3 Casos de Prueba y Verificacion de Bordes del ADC

La siguiente tabla define los escenarios de verificacion que recorren los estados de temperatura, humedad y luz:

| Caso de Prueba | Temperatura | Humedad | Luz | Servo (D13) | Ventilador (D12) | Riego (D8) | Calefaccion (D4) | Tira LED (D11) | Estado Esperado |
|----------------|-------------|---------|-----|-------------|------------------|------------|------------------|----------------|-----------------|
| Calor intenso | ≥ 30 °C | > 60 % | > 40 % | 180° | ON | OFF | OFF | OFF | `VENTANA_ABIERTA` / `VENTILADOR_ON` |
| Temperatura normal | < 30 °C y ≥ 15 °C | > 60 % | > 40 % | 0° | OFF | OFF | OFF | OFF | `VENTANA_CERRADA` / `VENTILADOR_OFF` |
| Frío nocturno | < 15 °C | > 60 % | > 40 % | 0° | OFF | OFF | ON | OFF | `CALEFACCION_ON` |
| Suelo seco | < 30 °C | ≤ 60 % | > 40 % | 0° | OFF | ON | OFF | OFF | `RIEGO_ON` |
| Humedad adecuada | < 30 °C | > 60 % | > 40 % | 0° | OFF | OFF | OFF | OFF | `RIEGO_OFF` |
| Oscuridad | < 30 °C | > 60 % | ≤ 40 % | 0° | OFF | OFF | OFF | ON (violeta) | `LED_ON` |
| Suficiente luz | < 30 °C | > 60 % | > 40 % | 0° | OFF | OFF | OFF | OFF | `LED_OFF` |
| Borde temp = 30 °C | 30 °C | > 60 % | > 40 % | 180° | ON | OFF | OFF | OFF | `VENTANA_ABIERTA` (>= 30 activa) |
| Borde temp = 15 °C | 15 °C | > 60 % | > 40 % | 0° | OFF | OFF | OFF | OFF | Sin calefacción (< 15 activa, no <=) |
| Borde humedad = 60 % | < 30 °C | 60 % | > 40 % | 0° | OFF | ON | OFF | OFF | `RIEGO_ON` (<= 60 activa) |
| Borde luz = 40 % | < 30 °C | > 60 % | 40 % | 0° | OFF | OFF | OFF | ON (violeta) | `LED_ON` (<= 40 activa) |

En el borde de temperatura, 30 °C activa ventilación y apertura de ventana (>= 30), mientras 29 °C las desactiva. En humedad, 60 % activa riego (<= 60), mientras 61 % lo desactiva. En luz, 40 % enciende la tira LED (<= 40), mientras 41 % la apaga.

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Simulación en Tinkercad**: el prototipo se construyó y validó en el simulador Tinkercad; no se implementó hardware físico real.
* **Escalabilidad teórica a n invernaderos**: la arquitectura maestro-esclavo por I2C permite agregar más esclavos (invernaderos) con direcciones I2C distintas, aunque el bus I2C tiene límites prácticos de cantidad de dispositivos y longitud de cable.
* **Sin control PID**: el control es por umbrales simples de activación/desactivación (on/off), sin algoritmo PID ni control proporcional.
* **Lectura directa sin filtrado**: los sensores se leen directamente por ADC sin filtro de ruido ni calibración punto-a-punto.
* **Dependencia del teclado para visualización**: el maestro solo muestra los datos del invernadero cuando el usuario presiona `1` o `2` en el teclado 4×4; no hay monitoreo continuo automático en pantalla.
* **Valores de escalado empíricos**: la humedad se mapea a 0–117 y la luz a 0–152 en lugar de 0–100, valores derivados empíricamente del simulador.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Umbral temperatura alta | >= 30 | °C | Activar servomotor ventanas (180°) y ventilador |
| Umbral temperatura normal | < 30 | °C | Devolver servomotor a 0° y apagar ventilador |
| Umbral temperatura baja (calefacción) | < 15 | °C | Encender lámpara de calefacción (pin 4) |
| Umbral humedad baja (riego) | <= 60 | % | Activar motor de riego (pin 8) |
| Umbral humedad adecuada | > 60 | % | Desactivar riego |
| Umbral luz baja (iluminación) | <= 40 | % | Encender tira LED NeoPixels violeta |
| Umbral luz adecuada | > 40 | % | Apagar tira LED |
| Ciclo de control esclavo | Continuo | — | Lectura de sensores y actualización de actuadores en cada loop |
| Retardo pantalla maestro | 600 | ms | Tiempo de visualización por variable en LCD |
| Sensor temperatura | TMP36 | — | Pin analógico A0 |
| Sensor humedad | Humedad del suelo | — | Pin analógico A1 |
| Sensor luz | Fotorresistencia | — | Pin analógico A2 |
| Pin servomotor ventanas | D13 | — | Esclavo; 0° cerrado / 180° abierto |
| Pin ventilador | D12 | — | Esclavo; HIGH = encendido |
| Pin riego | D8 | — | Esclavo; HIGH = activo |
| Pin calefacción | D4 | — | Esclavo; HIGH = encendido |
| Tira LED NeoPixels | D11 | — | Esclavo; 8 píxeles, color violeta |
| I2C SDA | A4 | — | Bus de datos maestro-esclavos |
| I2C SCL | A5 | — | Bus de reloj maestro-esclavos |
| Dirección esclavo 1 | 8 | — | Dirección I2C del invernadero 1 |
| Dirección esclavo 2 | 7 | — | Dirección I2C del invernadero 2 |
| Pantalla LCD | 16×2 | — | Maestro; pines 12,11,5,4,3,2 |
| Teclado | 4×4 | — | Maestro; filas 13,10,9,8 / columnas 7,6,5,4 |
| Puerto serie | 9600 | bps | Velocidad de comunicación UART para depuración |
