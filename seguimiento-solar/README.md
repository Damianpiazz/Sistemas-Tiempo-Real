# Sistema de Seguimiento Solar 2X

## 1. Especificacion del Sistema

El Sistema de Seguimiento Solar 2X es un sistema embebido de tiempo real para el seguimiento solar asequible implementado sobre microcontrolador Arduino Uno (ATmega328P). El dispositivo monitoriza la irradiación lumínica mediante cuatro sensores LDR ubicados en los extremos del módulo fotovoltaico, procesa las señales para determinar la posición del sol, y acciona dos servomotores que orientan el panel en dos ejes (horizontal e inclinación vertical) para mantener la superficie perpendicular a los rayos solares. Incluye un modo manual de operación para rutinas de limpieza o emergencias climáticas, y una pantalla LCD 16×2 que muestra el modo actual y las posiciones de los servos.

El firmware ejecuta un ciclo de lectura de sensores y toma de decisiones cada 50 ms en modo automático. En modo manual, un potenciómetro controla directamente el eje seleccionado mediante un switch.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer cuatro sensores LDR (Arriba Derecha A0, Arriba Izquierda A1, Abajo Derecha A2, Abajo Izquierda A3) mediante el conversor A/D del Arduino. |
| RF2 | En modo automático, calcular promedios de irradiación (arriba/abajo e izquierda/derecha) y mover los servomotores en el sentido que iguale la captación lumínica en los cuatro sensores. |
| RF3 | Incrementar o decrementar la posición de cada servo en pasos de 1° por ciclo, limitado entre 0° y 180°. |
| RF4 | Alternar entre modo manual y modo automático mediante un switch selector de modo (pin D12). |
| RF5 | En modo manual, seleccionar el eje a controlar mediante un switch selector de eje (pin D11) y mover el servo correspondiente según el valor del potenciómetro manual (pin A4), mapeado de 0–1023 a 0–180°. |
| RF6 | Mostrar en la pantalla LCD 16×2 el modo de operación actual (Manual/Automatico) y los valores de posición de los servos vertical y horizontal. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Sistema embebido de tiempo real orientado a una opción asequible frente a seguidores solares comerciales de alto costo. |
| RNF2 | Seguimiento en dos ejes: el horizontal como eje principal y el de inclinación como secundario, accionados por servomotores TD-8120MG. |
| RNF3 | Los sensores LDR se emplean como parte de un divisor resistivo con resistencias de 200 Ω 1/2 W; la tensión de salida es proporcional a la intensidad de luz capturada. |
| RNF4 | Posible expansión en cadena de seguidores individuales para interrelacionar seguidores de cada arreglo fotovoltaico en un sistema ciberfísico. |
| RNF5 | La pantalla LCD 16×2 es interfaz de usuario para visualización de modo y posiciones; no interviene en la lógica de control del seguimiento. |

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
        LDR1["LDR Arriba Derecha<br/>(pin A0 analogico)"]
        LDR2["LDR Arriba Izquierda<br/>(pin A1 analogico)"]
        LDR3["LDR Abajo Derecha<br/>(pin A2 analogico)"]
        LDR4["LDR Abajo Izquierda<br/>(pin A3 analogico)"]
        SWM["Switch Modo<br/>(pin D12 digital)"]
        SWE["Switch Eje<br/>(pin D11 digital)"]
        POT["Potenciometro Manual<br/>(pin A4 analogico)<br/>250 kΩ lineal"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Uno)"]
        direction TB
        ADC["Conversor A/D<br/>lectura de 4 LDR y potenciometro"]
        LOGICA["Logica de seguimiento<br/>modo manual / automatico<br/>promedios arriba-abajo, izquierda-derecha<br/>limites 0-180°"]
        TEMP["Temporizacion<br/>ciclo automatico 50 ms<br/>retardo cambio de modo 50 ms"]
    end

    ADC --> LOGICA
    LOGICA <--> TEMP

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        SV["Servo Eje Vertical<br/>(pin ~D5 PWM)<br/>TD-8120MG, 0-180°"]
        SH["Servo Eje Horizontal<br/>(pin ~D6 PWM)<br/>TD-8120MG, 0-180°"]
        LCD["Display LCD 16x2<br/>(pines D13, D10, D3, D4, D2, D7)<br/>modo y posiciones de servos"]
    end

    %% Conexiones Entradas -> MCU
    LDR1 -->|"A0 analogico"| MCU
    LDR2 -->|"A1 analogico"| MCU
    LDR3 -->|"A2 analogico"| MCU
    LDR4 -->|"A3 analogico"| MCU
    SWM -->|"D12 digital"| MCU
    SWE -->|"D11 digital"| MCU
    POT -->|"A4 analogico"| MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin ~D5 (PWM)"| SV
    MCU -->|"Pin ~D6 (PWM)"| SH
    MCU -->|"D13, D10, D3, D4, D2, D7"| LCD

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable.

### Esquema de conexiones (Tinkercad / Arduino UNO)

```mermaid
flowchart LR
    subgraph ARDUINO [Arduino UNO]
        A0["Pin A0 - LDR Arriba Derecha"]
        A1["Pin A1 - LDR Arriba Izquierda"]
        A2["Pin A2 - LDR Abajo Derecha"]
        A3["Pin A3 - LDR Abajo Izquierda"]
        A4["Pin A4 - Potenciometro Manual"]
        D11["Pin D11 - Switch Eje"]
        D12["Pin D12 - Switch Modo"]
        D5["Pin ~D5 - Servo Vertical"]
        D6["Pin ~D6 - Servo Horizontal"]
        LCD["Pines D13, D10, D3, D4, D2, D7 - LCD 16x2"]
    end

    SV["Servomotor Vertical TD-8120MG"]
    SH["Servomotor Horizontal TD-8120MG"]
    LCD16["LCD 16x2 Seguidor.Solar2X"]

    A5 --> SV
    A6 --> SH
    LCD --> LCD16
```

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| 4 Sensores LDR | Divisor resistivo con resistencias 200 Ω 1/2 W; tensión de salida proporcional a la intensidad de luz; pines A0, A1, A2, A3 |
| Switch Modo | Selector entre modo manual y automático; pin D12 |
| Switch Eje | Selector entre eje horizontal y vertical en modo manual; pin D11 |
| Potenciometro Manual | 250 kΩ lineal; control directo de posición en modo manual; pin A4 |
| Alimentacion | Fuente dedicada para servomotores (TD-8120MG soporta carga de 20 kg) |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| Conversor A/D | Lectura de 4 sensores LDR y potenciometro manual; conversion de señal analogica a digital |
| Logica de seguimiento | Modo automatico: calcula promedios arriba/abajo e izquierda/derecha, mueve servos en pasos de 1° hacia mayor irradiacion; Modo manual: lee potenciometro y mueve el eje seleccionado |
| Temporizacion | Ciclo automatico cada 50 ms; retardo de 50 ms ante cambio de modo o de eje |
| Limites de servo | 0° (bajo) y 180° (alto); los servos no exceden estos rangos |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Funcion y comportamiento |
|--------|-----|--------------------------|
| Servomotor Eje Vertical | **~D5 (PWM)** | Mueve el panel arriba-abajo; 0° a 180°; modelo TD-8120MG |
| Servomotor Eje Horizontal | **~D6 (PWM)** | Mueve el panel derecha-izquierda; 0° a 180°; modelo TD-8120MG |
| Pantalla LCD 16×2 | **D13, D10, D3, D4, D2, D7** | Muestra `Modo: Automatico/Manual` y posiciones `Vertical: X`, `Horizontal: X` |

### 2.1.4 Notas al pie

1. **Modelo de servomotor:** TD-8120MG, capaz de soportar una carga de 20 kg, suficiente para desplazar un módulo fotovoltaico. Debe alimentarse con una fuente dedicada.
2. **Divisor resistivo LDR:** la señal de salida de voltaje es proporcional a la intensidad de luz; crece con mayor luz y se debilita en sombra. Fórmula de Thévenin: $V_{out} = \frac{V \cdot R}{R + R_{LDR}}$.
3. **Limites de movimiento:** los servos están acotados entre 0° y 180°; el firmware evita exceder estos límites en ambos ejes.
4. **Pantalla LCD:** inicializada con `LiquidCrystal lcd(13, 10, 3, 4, 2, 7)`; muestra el modo actual y solo imprime valores de sensores cuando cambia la posición de alguno de los motores.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| LDR Arriba Derecha | `A0` (Analogico) | Lectura ADC de irradiación en cuadrante superior derecho |
| LDR Arriba Izquierda | `A1` (Analogico) | Lectura ADC de irradiación en cuadrante superior izquierdo |
| LDR Abajo Derecha | `A2` (Analogico) | Lectura ADC de irradiación en cuadrante inferior derecho |
| LDR Abajo Izquierda | `A3` (Analogico) | Lectura ADC de irradiación en cuadrante inferior izquierdo |
| Switch Modo | `D12` (Digital) | Alternancia entre modo manual (0) y automatico (1) |
| Switch Eje | `D11` (Digital) | Seleccion de eje horizontal (0) o vertical (1) en modo manual |
| Potenciometro Manual | `A4` (Analogico) | Lectura ADC mapeada de 0–1023 a 0–180° para control manual |
| Servomotor Vertical | `~D5` (PWM) | Movimiento arriba-abajo del panel; posicion 0-180° |
| Servomotor Horizontal | `~D6` (PWM) | Movimiento derecha-izquierda del panel; posicion 0-180° |
| Pantalla LCD 16×2 | `D13, D10, D3, D4, D2, D7` | Muestra modo actual y posiciones de servos vertical y horizontal |

### 2.3 Diagrama de Estado (Maquina de Control)

```mermaid
stateDiagram-v2
    [*] --> INICIO

    INICIO --> EVALUAR_MODO : configuracion e inicializacion de puertos

    EVALUAR_MODO --> MODO_MANUAL : switch Modo = manual
    EVALUAR_MODO --> MODO_AUTOMATICO : switch Modo = automatico

    MODO_MANUAL --> LEER_EJE : leer switch Eje
    LEER_EJE --> CONTROL_HORIZONTAL : eje = horizontal
    LEER_EJE --> CONTROL_VERTICAL : eje = vertical
    CONTROL_HORIZONTAL --> LEER_POT : potenciometro A4 -> servo horizontal
    CONTROL_VERTICAL --> LEER_POT : potenciometro A4 -> servo vertical

    MODO_AUTOMATICO --> LEER_SENSORES : leer 4 sensores LDR
    LEER_SENSORES --> CALCULAR_PROMEDIOS : promedio arriba, abajo, izquierda, derecha
    CALCULAR_PROMEDIOS --> AJUSTAR_VERTICAL : arriba != abajo
    CALCULAR_PROMEDIOS --> AJUSTAR_HORIZONTAL : izquierda != derecha
    AJUSTAR_VERTICAL --> VERIFICAR_LIMITES : servo vertical +1 o -1
    AJUSTAR_HORIZONTAL --> VERIFICAR_LIMITES : servo horizontal +1 o -1
    VERIFICAR_LIMITES --> MODO_AUTOMATICO : ciclo cada 50 ms

    MODO_MANUAL --> EVALUAR_MODO : cambio de switch Modo
    MODO_AUTOMATICO --> EVALUAR_MODO : cambio de switch Modo

    note right of MODO_AUTOMATICO: Seguimiento automatico del sol.<br/>Servos se mueven hacia mayor irradiacion.
    note right of MODO_MANUAL: Control manual por potenciometro.<br/>Eje seleccionado por switch.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Seguimiento Solar 2X

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6, p_7, p_8, p_9, p_{10}, p_{11}, p_{12}, p_{13}, p_{14}, p_{15}, p_{16}, p_{17}, p_{18}\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9, t_{10}, t_{11}, t_{12}, t_{13}, t_{14}, t_{15}, t_{16}, t_{17}, t_{18}, t_{19}, t_{20}, t_{21}, t_{22}\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)$, ubicando el unico token inicial en $p_0$ (`SENSOR_LDR`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas:

| Marcado | Plaza Activa | Estado del Sistema | Servo Vertical (D5) | Servo Horizontal (D6) | LCD |
|---------|--------------|--------------------|---------------------|-----------------------|-----|
| $M_0$ | $p_0$ | `SENSOR_LDR` (inicial) | — | — | — |
| $M_1$ | $p_1$ | `DETECCION_DE_LUZ` | — | — | — |
| $M_2$ | $p_2$ | `MICROCONTROLADOR` | — | — | — |
| $M_3$ | $p_3$ | `LDR_MIDEN_IGUAL_VALOR` | Mantener posicion | Mantener posicion | `Panel en reposo` |
| $M_4$ | $p_4$ | `PANEL_EN_REPOSO` | 0° / actual | 0° / actual | `Panel en reposo` |
| $M_5$ | $p_5$ | `LDR_MIDEN_DISTINTO_VALOR` | — | — | — |
| $M_6$ | $p_6$ | `MOV_EJE_HORIZONTAL` | — | — | — |
| $M_7$ | $p_7$ | `SERVOMOTOR_1_POS` | — | +1° | — |
| $M_8$ | $p_8$ | `MOV_MAYOR_0` | — | +1° | — |
| $M_9$ | $p_9$ | `FIN_MOV_HORIZONTAL` | — | Actualizado | — |
| $M_{10}$ | $p_{10}$ | `SERVOMOTOR_1_NEG` | — | -1° | — |
| $M_{11}$ | $p_{11}$ | `MOV_MENOR_180` | — | -1° | — |
| $M_{12}$ | $p_{12}$ | `MOV_EJE_VERTICAL` | — | — | — |
| $M_{13}$ | $p_{13}$ | `SERVOMOTOR_2_POS` | +1° | — | — |
| $M_{14}$ | $p_{14}$ | `MOV_IZQUIERDA` | +1° | — | — |
| $M_{15}$ | $p_{15}$ | `FIN_MOV_VERTICAL` | Actualizado | — | — |
| $M_{16}$ | $p_{16}$ | `SERVOMOTOR_2_NEG` | -1° | — | — |
| $M_{17}$ | $p_{17}$ | `MOV_DERECHA` | -1° | — | — |
| $M_{18}$ | $p_{18}$ | `PANEL_A_LA_ESPERA` | Mantener | Mantener | `Espera` |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_0\}$ | $\{p_1\}$ | Sensor LDR detecta luz |
| $t_1$ | $\{p_1\}$ | $\{p_2\}$ | Iniciar microcontrolador |
| $t_2$ | $\{p_2\}$ | $\{p_3\}$ | Los 4 LDR miden igual valor (panel ya orientado) |
| $t_3$ | $\{p_3\}$ | $\{p_4\}$ | Panel en reposo; servos mantienen posicion |
| $t_4$ | $\{p_4\}$ | $\{p_0\}$ | Volver a deteccion de luz (ciclo continuo) |
| $t_5$ | $\{p_2\}$ | $\{p_5\}$ | Los 4 LDR miden distinto valor (desalineacion detectada) |
| $t_6$ | $\{p_5\}$ | $\{p_6\}$ | Mover eje horizontal |
| $t_7$ | $\{p_6\}$ | $\{p_7\}$ | Activar servomotor horizontal en sentido positivo (+) |
| $t_8$ | $\{p_7\}$ | $\{p_8\}$ | Movimiento > 0° (limite inferior no excedido) |
| $t_9$ | $\{p_8\}$ | $\{p_9\}$ | Fin del movimiento horizontal |
| $t_{10}$ | $\{p_6\}$ | $\{p_{10}\}$ | Activar servomotor horizontal en sentido negativo (-) |
| $t_{11}$ | $\{p_{10}\}$ | $\{p_{11}\}$ | Movimiento < 180° (limite superior no excedido) |
| $t_{12}$ | $\{p_{11}\}$ | $\{p_9\}$ | Fin del movimiento horizontal |
| $t_{13}$ | $\{p_5\}$ | $\{p_{12}\}$ | Mover eje vertical |
| $t_{14}$ | $\{p_{12}\}$ | $\{p_{13}\}$ | Activar servomotor vertical en sentido positivo (+) |
| $t_{15}$ | $\{p_{13}\}$ | $\{p_{14}\}$ | Movimiento izquierda (vertical +) |
| $t_{16}$ | $\{p_{14}\}$ | $\{p_{15}\}$ | Fin del movimiento vertical |
| $t_{17}$ | $\{p_{12}\}$ | $\{p_{16}\}$ | Activar servomotor vertical en sentido negativo (-) |
| $t_{18}$ | $\{p_{16}\}$ | $\{p_{17}\}$ | Movimiento derecha (vertical -) |
| $t_{19}$ | $\{p_{17}\}$ | $\{p_{15}\}$ | Fin del movimiento vertical |
| $t_{20}$ | $\{p_9\}$ | $\{p_{18}\}$ | Fin movimiento horizontal -> panel a la espera |
| $t_{21}$ | $\{p_{15}\}$ | $\{p_{18}\}$ | Fin movimiento vertical -> panel a la espera |
| $t_{22}$ | $\{p_{18}\}$ | $\{p_0\}$ | Panel a la espera -> volver a deteccion de luz |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($p_0$ marcada). Se dispara $t_0$ llevando el token a $p_1$ (detección de luz), luego $t_1$ a $p_2$ (microcontrolador activo). Desde $p_2$, el sistema evalúa los valores de los 4 LDR:

* Si los 4 LDR miden igual valor, $t_2$ lleva a $p_3$ y $t_3$ a $p_4$ (panel en reposo, servos mantienen posición), retornando a $p_0$ mediante $t_4$.
* Si los LDR miden distinto valor, $t_5$ lleva a $p_5$. Desde ahí, $t_6$ activa el movimiento del eje horizontal ($p_6$): $t_7$ mueve el servomotor horizontal en sentido positivo ($p_7$) si el movimiento es > 0° ($t_8$, $p_8$), o $t_{10}$ mueve en sentido negativo ($p_{10}$) si el movimiento es < 180° ($t_{11}$, $p_{11}$). Ambas ramas llegan a $p_9$ (fin del movimiento horizontal) mediante $t_9$ o $t_{12}$.
* Paralelamente desde $p_5$, $t_{13}$ activa el movimiento del eje vertical ($p_{12}$): $t_{14}$ mueve el servomotor vertical en sentido positivo ($p_{13}$, movimiento izquierda), o $t_{17}$ en sentido negativo ($p_{16}$, movimiento derecha). Ambas ramas llegan a $p_{15}$ (fin del movimiento vertical) mediante $t_{16}$ o $t_{19}$.

Desde $p_9$ o $p_{15}$, $t_{20}$ o $t_{21}$ llevan el token a $p_{18}$ (panel a la espera), y $t_{22}$ retorna a $p_0$ para iniciar un nuevo ciclo de detección.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transicion $t_j \in T$ consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{18} \mu(p_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Ciclo de control**: el modelo retorna siempre a $p_0$ tras atender el seguimiento, por lo que el ciclo de control no se bloquea y se repite continuamente para mantener el panel orientado hacia el sol.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware configura los pines 12 (switch Modo) y 11 (switch Eje) como entradas, y el pin A4 (potenciometro) como entrada. Inicia la comunicacion serie a 9600 bps, adjunta el servomotor vertical al pin 5 y el servomotor horizontal al pin 6, inicializa ambas posiciones en 0°, configura la pantalla LCD 16×2 con `LiquidCrystal lcd(13, 10, 3, 4, 2, 7)`, imprime el mensaje inicial `Seguidor.Solar2X` y muestra el modo actual.

El nucleo de decision del programa se implementa en `loop()`, invocado ciclicamente. La estructura de `loop()` materializa el orden exacto: lee el switch Modo (D12); si cambio, alterna entre modo manual y automatico e imprime el modo en el LCD. En modo manual, lee el switch Eje (D11); si cambio, alterna entre eje horizontal y vertical; lee el potenciometro (A4) y mapea el valor de 0–1023 a 0–180° para mover el servo seleccionado. En modo automatico, lee los 4 sensores LDR (A0–A3), calcula los promedios arriba/abajo e izquierda/derecha, y ajusta cada servo en pasos de 1° hacia la mayor irradiacion, respetando los limites 0° y 180°. Finalmente aplica un retardo de 50 ms entre ciclos automaticos.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware opera con un ciclo de control de 50 ms en modo automatico. Cada ciclo realiza: lectura de 4 LDR, calculo de 4 promedios, comparacion de umbrales, actualizacion de servos y refresco condicional del LCD (solo cuando cambia la posicion de algun motor).

El retardo de 50 ms entre ciclos permite una respuesta fluida al movimiento del sol sin saturar el conversor A/D ni los servomotores. El cambio de modo o de eje incluye un antirrebote de 50 ms.

La simulacion se realizo en Tinkercad (enlace disponible en el informe) y la red de Petri se simulo en un video explicativo (enlace en el informe).

### 4.3 Casos de Prueba y Verificacion de Bordes del ADC

La siguiente tabla define los escenarios de verificacion que recorren los estados de modo automatico, modo manual y limites de servos:

| Caso de Prueba | Modo | Eje | LDRs / Potenciometro | Servo Vertical | Servo Horizontal | Estado Esperado |
|----------------|------|-----|----------------------|----------------|------------------|-----------------|
| Panel ya orientado | Automatico | — | 4 LDR iguales | Mantener | Mantener | `PANEL_EN_REPOSO` |
| Mas luz arriba | Automatico | — | PromArriba > PromAbajo | +1° | Mantener | `MOV_EJE_VERTICAL` / `SERVOMOTOR_2_POS` |
| Mas luz abajo | Automatico | — | PromAbajo > PromArriba | -1° | Mantener | `MOV_EJE_VERTICAL` / `SERVOMOTOR_2_NEG` |
| Mas luz izquierda | Automatico | — | PromIzq > PromDer | Mantener | +1° | `MOV_EJE_HORIZONTAL` / `SERVOMOTOR_1_POS` |
| Mas luz derecha | Automatico | — | PromDer > PromIzq | Mantener | -1° | `MOV_EJE_HORIZONTAL` / `SERVOMOTOR_1_NEG` |
| LDRs equilibrados | Automatico | — | Todos iguales | Mantener | Mantener | `PANEL_EN_REPOSO` |
| Borde servo vertical = 180 | Automatico | — | Arriba > Abajo, servo en 180 | 180 (sin exceder) | — | Limite superior respetado |
| Borde servo vertical = 0 | Automatico | — | Abajo > Arriba, servo en 0 | 0 (sin exceder) | — | Limite inferior respetado |
| Borde servo horizontal = 180 | Automatico | — | Izquierda > Derecha, servo en 180 | — | 180 (sin exceder) | Limite superior respetado |
| Borde servo horizontal = 0 | Automatico | — | Derecha > Izquierda, servo en 0 | — | 0 (sin exceder) | Limite inferior respetado |
| Modo manual, eje horizontal | Manual | Horizontal | Potenciometro A4 = 512 | — | ~90° | Control directo por potenciometro |
| Modo manual, eje vertical | Manual | Vertical | Potenciometro A4 = 1023 | 180° | — | Control directo por potenciometro |
| Cambio de modo | — | — | Switch D12 accionado | Mantener | Mantener | Alternancia Manual/Automatico |

En los bordes de servo, un valor de 180° no se incrementa mas y 0° no se decrementa mas, respetando `servoVerticalLimiteAlto`/`servoHorizontalLimiteAlto` (180) y `servoVerticalLimiteBajo`/`servoHorizontalLimiteBajo` (0).

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Sistema teorico de tiempo real**: el proyecto es un planteo teorico que deberá adaptarse a cada planta fotovoltaica en concreto; no es un sistema comercial de montaje directo.
* **Sin estructura portante**: el analisis de costos no contempla las estructuras portantes del panel.
* **Control por umbrales simples**: el seguimiento usa comparacion de promedios y pasos de 1°, sin algoritmo PID ni control proporcional avanzado.
* **Lectura directa sin filtrado**: los LDR se leen directamente por ADC sin filtro de ruido ni compensacion de variaciones bruscas de luminosidad.
* **Modo manual requiere intervencion humana**: el ajuste manual (limpieza o emergencia climatica) depende de un operador que accione los switches y el potenciometro.
* **Expansión en cadena futura**: la comunicacion entre múltiples seguidores para un sistema ciberfísico es una tarea derivada, no implementada en este prototipo.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Límite alto servo | 180 | ° | Posicion maxima de servos vertical y horizontal |
| Límite bajo servo | 0 | ° | Posicion minima de servos vertical y horizontal |
| Incremento automatico | 1 | ° | Paso de movimiento por ciclo en modo automatico |
| Ciclo de control automatico | 50 | ms | Retardo entre lecturas y ajustes en modo automatico |
| Retardo cambio de modo | 50 | ms | Antirrebote al alternar manual/automatico |
| Retardo cambio de eje | 50 | ms | Antirrebote al alternar eje horizontal/vertical |
| Sensor LDR Arriba Derecha | A0 | — | Entrada analogica del sensor LDR |
| Sensor LDR Arriba Izquierda | A1 | — | Entrada analogica del sensor LDR |
| Sensor LDR Abajo Derecha | A2 | — | Entrada analogica del sensor LDR |
| Sensor LDR Abajo Izquierda | A3 | — | Entrada analogica del sensor LDR |
| Switch Modo | D12 | — | Selector Manual / Automatico |
| Switch Eje | D11 | — | Selector Horizontal / Vertical en manual |
| Potenciometro Manual | A4 | — | Control directo de posicion en modo manual |
| Servomotor Vertical | ~D5 | PWM | Movimiento arriba-abajo del panel |
| Servomotor Horizontal | ~D6 | PWM | Movimiento derecha-izquierda del panel |
| Pantalla LCD | 16×2 | — | Pines D13, D10, D3, D4, D2, D7 |
| Puerto serie | 9600 | bps | Velocidad de comunicacion UART para monitoreo |
| Servomotores | TD-8120MG | — | 20 kg de carga, 0-180° |
| Resistores LDR | 200 | Ω | Divisor resistivo 1/2 W |
| Resistores adicionales | 2 | kΩ | Resistores de soporte del circuito |
| Potenciometro manual | 250 | kΩ | Lineal, control manual de posicion |
| Switches | 2 | — | Simple inversor (Modo y Eje) |
