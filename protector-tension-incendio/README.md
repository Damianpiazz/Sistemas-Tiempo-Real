# Protector de Tension y Detector de Incendio

## 1. Especificacion del Sistema

El Protector de Tension y Detector de Incendio es un sistema embebido de supervision y proteccion electronica implementado sobre microcontrolador Arduino UNO (ATmega328P). El dispositivo monitoriza de forma continua dos variables fisicas (tension de alimentacion y temperatura) y acciona un rele de corte, dispositivos de senalizacion visual y sonora, y una salida de extincion simulada segun el estado operativo detectado.

El firmware ejecuta una arquitectura de super-loop sin esperas bloqueantes (`delay()`). La planificacion de tareas se basa en el temporizador `millis()` para tareas periodicas y `micros()` para la medicion del tiempo de ejecucion de la rutina critica.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer cada 100 ms la tension simulada por la entrada analogica `A2` y escalar el valor del ADC (0–1023) al rango 0–300 V. |
| RF2 | Leer cada 100 ms la temperatura simulada por la entrada analogica `A1` y escalar el valor del ADC (0–1023) al rango 0–100 °C. |
| RF3 | Si $V < 180$ V o $V > 242$ V, ordenar el corte de carga mediante `D8 = LOW`, encender el LED rojo de forma fija, activar el buzzer continuo a 1000 Hz y apagar el LED verde. |
| RF4 | Rearmar automaticamente solo tras 3000 ms continuos con tension dentro de la banda 185–237 V; fuera de esa banda no acumular tiempo de rearme. |
| RF5 | En estado `NORMAL`, mantener habilitada la carga mientras $V$ permanezca dentro del rango de corte 180–242 V, implementando histéresis entre desconexion y reconexion. |
| RF6 | Ante $T \ge 70$ °C, ingresar en `INCENDIO` con maxima prioridad, bloquear la carga, activar `D10` y alternar el LED rojo y el buzzer cada 300 ms; el estado queda enclavado hasta un `RESET` fisico del Arduino. |
| RF7 | Arrancar siempre en `ESPERA_REARME` solicitando `D8 = LOW` antes de habilitar la carga, con LED rojo fijo y buzzer apagado durante la espera. |
| RF8 | Reportar cada 1000 ms por interfaz UART a 115200 baudios: tiempo actual, $V$, $T$, estado, estado de la carga, intervalos entre muestras y duracion de control; registrar ademas las transiciones de estado como eventos. |
| RF9 | Visualizar en una pantalla LCD 16×2 I2C los valores de tension y temperatura junto con un mensaje descriptivo del estado actual y cuenta regresiva de rearme. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Diseñar un muestreo nominal de 100 ms y evaluar el cumplimiento temporal mediante las metricas `dt_ult`, `dt_max` y `control`, sin declarar una latencia maxima garantizada que no haya sido verificada experimentalmente. |
| RNF2 | Otorgar prioridad absoluta a `INCENDIO` por sobre `SUBTENSION` y `SOBRETENSION`, incluso si la falla termica aparece mientras ya existe un corte por tension. |
| RNF3 | Declarar explicitamente que los potenciometros no sustituyen sensores reales de red ni de incendio, y que las ordenes al rele no constituyen una proteccion electronica homologada. |
| RNF4 | Actualizar la interfaz LCD cada 500 ms o ante cambios de estado, sin emplear esperas bloqueantes ni intervenir en las decisiones de proteccion. |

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
        POT_V["Potenciómetro de tensión<br/>(simula 0–300 V)"]
        POT_T["Potenciómetro de temperatura<br/>(simula 0–100 °C)"]
        LM35["Sensor LM35 (opcional)<br/>10 mV/°C — no incluido<br/>en la simulación"]:::dashed
        PWR["Alimentación 5 V / GND<br/>(desde la placa Arduino Uno)"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Uno)"]
        direction TB
        ADC["ADC de 10 bits<br/>(0–1023)"]
        LOGICA["Lógica de tiempo real<br/>muestreo cada 100 ms<br/>5 estados:<br/>ESPERA_REARME,<br/>NORMAL, SUBTENSIÓN,<br/>SOBRETENSIÓN,<br/>INCENDIO (enclavado)"]
        TEMP["Temporización millis()<br/>lectura 100 ms<br/>parpadeo 300 ms<br/>reporte 1000 ms"]
        REGLAS["Rearme: 185–237 V<br/>estables por 3 s<br/>Corte: <180 V y >242 V<br/>T ≥ 70 °C → incendio"]

        ADC --> LOGICA
        LOGICA <--> TEMP
        TEMP --- REGLAS
    end

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        RELE["Módulo relé NPN<br/>(5 V, control por D8)<br/>HIGH = carga habilitada<br/>LOW = corte de carga"]
        LED_AZUL["LED azul — extinción<br/>(con R = 220 Ω)<br/><span style='color:red'>Activa por incendio (pin 10 = HIGH)</span>"]:::alert
        BUZZER["Buzzer piezoeléctrico<br/>tone() 1000 Hz<br/>Continuo: falla de tensión<br/>Intermitente (300 ms): incendio"]
        LED_VERDE["LED verde — normal<br/>(con R = 220 Ω)<br/>Encendido solo en NORMAL"]
        LED_ROJO["LED rojo — falla<br/>(con R = 220 Ω)<br/>Fijo: ESPERA_REARME y falla de tensión<br/>Parpadea (300 ms): incendio"]
        UART["Monitor serie<br/>UART 115200 baudios<br/>Reporte cada 1 s + eventos"]
        LCD["Pantalla LCD 16×2<br/>I2C<br/>muestra V, T y estado<br/>Interfaz para el usuario"]
    end

    %% Carga externa
    CARGA["Carga protegida (5 V)<br/>COM → NO → R 220 Ω<br/>+ LED amarillo → GND"]:::dashed

    %% Conexiones Entradas -> MCU
    POT_V -->|"A2 analógico"| MCU
    POT_T -->|"A1 analógico"| MCU
    LM35 -.->|"A0 analógico"| MCU
    PWR --> MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin 8"| RELE
    RELE -.-> CARGA
    MCU -->|"Pin 10"| LED_AZUL
    MCU -->|"Pin 9"| BUZZER
    MCU -->|"Pin 6"| LED_VERDE
    MCU -->|"Pin 7"| LED_ROJO
    MCU -->|"TX/RX"| UART
    MCU -->|"A4/A5 I2C"| LCD

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes según su función dentro del sistema y abstrae los detalles físicos de cada cable. Las líneas punteadas distinguen el sensor LM35 opcional (no incluido en la simulación de Wokwi) y la rama externa de la carga gobernada por los contactos del relé.

### Circuito en Wokwi

![Circuito del protector de tensión y detector de incendio simulado en Wokwi](Circuito%20en%20Wokwi.png)

*Circuito completo en Wokwi: Arduino UNO, potenciómetros de tensión (A2) y temperatura (A1), relé con la carga amarilla, LEDs de señalización, buzzer y LCD 16×2 I2C mostrando tensión, temperatura y estado.*

### 2.1.1 Bloque izquierdo: Entradas y alimentación

| Componente | Detalle |
|------------|---------|
| Potenciómetro de tensión | Emula 0 a 300 V; ingresa por el pin analógico **A2** |
| Potenciómetro de temperatura | Emula 0 a 100 °C; ingresa por el pin analógico **A1** |
| Sensor LM35 (opcional, línea punteada) | 10 mV/°C; pin **A0**; no incluido en la simulación de Wokwi |
| Alimentación 5 V / GND | Suministrada desde la placa Arduino UNO hacia potenciómetros y módulo relé |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| ADC de 10 bits | Digitaliza las entradas analógicas de A1 y A2 (0–1023). Resolución aproximada: 0,293 V por paso y 0,098 °C por paso |
| Lógica de tiempo real (máquina de 5 estados) | Muestreo periódico cada 100 ms. Evalúa los estados `ESPERA_REARME`, `NORMAL`, `SUBTENSION`, `SOBRETENSION` e `INCENDIO` (enclavado hasta reset físico) |
| Temporización no bloqueante (`millis()`) | Lectura 100 ms · parpadeo de alarma de incendio 300 ms · reporte serie 1000 ms · actualización de pantalla 500 ms o ante cambio de estado |
| Umbrales y criterios de control | Corte por subtensión: **< 180 V**; corte por sobretensión: **> 242 V**; rearme con histéresis: **185–237 V estables durante 3000 ms**; corte térmico: **T ≥ 70 °C → INCENDIO** |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Función y comportamiento |
|--------|-----|--------------------------|
| Módulo relé NPN | **D8** | 5 V; **HIGH** habilita la carga, **LOW** ejecuta el corte ante falla de tensión o incendio |
| Carga protegida 5 V (opcional, línea punteada) | — | Rama física por contactos del relé: COM → NO → R 220 Ω + LED amarillo → GND; no requiere pin GPIO exclusivo |
| LED azul — extinción simulada | **D10** | R 220 Ω; se activa (HIGH) únicamente en estado `INCENDIO` |
| Buzzer piezoeléctrico | **D9** | `tone()` a 1000 Hz; continuo ante falla de tensión; intermitente (300 ms) en incendio |
| LED verde — normal | **D6** | R 220 Ω; encendido solo en estado `NORMAL` |
| LED rojo — falla | **D7** | R 220 Ω; encendido fijo en `ESPERA_REARME` y fallas de tensión; parpadea (300 ms) en `INCENDIO` |
| Monitor serie | TX/RX | UART 115200 baudios; reportes periódicos cada 1 s y eventos instantáneos ante cada transición de estado |
| Pantalla LCD 16×2 I2C | **A4/A5** (SDA/SCL) | Dirección 0x27; muestra tensión, temperatura y estado; no interviene en la lógica de protección |

### 2.1.4 Notas al pie

1. **Polaridad del relé en simulación:** `HIGH` = carga habilitada; `LOW` = corte ante falla de tensión o incendio.
2. **Línea punteada:** representa el sensor LM35 opcional/externo, no modelado en Wokwi. La carga demostrativa de baja tensión sí está incluida en el circuito simulado, conectada a los contactos del relé; no acredita protección de red domiciliaria.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Potenciometro de tension | `A2` (Analogico) | Lectura ADC (0–1023) y conversion lineal a 0–300 V |
| Potenciometro de temperatura | `A1` (Analogico) | Lectura ADC (0–1023) y conversion lineal a 0–100 °C |
| Sensor LM35 (opcional) | `A0` (Analogico) | Lectura ADC y conversion LM35 (10 mV/°C) |
| Arduino UNO (ATmega328P) | CPU / Reloj | Ejecucion de super-loop y temporizacion no bloqueante con `millis()` y `micros()` |
| Modulo rele NPN + carga de 5 V | `D8` (COM / NO) | Maquina de 5 estados, comando HIGH/LOW y logica de rearme con histéresis |
| Buzzer piezoelectrico | `D9` (Digital/PWM) | Generacion de alarma continua o intermitente (`tone()`/`noTone()`) |
| LED verde | `D6` (+ 220 Ω) | Senalizacion exclusiva de estado `NORMAL` |
| LED rojo | `D7` (+ 220 Ω) | Senalizacion fija en espera/falla de tension e intermitente (300 ms) en incendio |
| LED azul (extincion simulada) | `D10` (+ 220 Ω) | Activacion fija exclusiva durante el estado `INCENDIO` |
| Pantalla LCD 16×2 I2C (0x27) | `A4` (SDA), `A5` (SCL) | Gestion mediante `LiquidCrystal_I2C`; refresco de mediciones y cuenta regresiva cada 500 ms o cambio de estado |
| Interfaz serie USB/UART | `TX` / `RX` (115200 bps) | Emision de eventos por transicion y reporte periodico cada 1000 ms |

### 2.3 Diagrama de Estado (Maquina de 5 Estados)

```mermaid
stateDiagram-v2
    [*] --> ESPERA_REARME

    ESPERA_REARME --> NORMAL : t0 (3s estable 185-237V)
    ESPERA_REARME --> SUBTENSION : t1 (V < 180V)
    ESPERA_REARME --> SOBRETENSION : t2 (V > 242V)
    ESPERA_REARME --> INCENDIO : t9 (T >= 70°C)

    NORMAL --> SUBTENSION : t3 (V < 180V)
    NORMAL --> SOBRETENSION : t4 (V > 242V)
    NORMAL --> INCENDIO : t10 (T >= 70°C)

    SUBTENSION --> ESPERA_REARME : t5 (V in 180-242V)
    SUBTENSION --> SOBRETENSION : t7 (V > 242V)
    SUBTENSION --> INCENDIO : t11 (T >= 70°C)

    SOBRETENSION --> ESPERA_REARME : t6 (V in 180-242V)
    SOBRETENSION --> SUBTENSION : t8 (V < 180V)
    SOBRETENSION --> INCENDIO : t12 (T >= 70°C)

    INCENDIO --> ESPERA_REARME : t13 (RESET fisico)
    INCENDIO --> INCENDIO : (enclavado)

    note right of INCENDIO: Prioridad absoluta.<br/>Solo RESET fisico sale de este estado.
```

## 3. Modelo Formal mediante Red de Petri del Disyuntor Inteligente

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas, compuesta por 5 plazas y 14 transiciones.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9, t_{10}, t_{11}, t_{12}, t_{13}\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0)$, ubicando el unico token inicial en $p_0$ (`ESPERA_REARME`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas y mensajes en la pantalla LCD:

| Marcado | Plaza Activa | Estado del Sistema | Rele (D8) y Carga | LEDs, Buzzer y Mensaje LCD |
|---------|--------------|--------------------|-------------------|----------------------------|
| $M_0$ | $p_0$ | `ESPERA_REARME` (inicial) | `D8 = LOW` / Carga OFF | LED rojo fijo; verde y azul OFF; buzzer OFF. LCD: `CONECTA EN XXs` |
| $M_1$ | $p_1$ | `NORMAL` | `D8 = HIGH` / Carga ON | LED verde fijo; rojo y azul OFF; buzzer OFF. LCD: `ENERGIA NORMAL` |
| $M_2$ | $p_2$ | `SUBTENSION` | `D8 = LOW` / Carga OFF | LED rojo fijo; verde y azul OFF; buzzer continuo (1000 Hz). LCD: `TENSION MUY BAJA` |
| $M_3$ | $p_3$ | `SOBRETENSION` | `D8 = LOW` / Carga OFF | LED rojo fijo; verde y azul OFF; buzzer continuo (1000 Hz). LCD: `TENSION MUY ALTA` |
| $M_4$ | $p_4$ | `INCENDIO` (enclavado) | `D8 = LOW` / Carga OFF | LED azul fijo; LED rojo y buzzer alternando cada 300 ms. LCD: `TEMP MUY ALTA / REVISAR Y RESET` |

### 3.2 Funciones de Entrada, Salida y Guardas de las 14 Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_0\}$ | $\{p_1\}$ | $T < 70$ °C y $V \in [185, 237]$ V durante 3000 ms continuos |
| $t_1$ | $\{p_0\}$ | $\{p_2\}$ | $T < 70$ °C y $V < 180$ V |
| $t_2$ | $\{p_0\}$ | $\{p_3\}$ | $T < 70$ °C y $V > 242$ V |
| $t_3$ | $\{p_1\}$ | $\{p_2\}$ | $T < 70$ °C y $V < 180$ V |
| $t_4$ | $\{p_1\}$ | $\{p_3\}$ | $T < 70$ °C y $V > 242$ V |
| $t_5$ | $\{p_2\}$ | $\{p_0\}$ | $T < 70$ °C y $V \in [180, 242]$ V; reinicia evaluacion de rearme |
| $t_6$ | $\{p_3\}$ | $\{p_0\}$ | $T < 70$ °C y $V \in [180, 242]$ V; reinicia evaluacion de rearme |
| $t_7$ | $\{p_2\}$ | $\{p_3\}$ | $T < 70$ °C y $V > 242$ V (salto directo de subtension a sobretension) |
| $t_8$ | $\{p_3\}$ | $\{p_2\}$ | $T < 70$ °C y $V < 180$ V (salto directo de sobretension a subtension) |
| $t_9$ | $\{p_0\}$ | $\{p_4\}$ | $T \ge 70$ °C (maxima prioridad) |
| $t_{10}$ | $\{p_1\}$ | $\{p_4\}$ | $T \ge 70$ °C (maxima prioridad) |
| $t_{11}$ | $\{p_2\}$ | $\{p_4\}$ | $T \ge 70$ °C (maxima prioridad) |
| $t_{12}$ | $\{p_3\}$ | $\{p_4\}$ | $T \ge 70$ °C (maxima prioridad) |
| $t_{13}$ | $\{p_4\}$ | $\{p_0\}$ | `RESET` fisico del Arduino; retorna a `ESPERA_REARME` (nunca directo a `NORMAL`) |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($p_0$ marcada). Si $T < 70$ °C y la tension permanece dentro de 185–237 V durante 3000 ms continuos, se dispara $t_0$ llevando el token a $p_1$ (`NORMAL`). En $p_1$, el sistema tolera variaciones dentro de 180–242 V gracias a la histéresis. Si la tension cae por debajo de 180 V o supera los 242 V, $t_3$ o $t_4$ transfieren el token a $p_2$ o $p_3$, cortando la carga. Cuando la tension retorna al rango 180–242 V, $t_5$ o $t_6$ devuelven el token a $p_0$, exigiendo nuevamente la banda estrecha de 185–237 V por 3000 ms antes de reconectar. Si en cualquiera de las plazas $p_0, p_1, p_2$ o $p_3$ se alcanza $T \ge 70$ °C, las transiciones prioritarias $t_9$–$t_{12}$ conducen a $p_4$ (`INCENDIO`), donde el sistema permanece enclavado hasta que un `RESET` fisico dispara $t_{13}$ hacia $p_0$.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transición $t_j \in T$ consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{4} \mu(p_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Alcance y propiedades**: la permanencia indefinida en $p_4$ sin intervencion fisica no constituye un error logico (`deadlock` indeseado), sino el enclavamiento de seguridad buscado por diseno.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware fuerza la salida del rele a estado de corte (`digitalWrite(PIN_RELE, LOW)`) antes de configurar el pin como salida, enciende el LED rojo de espera (`PIN_LED_FALLA`), apaga el LED verde y la salida de extincion, silencia el buzzer, inicializa el bus I2C a 100 kHz (`Wire.setClock(100000UL)`) mostrando el estado inicial en el LCD y abre el puerto serie a 115200 baudios.

El nucleo de decision del programa se implementa en `evaluarEstado()` y `aplicarSalidas()`, invocadas cada 100 ms dentro de `loop()`. La estructura de `evaluarEstado()` materializa el orden de prioridades exacto: primero verifica el enclavamiento y la temperatura critica, luego los limites de subtension y sobretension, posteriormente la permanencia en `NORMAL` por histéresis, y finalmente la acumulacion no bloqueante de los 3000 ms en la banda de rearme.

### 4.2 Metricas Temporales y Evidencias en Simulacion

Para observar el comportamiento temporal real, el firmware instrumenta tres metricas reportadas cada 1000 ms por interfaz UART a 115200 baudios:

* **`dt_ult`** (en ms): intervalo transcurrido entre las dos ultimas activaciones de la tarea de muestreo.
* **`dt_max`** (en ms): maximo intervalo registrado desde el arranque, utilizado como indicador de *jitter*.
* **`control`** (en µs): duracion de la rutina critica (lectura de sensores, `evaluarEstado()` y `aplicarSalidas()`), medida con `micros()`.

La metrica `control` excluye intencionalmente las escrituras por puerto serie y por bus I2C. Una linea de reporte serie tiene alrededor de 100 caracteres mientras que el buffer de transmision de Arduino es de 64 bytes, por lo que las impresiones por UART y las escrituras en el LCD pueden introducir bloqueos breves de algunos milisegundos en el `loop()`. Estos retardos quedan reflejados en `dt_max`.

En regimen de operacion se observan valores de `dt_ult` entre 100 ms y 101 ms, tiempos de `control` entre 320 µs y 340 µs (444 µs en el primer ciclo), y un pico inicial de `dt_max = 1138 ms` atribuible a la etapa de arranque e inicializacion del LCD. El registro de eventos evidencia las transiciones con marca temporal exacta, como `EVENTO t=3100ms | ESPERA_REARME -> NORMAL` y `EVENTO t=19244ms | NORMAL -> INCENDIO`.

### 4.3 Casos de Prueba y Verificacion de Bordes del ADC

La siguiente tabla define los escenarios de verificacion que recorren todos los estados, la histéresis, el enclavamiento, el reinicio fisico y los valores frontera exactos del conversor analogico-digital de 10 bits:

| Caso de Prueba ($V$, $T$) | `D8` / Carga | LED Verde | LED Rojo | Pin `D10` | Buzzer | Estado Esperado |
|---------------------------|--------------|-----------|----------|-----------|--------|-----------------|
| Arranque: 220 V, 25 °C (0–3 s) | LOW / OFF | OFF | ON fijo | LOW | OFF | `ESPERA_REARME` |
| 220 V, 25 °C tras 3 s estables | HIGH / ON | ON | OFF | LOW | OFF | `NORMAL` |
| 150 V, 25 °C | LOW / OFF | OFF | ON fijo | LOW | 1000 Hz continuo | `SUBTENSION` |
| 260 V, 25 °C | LOW / OFF | OFF | ON fijo | LOW | 1000 Hz continuo | `SOBRETENSION` |
| 150 → 220 V, 25 °C, antes de 3 s | LOW / OFF | OFF | ON fijo | LOW | OFF | `ESPERA_REARME` |
| 150 → 220 V, 25 °C, tras 3 s | HIGH / ON | ON | OFF | LOW | OFF | `NORMAL` |
| Tras falla: 182 V sostenidos | LOW / OFF | OFF | ON fijo | LOW | OFF | `ESPERA_REARME` (sin conteo) |
| En `NORMAL`: 182 V, 25 °C | HIGH / ON | ON | OFF | LOW | OFF | `NORMAL` (histéresis) |
| Borde ADC $V = 613$ (≈ 179,8 V) | LOW / OFF | OFF | ON fijo | LOW | 1000 Hz continuo | `SUBTENSION` |
| Borde ADC $V = 826$ (≈ 242,2 V) | LOW / OFF | OFF | ON fijo | LOW | 1000 Hz continuo | `SOBRETENSION` |
| Borde ADC $T = 716$ (≈ 69,99 °C) en `NORMAL` | HIGH / ON | ON | OFF | LOW | OFF | `NORMAL` |
| Borde ADC $T = 717$ (≈ 70,09 °C) | LOW / OFF | OFF | Intermitente | HIGH | Intermitente | `INCENDIO` |
| Tras incendio: $T$ baja a 25 °C | LOW / OFF | OFF | Intermitente | HIGH | Intermitente | `INCENDIO` (enclavado) |
| `RESET` fisico con 220 V y 25 °C | LOW / OFF | OFF | ON fijo | LOW | OFF | `ESPERA_REARME` → `NORMAL` (3 s) |

En el borde inferior de tension, un valor de ADC = 614 equivale a ≈ 180,06 V y mantiene la operacion normal, mientras que ADC = 613 (≈ 179,8 V) dispara el corte por subtension. De manera analoga, ADC = 716 en el canal termico (≈ 69,99 °C) no activa la alarma, en tanto ADC = 717 (≈ 70,09 °C) desencadena el estado critico enclavado.

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Sensado simulado sin calculo de valor eficaz (RMS)**: los potenciometros en `A1` y `A2` emulan niveles de tension continua escalados linealmente; no existe acondicionamiento de corriente alterna de 220 V, aislamiento galvanico ni muestreo de onda senoidal para calcular tension eficaz.
* **Carga demostrativa de baja tension**: el rele gobierna unicamente un LED amarillo alimentado a 5 V con resistencia de 220 Ω, sin conexion a red de 220 V ni validacion de capacidad de corte ante cargas inductivas o corrientes reales.
* **Polaridad dependiente del modulo simulado**: la logica de disparo (`HIGH` para habilitar, `LOW` para cortar) responde al modulo rele NPN observado, por lo que en hardware fisico de otro fabricante debe verificarse la polaridad activa y el estado seguro durante el arranque.
* **Salida de extincion simulada**: el LED azul en `D10` representa conceptualmente la senal hacia un sistema de extincion, sin constituir un dispositivo contra incendios ni un sensor real de humo o llama.
* **Requisitos de tiempo real duro**: en una aplicacion real de proteccion electronica y edilicia, la respuesta critica deberia tratarse bajo un enfoque de tiempo real duro con analisis formal de planificacion, cotas estrictas de latencia extremo a extremo y estudio de utilizacion de CPU.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Periodo de muestreo | 100 | ms | Lectura ADC, evaluacion de estado, actualizacion de salidas |
| Semiperiodo de alarma de incendio | 300 | ms | Alternancia de LED rojo y buzzer en estado `INCENDIO` |
| Periodo de actualizacion LCD | 500 | ms | Refresco de mediciones y mensajes de estado |
| Periodo de reporte serie (UART) | 1000 | ms | Telemetria periodica (`V`, `T`, estado, carga y metricas temporales) |
| Tiempo de estabilidad para rearme | 3000 | ms | Ventana temporal requerida dentro de 185–237 V para habilitar la carga |
| Umbral de subtension | $V < 180$ | V | Corte inmediato de carga y transicion a `SUBTENSION` |
| Umbral de sobretension | $V > 242$ | V | Corte inmediato de carga y transicion a `SOBRETENSION` |
| Bandas de histéresis | 180–185 y 237–242 | V | Evitan la oscilacion del rele tras un corte por falla de tension |
| Umbral critico de incendio | $T \ge 70$ | °C | Transicion prioritaria y enclavada a `INCENDIO` con salida de extincion simulada |
| Baud rate UART | 115200 | bps | Velocidad de comunicacion serie para telemetria y eventos |
| Direccion I2C LCD | 0x27 | — | Direccion del dispositivo LCD 16×2 en bus I2C |
