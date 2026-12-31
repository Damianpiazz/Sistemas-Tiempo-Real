# Medidor de CO2 en Ambientes Cerrados

## 1. Especificacion del Sistema

El Medidor de CO2 en Ambientes Cerrados es un sistema embebido de monitoreo de calidad del aire implementado sobre microcontrolador Arduino Nano (ATmega328P). El dispositivo mide de forma continua la concentración de dióxido de carbono mediante un sensor NDIR MH-Z19B de Winsen, muestra el valor en partes por millón (ppm) en una pantalla OLED SH1106, y activa alertas visuales y sonoras cuando el nivel supera el umbral prudente de 800 ppm. Incluye un LED RGB de ánodo común para indicar el estado del medidor (verde: seguro, rojo: riesgo, azul: calibración), un buzzer pasivo para alarma sonora y un pulsador para entrada en modo de calibración de cero.

El firmware realiza una medición cada 10 segundos, actualiza la pantalla cada segundo (segundos o minutos), ejecuta un calentamiento inicial de 1 minuto, y realiza autocalibración de cero cada 30 minutos cuando se detecta el pulsador de calibración.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Medir la concentración de CO2 mediante el sensor NDIR MH-Z19B y mostrar el valor en ppm en la pantalla OLED SH1106. |
| RF2 | Comparar el valor medido contra el umbral límite prudente de 800 ppm. |
| RF3 | Si la concentración es menor a 800 ppm, indicar estado seguro encendiendo el LED verde. |
| RF4 | Si la concentración es igual o superior a 800 ppm, indicar estado de riesgo encendiendo el LED rojo y activando el buzzer pasivo como alarma sonora. |
| RF5 | Permitir el modo de calibración de cero mediante pulsador (D11, INPUT_PULLUP), asignando el valor de 400 ppm a la medición actual. |
| RF6 | Actualizar la pantalla con la medición de CO2 cada 10 segundos y mostrar el contador de segundos o minutos transcurridos. |
| RF7 | Realizar calibración de cero cada 30 minutos (dos calibraciones consecutivas) y mostrar mediciones post-calibración durante 10 segundos cada una. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Sensor NDIR MH-Z19B de Winsen para medición de CO2; Arduino Nano (ATmega328P Old Bootloader) como procesador. |
| RNF2 | Pantalla OLED SH1106 monocromática de 128 × 64 píxeles, bajo consumo, interfaz I2C (A4 SDA, A5 SCL, dirección 0x27). |
| RNF3 | Comunicación UART del sensor por pines D3 (RX) y D4 (TX) del Arduino Nano. |
| RNF4 | LED RGB de ánodo común en D8 (R), D9 (G), D10 (B) con resistencias de 330 Ω; indicador visual de estado (verde seguro, rojo riesgo, azul calibración). |
| RNF5 | Buzzer pasivo en D12 para alarma sonora cuando CO2 ≥ 800 ppm. |
| RNF6 | Pulsador de calibración en D11 (INPUT_PULLUP); al presionar, el sistema entra en modo calibración de cero (dura aproximadamente 30 minutos). |
| RNF7 | Declarar explícitamente que el umbral prudente es 800 ppm y que el CO2 en aire libre es de aproximadamente 400 ppm. |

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
        MHZ["Sensor MH-Z19B<br/>(NDIR CO2)<br/>5V, GND, Rx D3, Tx D4<br/>UART"]
        BTN["Pulsador<br/>(Calibracion cero)<br/>D11 INPUT_PULLUP"]
        PWR["Alimentacion 5V / GND<br/>(USB Arduino Nano)"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Nano)"]
        direction TB
        UART["UART D3/D4<br/>comunicacion MH-Z19B"]
        I2C["I2C A4/A5<br/>pantalla SH1106<br/>direccion 0x27"]
        LOGICA["Logica de medicion<br/>umbral 800 ppm<br/>muestra cada 10 s<br/>calibracion cada 30 min"]
        TEMP["Temporizacion<br/>calentamiento 60 s<br/>contador segundos/minutos<br/>retardo 1 s entre muestras"]
    end

    UART --> LOGICA
    I2C --> LOGICA
    LOGICA <--> TEMP

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        OLED["Pantalla OLED SH1106<br/>(128 x 64 px)<br/>muestra CO2 en ppm<br/>estado y temporizador"]
        BUZ["Buzzer Pasivo<br/>(D12 salida)<br/>alarma sonora si CO2 >= 800 ppm"]
        LED["LED RGB Anodo Comun<br/>(D8 R / D9 G / D10 B)<br/>+ resistencias 330 Ω<br/>VERDE: seguro<br/>ROJO: riesgo<br/>AZUL: calibracion"]
    end

    %% Conexiones Entradas -> MCU
    MHZ -->|"UART D3/D4"| MCU
    BTN -->|"D11 digital"| MCU
    PWR --> MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"I2C A4/A5"| OLED
    MCU -->|"Pin D12"| BUZ
    MCU -->|"D8, D9, D10"| LED

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable.

### Esquema de conexiones (Arduino Nano)

```mermaid
flowchart LR
    subgraph NANO ["Arduino Nano"]
        D3["D3 - RX (MH-Z19B)"]
        D4["D4 - TX (MH-Z19B)"]
        A4["A4 - SDA (OLED SH1106)"]
        A5["A5 - SCL (OLED SH1106)"]
        D8["D8 - LED RGB Rojo"]
        D9["D9 - LED RGB Verde"]
        D10["D10 - LED RGB Azul"]
        D11["D11 - Pulsador calibracion (INPUT_PULLUP)"]
        D12["D12 - Buzzer pasivo"]
        PWR["5V / GND - alimentacion"]
    end

    MHZ["Sensor MH-Z19B<br/>(5V, GND, Rx, Tx)"]
    OLED["Pantalla OLED SH1106<br/>(GND, VDD, SCK, SDA)"]
    BUZ["Buzzer Pasivo"]
    LED["LED RGB Anodo Comun<br/>(+ resistencias 330 Ω)"]
    BTN["Pulsador"]

    D3 <--> MHZ
    D4 <--> MHZ
    A4 <--> OLED
    A5 <--> OLED
    D8 --> LED
    D9 --> LED
    D10 --> LED
    D11 --> BTN
    D12 --> BUZ
    PWR -.-> MHZ
    PWR -.-> OLED
    PWR -.-> LED
    PWR -.-> BUZ
```

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| Sensor MH-Z19B | Sensor NDIR de CO2; alimentación 5V y GND; comunicación UART por Rx (D3) y Tx (D4) |
| Pulsador | Entrada de calibración de cero; pin D11 configurado como INPUT_PULLUP |
| Alimentación 5V / GND | Suministrada por USB del Arduino Nano hacia sensor, pantalla, LED y buzzer |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino Nano)

| Sub-bloque | Detalle |
|------------|---------|
| UART D3/D4 | Comunicación serial con el sensor MH-Z19B para lectura de concentración de CO2 (getPPM) |
| I2C A4/A5 | Bus I2C hacia la pantalla OLED SH1106 (dirección 0x27) para visualización de datos |
| Logica de medicion | Lectura cada 10 s, comparación contra umbral de 800 ppm, control de LED y buzzer, calibración cada 30 min |
| Temporizacion | Calentamiento inicial de 60 s; contador de segundos/minutos en pantalla; retardo de 1 s entre muestras |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Funcion y comportamiento |
|--------|-----|--------------------------|
| Pantalla OLED SH1106 | **A4 (SDA), A5 (SCL)** | Muestra `co2: XXX ppm`, contador de segundos/minutos, mensajes `Calentando`, `Espere 1 minuto`, `PRIMERA CALIBRACION`, `SEGUNDA CALIBRACION` |
| Buzzer pasivo | **D12** | Alarma sonora activada cuando CO2 ≥ 800 ppm |
| LED RGB (Rojo) | **D8** + 330 Ω | Encendido en estado de riesgo (CO2 ≥ 800 ppm) |
| LED RGB (Verde) | **D9** + 330 Ω | Encendido en estado seguro (CO2 < 800 ppm) |
| LED RGB (Azul) | **D10** + 330 Ω | Encendido durante el modo de calibración de cero |

### 2.1.4 Notas al pie

1. **Polaridad del LED RGB:** es de ánodo común; el terminal más largo se conecta a 5V y los pines D8, D9, D10 controlan los colores a través de resistencias de 330 Ω.
2. **Umbral de riesgo:** 800 ppm. Si se supera, se recomienda abrir puertas y ventanas o evacuar el ambiente.
3. **Calibración de cero:** asigna 400 ppm al valor actual; debe realizarse en exterior o ambiente muy ventilado. Dura aproximadamente 30 minutos.
4. **Autocalibración del sensor:** el MH-Z19B tiene autocalibración cada 24 horas; el firmware la desactiva (`setAutoCalibration(false)`) y usa calibración manual por pulsador.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor MH-Z19B | D3 (RX), D4 (TX), 5V, GND | Lectura de concentración CO2 por UART (`mhz19.getPPM()`) |
| Pantalla OLED SH1106 | A4 (SDA), A5 (SCL), I2C dir. 0x27 | Visualización de ppm, segundos/minutos, mensajes de estado (`LiquidCrystal_I2C`) |
| Buzzer pasivo | D12 (Salida) | Alarma sonora cuando CO2 ≥ 800 ppm |
| LED RGB Rojo | D8 (+ 330 Ω) | Indicador visual de estado de riesgo |
| LED RGB Verde | D9 (+ 330 Ω) | Indicador visual de estado seguro |
| LED RGB Azul | D10 (+ 330 Ω) | Indicador visual durante calibración de cero |
| Pulsador calibración | D11 (INPUT_PULLUP) | Activa modo calibración de cero al presionar (entrada a GND) |
| Arduino Nano (ATmega328P) | CPU / UART / I2C | Procesamiento, comparación contra umbral 800 ppm, control de actuadores y pantalla |

### 2.3 Diagrama de Estado (Maquina de Control)

```mermaid
stateDiagram-v2
    [*] --> INICIO

    INICIO --> CALIENTANDO : setup, calentamiento 60 s

    CALIENTANDO --> MEDIR : tras 60 s, sensor listo

    MEDIR --> COMPARAR : lectura MH-Z19B (cada 10 s)

    COMPARAR --> SEGURO : CO2 < 800 ppm
    COMPARAR --> RIESGO : CO2 >= 800 ppm

    SEGURO --> LED_VERDE : pantalla muestra ppm normal
    RIESGO --> LED_ROJO_BUZZER : pantalla muestra ppm + RIESGO

    LED_VERDE --> ESPERAR : retardo 1 s
    LED_ROJO_BUZZER --> ESPERAR : retardo 1 s

    ESPERAR --> MEDIR : siguiente ciclo de lectura

    MEDIR --> CALIBRACION : pulsador D11 presionado
    CALIBRACION --> LED_AZUL : modo calibracion cero (30 min)
    LED_AZUL --> MEDIR : tras calibracion, reanudar medicion

    note right of RIESGO: Umbral prudente 800 ppm.<br/>Abrir puertas/ventanas o evacuar.
    note right of CALIBRACION: Asigna 400 ppm al valor actual.<br/>Realizar en exterior o ambiente ventilado.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Medicion de CO2 en Ambientes Cerrados

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6, p_7, p_8, p_9\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0, 0, 0, 0, 0, 0)$, ubicando el unico token inicial en $p_0$ (`Medidor de CO2`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas:

| Marcado | Plaza Activa | Estado del Sistema | LED RGB | Buzzer (D12) | Pantalla OLED |
|---------|--------------|--------------------|---------|--------------|---------------|
| $M_0$ | $p_0$ | `Medidor de CO2` (inicial) | — | — | — |
| $M_1$ | $p_1$ | `Procesador` | — | — | — |
| $M_2$ | $p_2$ | `Concentracion de CO2 medida` | — | — | `co2: XXX ppm` |
| $M_3$ | $p_3$ | `Concentracion de CO2 optima (800 ppm)` | — | — | umbral referencia |
| $M_4$ | $p_4$ | `Comparacion de ambos valores de CO2` | — | — | — |
| $M_5$ | $p_5$ | `No aplica` (CO2 >= 800 ppm) | Rojo | ON | `co2: XXX ppm` + RIESGO |
| $M_6$ | $p_6$ | `Aplica` (CO2 < 800 ppm) | Verde | OFF | `co2: XXX ppm` |
| $M_7$ | $p_7$ | `Buzzer` | Rojo | ON | — |
| $M_8$ | $p_8$ | `Led Rojo` | Rojo | — | — |
| $M_9$ | $p_9$ | `Led Verde` | Verde | — | — |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_0\}$ | $\{p_1\}$ | Entrada de los valores de CO2 al procesador |
| $t_1$ | $\{p_1\}$ | $\{p_2\}$ | Calculo de la concentracion de CO2 en el aire a partir de la medicion del sensor |
| $t_2$ | $\{p_1\}$ | $\{p_3\}$ | Establecimiento del valor limite de concentracion de CO2 (800 ppm) |
| $t_3$ | $\{p_2; p_3\}$ | $\{p_4\}$ | Comparacion del valor medido contra el valor limite |
| $t_4$ | $\{p_4\}$ | $\{p_5\}$ | CO2 >= 800 ppm (no aplica, estado de riesgo) |
| $t_5$ | $\{p_4\}$ | $\{p_6\}$ | CO2 < 800 ppm (aplica, estado seguro) |
| $t_6$ | $\{p_5\}$ | $\{p_7; p_8\}$ | Activacion de alarma: buzzer (p7) y LED rojo (p8) |
| $t_7$ | $\{p_6\}$ | $\{p_9\}$ | Activacion de indicador seguro: LED verde (p9) |
| $t_8$ | $\{p_7; p_8\}$ | $\{p_0\}$ | Retorno al estado inicial tras accionar alarma (realimentacion) |
| $t_9$ | $\{p_9\}$ | $\{p_0\}$ | Retorno al estado inicial tras indicar estado seguro (realimentacion) |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($p_0$ marcada). Se dispara $t_0$ llevando el token a $p_1` (procesador). Desde $p_1$, $t_1$ calcula la concentracion de CO2 medida ($p_2$) y $t_2$ establece el valor limite de 800 ppm ($p_3$). Ambos valores llegan a $p_4$ mediante $t_3$ para ser comparados.

Desde $p_4$ se genera una bifurcación:
* Si el valor medido es menor al limite (CO2 < 800 ppm), $t_5$ dirige a $p_6$ (aplica), que habilita $t_7$ hacia $p_9$ (LED verde), y luego $t_9$ retorna a $p_0` para realimentar el sistema.
* Si el valor medido es igual o superior al limite (CO2 ≥ 800 ppm), $t_4$ dirige a $p_5` (no aplica), que habilita $t_6$ hacia $p_7$ (buzzer) y $p_8` (LED rojo); ambos convergen en $t_8` que retorna a $p_0`, donde se acciona la alarma y se realimenta el sistema.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transicion $t_j \in T$ consume exactamente un token de su unica (o unicas) plaza/s de entrada y produce exactamente un token en su/s plaza/s de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{9} \mu(p_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion (o tokens sincronizados en ramas de alarma), nunca pueden coexistir estados contradictorios (seguro y riesgo simultaneos).
* **Ciclo de control**: el modelo retorna siempre a $p_0` tras atender la medicion y la alarma, por lo que el ciclo de medicion no se bloquea y se repite continuamente.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware inicializa la pantalla OLED (`display.begin()`), borra la pantalla, enciende la retroiluminación (`backlight()`), espera 1 segundo, inicializa el sensor MH-Z19B en los pines RX=3 y TX=4 (`mhz19.begin(3, 4)`), desactiva la autocalibracion automática del sensor (`setAutoCalibration(false)`), muestra el mensaje `Calentando` y `Espere 1 minuto` en la pantalla, espera 60 segundos, y borra la pantalla para iniciar las mediciones.

El nucleo de decision del programa se implementa en `loop()`, invocado reiteradamente. La estructura de `loop()` materializa el orden exacto: incrementa un contador `cnt`; si `cnt` es múltiplo de 60 (cada minuto), muestra en pantalla los minutos transcurridos y el valor de CO2 en ppm (`mhz19.getPPM()`); de lo contrario, muestra los segundos transcurridos con un retardo de 1 segundo. Cuando `cnt` supera los 1800 segundos (30 minutos), ejecuta la rutina de calibración de cero: muestra `PRIMERA CALIBRACION`, llama a `mhz19.calibrateZero()`, espera 60 segundos, muestra `SEGUNDA CALIBRACION`, llama a `calibrateZero()` nuevamente, y luego muestra 10 mediciones consecutivas cada 10 segundos antes de reiniciar el contador.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware opera con un intervalo de medicion de 10 segundos (cada 10 ciclos del loop con `delay(1000)`). La pantalla se actualiza cada segundo mostrando segundos transcurridos, y cada minuto muestra minutos y el valor de CO2 en ppm.

El calentamiento inicial dura 60 segundos antes de la primera medición válida. La calibración de cero se activa cada 30 minutos (cuando se presiona el pulsador D11) y dura aproximadamente 30 minutos en ejecutarse (dos calibraciones consecutivas más 10 lecturas de 10 segundos cada una).

El informe no reporta métricas de jitter ni latencia máxima garantizada; la simulación se realizó con el sensor y componentes reales en el entorno Arduino.

### 4.3 Casos de Prueba y Verificacion de Bordes del Sensor

La siguiente tabla define los escenarios de verificacion que recorren los estados de seguro, riesgo y calibración:

| Caso de Prueba | CO2 (ppm) | LED RGB | Buzzer | Pantalla OLED | Estado Esperado |
|----------------|-----------|---------|--------|---------------|-----------------|
| Aire libre / referencia | ~400 | Verde | OFF | `co2: 400 ppm` | Seguro |
| Umbral justo abajo | 799 | Verde | OFF | `co2: 799 ppm` | Seguro |
| Umbral justo arriba | 800 | Rojo | ON | `co2: 800 ppm` | Riesgo (>= 800) |
| Concentracion alta | 1500 | Rojo | ON | `co2: 1500 ppm` | Riesgo |
| Calibracion cero (pulsador) | valor actual | Azul | OFF | `PRIMERA CALIBRACION` / `SEGUNDA CALIBRACION` | Calibrando |
| Post-calibracion | ~400 | Verde | OFF | `co2: 400 ppm` | Medicion normalizada |
| Calentamiento inicial | — | — | OFF | `Calentando` / `Espere 1 minuto` | Inicio del sistema |

En el borde de umbral, 799 ppm se considera seguro (LED verde, buzzer apagado), mientras que 800 ppm activa el estado de riesgo (LED rojo y buzzer encendido).

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Sin conectividad inalambrica**: el sistema no incluye Wi-Fi ni Bluetooth para llevar un registro temporal de los valores; esta es una tarea derivada posible.
* **No automatiza ventilacion**: no se implementa apertura/cierre automatico de ventanas; depende del accionar de la persona a cargo ante la alarma.
* **Dependencia de calibracion manual**: la calibracion de cero requiere colocar el equipo en exterior o ambiente muy ventilado y dura aproximadamente 30 minutos.
* **Pantalla pequeña**: la OLED SH1106 de 128 × 64 px limita la cantidad de informacion simultanea que puede mostrarse.
* **Sensor NDIR sin compensacion de referencia**: el MH-Z19B se lee directamente sin calibracion punto-a-punto contra un analizador de referencia certificado.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Umbral CO2 prudente | 800 | ppm | Limite maximo recomendado; activa alarma si se supera |
| CO2 aire libre referencia | ~400 | ppm | Concentracion tipica en exteriores; valor de calibracion cero |
| Umbral de calibracion cero | 400 | ppm | Valor asignado durante calibracion de cero por pulsador |
| Intervalo de medicion | 10 | s | Frecuencia de toma de muestra del sensor MH-Z19B |
| Intervalo actualizacion pantalla | 1 | s | Visualizacion de segundos o minutos en OLED |
| Calentamiento inicial | 60 | s | Tiempo de espera antes de la primera medicion valida |
| Ciclo autocalibracion (pulsador) | 30 | min | Intervalo entre activaciones de calibracion de cero |
| Duracion calibracion cero | ~30 | min | Tiempo total del modo calibracion (2x calibrateZero + 10 lecturas) |
| Pin RX sensor MH-Z19B | D3 | — | Recepcion UART del sensor |
| Pin TX sensor MH-Z19B | D4 | — | Transmision UART del sensor |
| Pantalla OLED I2C SDA | A4 | — | Datos I2C hacia SH1106 |
| Pantalla OLED I2C SCL | A5 | — | Reloj I2C hacia SH1106 |
| Direccion I2C pantalla | 0x27 | — | Direccion del display LiquidCrystal_I2C |
| Pulsador calibracion | D11 | — | INPUT_PULLUP; activa modo calibracion al presionar |
| Buzzer alarma | D12 | — | Salida digital; suena cuando CO2 >= 800 ppm |
| LED RGB Rojo | D8 (+ 330 Ω) | — | Indicador de estado de riesgo |
| LED RGB Verde | D9 (+ 330 Ω) | — | Indicador de estado seguro |
| LED RGB Azul | D10 (+ 330 Ω) | — | Indicador durante calibracion de cero |
| Puerto serie | 9600 | bps | Velocidad de comunicacion UART para monitoreo/debug |
