# Sistema de Ahorro Energetico en Extraccion de Agua

## 1. Especificacion del Sistema

El Sistema de Ahorro Energetico en Extraccion de Agua es un sistema embebido de control implementado sobre microcontrolador Arduino Uno (ATmega328P) que combina un molino de viento y una bomba centrífuga para la extracción de agua de un pozo hacia un reservorio (tanque). El sistema monitorea en todo momento el nivel del tanque y el funcionamiento del molino, accionando la bomba centrífuga únicamente cuando sea estrictamente necesario: cuando el nivel del tanque sea crítico o vacío y el molino no pueda reponer el agua consumido. Incluye además un mecanismo de bloqueo/desbloqueo del molino mediante servomotor, detección de falla de suministro eléctrico de red con baliza luminosa de advertencia, y visualización en pantalla LCD 16×2.

El firmware ejecuta un ciclo de medición y toma de decisiones que lee los dos sensores ultrasónicos HC-SR04 (nivel del tanque y émbolo del vástago del molino), calcula el volumen extraído y el consumo, y decide sobre el estado de la bomba, el bloqueo del molino y la baliza.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Medir continuamente el nivel de agua del tanque mediante sensor HC-SR04 ubicado en la parte superior del reservorio. |
| RF2 | Medir el funcionamiento del molino de viento mediante sensor HC-SR04 que detecta el movimiento del émbolo del vástago y calcula el caudal extraído por unidad de tiempo. |
| RF3 | Detectar falla de suministro eléctrico de red mediante relé BAW (bobina 220 VCA) en paralelo con la bomba y activar la baliza luminosa de advertencia. |
| RF4 | Bloquear el molino de viento cuando el tanque alcance el nivel lleno (>= 180 cm) para evitar rebosamiento. |
| RF5 | Desbloquear el molino cuando el tanque no esté lleno, permitiendo su funcionamiento normal. |
| RF6 | Activar la bomba centrífuga cuando el tanque esté por debajo del nivel vacío (< 30 cm) hasta superar dicho nivel. |
| RF7 | Activar la bomba centrífuga en nivel crítico (entre 30 y 100 cm) solo si el consumo supera el volumen histórico aportado por el molino; desactivarla cuando cese el consumo. |
| RF8 | Desactivar la bomba centrífuga cuando el nivel del tanque supere el nivel crítico (> 100 cm). |
| RF9 | Visualizar en pantalla LCD 16×2 el volumen extraído, los litros en el tanque y el estado del sistema. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Microcontrolador Arduino Uno R3 (ATmega328P) como unidad de control central. |
| RNF2 | Dos sensores ultrasónicos HC-SR04: uno para nivel del tanque (pin 4) y uno para émbolo del vástago del molino (pin 7). |
| RNF3 | Relé de estado sólido Fotek SSR-60DA para accionamiento de bomba y baliza (control 3–32 VCC, salida 24–380 VCA, corriente máxima 60 A). |
| RNF4 | Relé BAW RA4P05-M7 con bobina de 220 VCA para detección de falla de suministro eléctrico (entrada pin 2). |
| RNF5 | Servomotor en pin 9 para bloqueo y desbloqueo mecánico del molino mediante polea y cable de acero. |
| RNF6 | Pantalla LCD 16×2 HD44780 para visualización de estado del sistema. |
| RNF7 | Alimentación de la electrónica de control posible mediante panel solar monocristalino 2 W (9 V); la bomba centrófuga requiere energía de red (220 VCA). |
| RNF8 | Umbrales de nivel del tanque: lleno 180 cm, crítico 100 cm, vacío 30 cm (altura de agua en cm medida desde el sensor en parte superior). |
| RNF9 | Recorrido del vástago del molino: 290 cm; volumen de referencia: 30 litros por recorrido completo. |
| RNF10 | Ciclo de decisión basado en pasadas de loop (1800 pasadas) para actualizar el volumen histórico de referencia del molino. |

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
        HC_T["Sensor HC-SR04<br/>(Nivel del tanque)<br/>pin 4 (Trigger/Echo)"]
        HC_V["Sensor HC-SR04<br/>(Embolo vástago molino)<br/>pin 7 (Trigger/Echo)"]
        RELE["Relé detección falla<br/>suministro eléctrico<br/>pin 2 (INPUT)<br/>bobina 220 VCA"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Uno)"]
        direction TB
        SENS["Lectura de 2 sensores HC-SR04<br/>cálculo de nivel y volumen"]
        LOGICA["Logica de decisión<br/>niveles: lleno 180 / crítico 100 / vacío 30<br/>bloqueo/desbloqueo molino<br/>activación bomba y baliza"]
        TEMP["Temporización<br/>ciclo de decisión cada loop<br/>histórico cada 1800 pasadas"]
    end

    SENS --> LOGICA
    LOGICA <--> TEMP

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        SERVO["Servomotor<br/>(pin 9)<br/>bloqueo/desbloqueo molino"]
        BOMBA["Bomba Centrífuga<br/>(pin 8)<br/>vía SSR-60DA"]
        BALIZA["Baliza Luminosa<br/>(pin 13)<br/>alerta falla red eléctrica"]
        LCD["Pantalla LCD 16×2<br/>volumen extraído y litros tanque"]
    end

    %% Conexiones Entradas -> MCU
    HC_T -->|"pin 4"| MCU
    HC_V -->|"pin 7"| MCU
    RELE -->|"pin 2"| MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin 9 PWM"| SERVO
    MCU -->|"Pin 8"| BOMBA
    MCU -->|"Pin 13"| BALIZA
    MCU -->|"LCD 16x2"| LCD

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes según su función dentro del sistema y abstrae los detalles físicos de cada cable.

### Esquema de conexiones (Arduino UNO / Tinkercad)

```mermaid
flowchart LR
    subgraph ARDUINO [Arduino UNO]
        P4["Pin 4 - HC-SR04 Nivel Tanque"]
        P7["Pin 7 - HC-SR04 Embolo Molino"]
        P2["Pin 2 - Relé BAW (fallas red)"]
        P8["Pin 8 - Salida Bomba"]
        P9["Pin 9 - Servomotor bloqueo"]
        P13["Pin 13 - Baliza luminosa"]
        LCD["Pines LCD 16x2"]
        PWR["5V / GND - alimentación"]
    end

    HC_T["Sensor HC-SR04 Nivel Tanque"]
    HC_V["Sensor HC-SR04 Embolo Vástago"]
    RELE["Relé BAW 220 VCA<br/>(detección falla red)"]
    SERVO["Servomotor bloqueo molino"]
    SSR["Relé SSR-60DA<br/>(control bomba y baliza)"]
    BOMBA["Bomba Centrífuga<br/>(220 VCA red)"]
    BALIZA["Baliza Roja<br/>(220 VCA)"]
    LCD16["LCD 16x2"]

    P4 <--> HC_T
    P7 <--> HC_V
    P2 --> RELE
    P8 --> SSR
    P9 --> SERVO
    P13 --> SSR
    LCD --> LCD16
    PWR -.-> ARDUINO
    SSR -.-> BOMBA
    SSR -.-> BALIZA
```

### 2.1.1 Bloque izquierdo: Entradas y alimentación

| Componente | Detalle |
|------------|---------|
| Sensor HC-SR04 (Nivel Tanque) | Pin 4 (Trigger/Echo); sensor ubicado en parte superior del reservorio; mide distancia hasta la superficie del agua |
| Sensor HC-SR04 (Embolo Molino) | Pin 7 (Trigger/Echo); detecta movimiento del émbolo del vástago para calcular caudal del molino |
| Relé BAW RA4P05-M7 | Pin 2 (INPUT); bobina 220 VCA en paralelo con la bomba; detecta falla de suministro eléctrico de red |
| Alimentación | 5V / GND para electrónica; posible panel solar 2W (9V) para control; bomba y baliza a 220 VCA red |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| Lectura de sensores HC-SR04 | Dos pines (4 y 7) operados como trigger/echo alternados; conversión de pulso a distancia (`pulseIn * 0.01723`) |
| Lógica de decisión | Evalúa niveles del tanque (lleno >= 180, crítico 100, vacío 30), consumo vs histórico del molino, estado de relé de red |
| Control de actuadores | Pin 9 servomotor (bloqueo/desbloqueo), pin 8 bomba (vía SSR), pin 13 baliza |
| Temporización | Contador de pasadas (1800) para actualizar volumen histórico de referencia del molino |
| Pantalla LCD | Visualización de volumen extraído (litros) y litros en tanque |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Función y comportamiento |
|--------|-----|--------------------------|
| Servomotor | **9** (PWM) | `write(0)` desbloquea molino; `write(90)` bloquea molino (aléttula paralela a rueda) |
| Bomba Centrífuga | **8** (vía SSR-60DA) | Activada cuando tanque vacío o crítico con consumo > histórico molino; desactivada cuando nivel > crítico |
| Baliza Luminosa | **13** (vía SSR-60DA) | Encendida cuando se detecta falla de suministro eléctrico de red |
| Pantalla LCD 16×2 | — | Muestra `Vol. Ext: XXX lts` y `Tanque: XXX lts.` |

### 2.1.4 Notas al pie

1. **Sensor HC-SR04 a un solo pin:** el código usa el mismo pin para trigger y echo alternando `pinMode` entre OUTPUT e INPUT dentro de cada medición.
2. **Niveles del tanque:** el sensor está en la parte superior, por lo que a menor distancia sensada, mayor nivel de agua. `nivelActual = altoTanque - dist` donde `altoTanque = 200 cm`.
3. **Relé de falla de red:** si el sistema activa la bomba y el relé BAW no cambia su entrada, se detecta falta de suministro y se enciende la baliza visible a distancia.
4. **Servomotor de bloqueo:** cuando gira enrolla el cable de acero venciendo el resorte de la aleta (bloqueo); al girar en sentido contrario libera el cable y desbloquea el molino.
5. **Cálculo de caudal:** `volumenPorRecorrido = 30 litros` por recorrido completo de 290 cm del vástago; el volumen acumulado se actualiza según el movimiento del émbolo.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor HC-SR04 Nivel Tanque | Pin 4 (Trigger/Echo) | Medición de distancia a superficie de agua; cálculo de `nivelActual` y `litrosTanque` |
| Sensor HC-SR04 Embolo Molino | Pin 7 (Trigger/Echo) | Medición de posición del émbolo; cálculo de `volumenActual` extraído por el molino |
| Relé BAW RA4P05-M7 | Pin 2 (INPUT) | Detección de falla de suministro eléctrico (220 VCA) para activar baliza |
| Servomotor bloqueo | Pin 9 (PWM) | `write(0)` desbloquea / `write(90)` bloquea molino |
| Bomba Centrífuga | Pin 8 (vía SSR-60DA) | Activación/desactivación según niveles y consumo vs histórico |
| Baliza Luminosa | Pin 13 (vía SSR-60DA) | Alerta visual ante falla de red eléctrica |
| Pantalla LCD 16×2 | I2C / paralelo | Visualización de volumen extraído y litros en tanque |
| Arduino Uno R3 (ATmega328P) | CPU / Digital / PWM | Lectura de sensores, lógica de decisión por niveles, control de actuadores |
| Panel Solar (opcional control) | 9V / 2W | Alimentación de electrónica de control (no de la bomba) |

### 2.3 Diagrama de Estado (Máquina de Control)

```mermaid
stateDiagram-v2
    [*] --> VACIO

    VACIO --> BOMBA_ENCENDIDA : nivel < Nivel Vacío (30 cm)
    BOMBA_ENCENDIDA --> CRITICO : nivel >= Nivel Vacío

    CRITICO --> NORMAL : nivel > Nivel Crítico (100 cm)
    CRITICO --> BOMBA_ENCENDIDA : consumo > histórico molino
    CRITICO --> BOMBA_APAGADA : consumo <= histórico molino

    NORMAL --> LLENO : nivel >= Nivel Lleno (180 cm)
    NORMAL --> CRITICO : nivel < Nivel Crítico

    LLENO --> MOLINO_BLOQUEADO : bloquear molino
    LLENO --> BOMBA_APAGADA : mantener bomba apagada

    MOLINO_BLOQUEADO --> NORMAL : nivel < Nivel Lleno (desbloquear)

    BOMBA_ENCENDIDA --> NORMAL : nivel > Nivel Crítico
    BOMBA_ENCENDIDA --> VACIO : nivel < Nivel Vacío

    FALLA_RED --> BALIZA_ENCENDIDA : relé BAW sin cambio tras activar bomba
    BALIZA_ENCENDIDA --> FALLA_RED : restablecimiento suministro

    note right of CRITICO: Bomba solo si consumo > histórico molino.<br/>Desactivar al cesar consumo.
    note right of LLENO: Molino bloqueado para evitar rebosamiento.<br/>Bomba siempre apagada.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Ahorro Energético en Extracción de Agua

La lógica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7\}$
* **Marcado inicial**: $M_0 = (1, 1, 0, 0, 0, 0, 0)$, ubicando un token inicial en $p_0$ (`Tanque Vacío`) y otro en $p_1$ (`Molino Desbloqueado`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patrón exacto de salidas físicas:

| Marcado | Plaza Activa | Estado del Sistema | Servo (pin 9) | Bomba (pin 8) | Baliza (pin 13) |
|---------|--------------|--------------------|---------------|---------------|-----------------|
| $M_0$ | $p_0$ | `Tanque Vacío` (inicial) | Desbloqueado | ENCENDIDA | — |
| $M_1$ | $p_1$ | `Molino Desbloqueado` (inicial) | Desbloqueado | — | — |
| $M_2$ | $p_2$ | `Molino Bloqueado` | Bloqueado | — | — |
| $M_3$ | $p_3$ | `Tanque Nivel Normal` | Desbloqueado | APAGADA | — |
| $M_4$ | $p_4$ | `Tanque Nivel Crítico` | Desbloqueado | Según consumo | — |
| $M_5$ | $p_5$ | `Bomba Apagada` | — | APAGADA | — |
| $M_6$ | $p_6$ | `Tanque Lleno` | Bloqueado | APAGADA | — |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transición | Entrada $I(t)$ | Salida $O(t)$ | Guarda Lógica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_6\}$ | $\{p_1, p_3\}$ | Nivel < Nivel Tanque Lleno (< 180 cm) |
| $t_1$ | $\{p_3, p_1\}$ | $\{p_2, p_6\}$ | Nivel >= Nivel Tanque Lleno (>= 180 cm) |
| $t_2$ | $\{p_3\}$ | $\{p_4\}$ | Nivel < Nivel Tanque Crítico (< 100 cm) |
| $t_3$ | $\{p_4\}$ | $\{p_3\}$ | Nivel >= Nivel Tanque Crítico (>= 100 cm) |
| $t_4$ | $\{p_4, p_5\}$ | $\{p_0\}$ | Nivel < Nivel Tanque Vacío (< 30 cm) |
| $t_5$ | $\{p_0\}$ | $\{p_4, p_5\}$ | Nivel >= Nivel Tanque Vacío (>= 30 cm) |
| $t_6$ | $\{p_4, p_5\}$ | $\{p_4\}$ | Consumo > Histórico Molino (activar bomba) |
| $t_7$ | $\{p_4\}$ | $\{p_5\}$ | Consumo <= Histórico Molino (desactivar bomba) |

### 3.3 Dinámica de Operación y Análisis de Propiedades

Al energizarse, la red inicia con token en $p_0$ (Tanque Vacío) y $p_1$ (Molino Desbloqueado). El tanque vacío activa la bomba ($t_5$ hacia $p_4$ y $p_5$, luego $t_6$ mantiene la bomba encendida mientras consumo > histórico). Una vez el nivel supera el vacío, se entra en estado crítico ($p_4$). Si el nivel supera el crítico ($t_3$, $p_3$), la bomba se apaga y el molino permanece desbloqueado. Si el tanque se llena ($t_1$, $p_6$), el molino se bloquea ($p_2$) y la bomba queda apagada. Cuando el nivel baja de lleno ($t_0$, $p_1$ y $p_3$), el molino se desbloquea y el tanque retorna a normal.

Desde el nivel normal ($p_3$), si el nivel baja de crítico ($t_2$, $p_4$), se evalúa consumo: si consumo > histórico molino ($t_6$), la bomba se activa; si consumo <= histórico ($t_7$), se apaga ($p_5$). Si el nivel cae por debajo del vacío ($t_4$, $p_0$), la bomba se enciende hasta superar el vacío ($t_5$).

Respecto al análisis formal del modelo:

* **Conservación y acotación**: cada transición consume y produce tokens preservando el total de marcas en el sistema. Las plazas de nivel de tanque (vacío, crítico, normal, lleno) son mutuamente excluyentes a través de las guardas de comparación de distancia.
* **Exclusión mutua de estados de tanque**: el tanque no puede estar simultáneamente en nivel lleno, normal, crítico y vacío; las guardas de umbral aseguran una única plaza activa de nivel en cada momento.
* **Liveness del ciclo de bomba**: la bomba se activa solo en condiciones de necesidad (vacío o crítico con consumo alto) y se desactiva al recuperar el nivel crítico, evitando consumo eléctrico innecesario.
* **Bloqueo del molino**: el molino se bloquea únicamente ante tanque lleno y se desbloquea al salir de ese estado, evitando extracción innecesaria cuando el reservorio está completo.

## 4. Implementación de Firmware, Planificación Temporal y Verificación

### 4.1 Inicialización Segura y Lógica de Evaluación

Durante `setup()`, el firmware adjunta el servomotor al pin 9 (`servo.attach(9, 500, 2500)`), inicializa la pantalla LCD 16×2 (`lcd.begin(16,2)`), configura el pin de baliza (13) como salida, el pin de detección de línea/falla de red (2) como entrada, y el pin de salida de bomba (8) como salida.

El núcleo de decisión del programa se implementa en `loop()`, invocado cíclicamente. La estructura de `loop()` materializa el orden exacto: incrementa el contador de pasadas (`sumaPasadas++`); lee el volumen actual extraído; muestra en el LCD el volumen extraído; lee el sensor de falla de red (`sensorDeLinea`, pin 2) y enciende o apaga la baliza según corresponda; evalúa el nivel del tanque: si `nivelActual >= nivelLleno` (180) bloquea el molino, si no lo desbloquea; mide la distancia del émbolo y el nivel del tanque; calcula el consumo; aplica la lógica de bomba: si `nivelActual > nivelCritico` apaga bomba; si `nivelActual < nivelVacio` enciende bomba; si está entre vacío y crítico, compara consumo con `volumenAnterior` para encender o apagar la bomba. Cada 1800 pasadas (`totalPasadas`), actualiza `volumenAnterior = volumenActual`, reinicia `volumenActual = 0` y guarda `nivelMaximoActual = nivelActual`.

### 4.2 Métricas Temporales y Evidencias en Simulación

El firmware opera en un ciclo continuo de loop sin retardo bloqueante explícito entre mediciones principales, salvo los retardos intrínsecos de `pulseIn` en los sensores HC-SR04 y el retardo de 10 segundos en la simulación de Tinkercad para el muestra de mediciones post-calibración (en el informe original de otro proyecto). En este sistema, el ciclo de decisión se ejecuta tan rápido como lo permite el microcontrolador, con una actualización del histórico del molino cada 1800 pasadas de loop.

La simulación por software se realizó en Tinkercad (enlace disponible en el informe). El informe no reporta métricas de jitter ni latencia máxima garantizada; la validación se realizó mediante la simulación de componentes en el entorno Tinkercad.

### 4.3 Casos de Prueba y Verificación de Bordes del Sensor

La siguiente tabla define los escenarios de verificación que recorren los estados de nivel del tanque y funcionamiento del molino:

| Caso de Prueba | Nivel Tanque (cm) | Consumo vs Histórico Molino | Servo (pin 9) | Bomba (pin 8) | Baliza (pin 13) | Estado Esperado |
|----------------|-------------------|----------------------------|---------------|---------------|-----------------|-----------------|
| Tanque vacío | < 30 | — | Desbloqueado | ENCENDIDA | — | `Tanque Vacío` → bomba hasta superar vacío |
| Tanque crítico, consumo alto | 30–100 | Consumo > Histórico | Desbloqueado | ENCENDIDA | — | `Tanque Crítico` → bomba activada |
| Tanque crítico, consumo bajo | 30–100 | Consumo <= Histórico | Desbloqueado | APAGADA | — | `Tanque Crítico` → bomba apagada |
| Tanque normal | > 100 y < 180 | — | Desbloqueado | APAGADA | — | `Tanque Normal` → bomba apagada |
| Tanque lleno | >= 180 | — | Bloqueado (90°) | APAGADA | — | `Tanque Lleno` → molino bloqueado |
| Falla de red eléctrica | Cualquiera | — | — | Según nivel | ENCENDIDA | Alerta baliza por falta de suministro |
| Borde nivel lleno | 180 cm | — | Bloqueado | APAGADA | — | Umbral lleno alcanzado |
| Borde nivel crítico | 100 cm | — | Desbloqueado | APAGADA | — | Umbral crítico alcanzado |
| Borde nivel vacío | 30 cm | — | Desbloqueado | ENCENDIDA | — | Umbral vacío alcanzado |

En los bordes de umbral, nivel = 180 cm activa bloqueo del molino, nivel = 100 cm desactiva la bomba, y nivel = 30 cm activa la bomba para rellenar hasta superar el vacío.

### 4.4 Alcance Académico y Limitaciones del Prototipo

* **Detección de molino por émbolo:** el funcionamiento del molino se infiere indirectamente mediante el movimiento del émbolo del vástago, no sensando directamente la rueda de aspas (dificultad mecánica de cableado en parte móvil).
* **Panel solar opcional:** el panel solar de 2 W solo alimenta la electrónica de control; la bomba centrófuga requiere inevitablemente energía de red (220 VCA) por su alto consumo.
* **Sin comunicación remota:** el sistema no incluye conexión Wi-Fi/Bluetooth para monitoreo remoto ni registro temporal de valores; tarea derivada posible.
* **Histórico del molino por pasadas de loop:** el volumen de referencia del molino se actualiza cada 1800 pasadas de loop, sin una base de tiempo real garantizada.
* **Simulación en Tinkercad:** validado en simulador; no se reporta implementación en hardware físico rural con distancias largas de reemplazo de componentes.

## 5. Parámetros Operativos

| Parámetro | Valor | Unidad | Función |
|-----------|-------|--------|---------|
| Nivel tanque lleno | >= 180 | cm | Bloquear molino, bomba apagada (evitar rebosamiento) |
| Nivel tanque crítico | 100 | cm | Umbral entre normal y crítico |
| Nivel tanque vacío | < 30 | cm | Activar bomba hasta superar nivel |
| Altura emplazamiento sensor tanque | 200 | cm | Referencia para cálculo de `nivelActual = 200 - dist` |
| Dimensiones tanque (ancho × largo) | 180 × 180 | cm | Cálculo de litros en tanque |
| Volumen por recorrido vástago | 30 | litros | Referencia de extracción del molino por recorrido completo |
| Recorrido vástago | 290 | cm | Movimiento completo del émbolo del molino |
| Origen vástago (rango HC-SR04) | 10 | cm | Mínimo medible del sensor (2–450 cm) |
| Total pasadas histórico | 1800 | pasadas | Ciclo de actualización de volumen histórico del molino |
| Pin nivel tanque | 4 | — | HC-SR04 trigger/echo (alternado) |
| Pin émbolo molino | 7 | — | HC-SR04 trigger/echo (alternado) |
| Pin servomotor bloqueo | 9 | — | PWM: 0° desbloquea, 90° bloquea |
| Pin salida bomba | 8 | — | Vía relé SSR-60DA |
| Pin baliza | 13 | — | Vía relé SSR-60DA |
| Pin falla red (relé BAW) | 2 | — | INPUT; bobina 220 VCA en paralelo con bomba |
| Voltaje control SSR-60DA | 3–32 | VCC | Rango de activación del relé de estado sólido |
| Voltaje salida SSR-60DA | 24–380 | VCA | Rango de tensión soportada para carga |
| Corriente máxima SSR-60DA | 60 | A | Corriente máxima soportada |
| Rango medición HC-SR04 | 2–450 | cm | Distancia de medición del sensor ultrasónico |
| Precisión HC-SR04 | ±3 | mm | Precisión de medición del sensor |
| Pantalla LCD | 16×2 | — | Visualización de volumen y estado |

## 6. Descripción de Componentes y Conexiones

El circuito se divide visualmente en **dos secciones** vinculadas entre sí mediante etiquetas de red (*net labels*): `U1_5V`, `U1_GND`, `U1_D2`, `U1_D7` y `U1_D8`.

### Sección Superior (Control Principal, Tanque y Actuadores)
* **U1 — Arduino UNO:** Microcontrolador principal que alimenta el sistema (`5V` → `U1_5V`, `GND` → `U1_GND`) y gestiona las entradas/salidas digitales e I2C.
* **UPANTALLA — Display LCD 16x2 (I2C):**
  * `VCC` → `U1_5V`
  * `GND` → `U1_GND`
  * `SDA` → Pin `SDA` de `U1`
  * `SCL` → Pin `SCL` de `U1`
* **SERVOBLOQUEO_MOLINO — Servomotor:**
  * `PWR` → `U1_5V`
  * `GND` → `U1_GND`
  * `SIG` → Pin `D9` de `U1`
* **PINGSENSOR_NIVEL_TANQUE — Sensor Ultrasónico (3 pines):**
  * `5V` → `U1_5V`
  * `GND` → `U1_GND`
  * `SIG` → Pin `D4` de `U1`
* **Indicador LED Rojo (D1 + R1):**
  * Resistencia `R1` ($220\,\Omega$) en serie con el LED `D1` (RED).
  * Conectado al pin `D13` de `U1` y a `U1_GND`.

### Sección Inferior (Molino y Detección de Corte de Luz)
* **PINGSENSOR_FUNCIONAMIENTO_MOLINO — Sensor Ultrasónico (3 pines):**
  * `5V` → `U1_5V`
  * `GND` → `U1_GND`
  * `SIG` → Etiqueta `U1_D7` (Pin `D7` de `U1`)
* **Simulación Corte de Luz (Pulsador + R2):**
  * Pulsador conectado entre `U1_5V` y la etiqueta `U1_D2` (Pin `D2` de `U1`).
  * Resistencia pull-down `R2` ($1\,\text{k}\Omega$) conectada entre `U1_D2` y `U1_GND`.
* **Indicador LED Verde (D2 + R3):**
  * Resistencia `R3` ($220\,\Omega$) en serie con el LED `D2` (GREEN).
  * Conectado entre la etiqueta `U1_D8` (Pin `D8` de `U1`) y `U1_GND`.

---

## 7. Tabla Resumen de Pines (Arduino UNO - U1)

| Pin Arduino (`U1`) | Etiqueta / Net | Componente Conectado | Función |
| :--- | :--- | :--- | :--- |
| `5V` | `U1_5V` | LCD, Servo, Sensores PING, Pulsador | Alimentación (+5V) |
| `GND` | `U1_GND` | LCD, Servo, Sensores PING, LEDs, R2 | Masa / Tierra |
| `D2` | `U1_D2` | Pulsador + R2 ($1\,\text{k}\Omega$) | Simulación corte de luz |
| `D4` | — | `PINGSENSOR_NIVEL_TANQUE` (`SIG`) | Medición nivel del tanque |
| `D7` | `U1_D7` | `PINGSENSOR_FUNCIONAMIENTO_MOLINO` (`SIG`) | Medición movimiento del molino |
| `D8` | `U1_D8` | `R3` ($220\,\Omega$) + `D2` (`GREEN`) | LED indicador verde (Bomba) |
| `D9` | — | `SERVOBLOQUEO_MOLINO` (`SIG`) | Bloqueo / desbloqueo del molino |
| `D13` | — | `R1` ($220\,\Omega$) + `D1` (`RED`) | LED indicador rojo (Baliza) |
| `SDA` | — | `UPANTALLA` (`SDA`) | Datos I2C del LCD 16x2 |
| `SCL` | — | `UPANTALLA` (`SCL`) | Reloj I2C del LCD 16x2 |

---

## 8. Representación del Esquemático

```mermaid
flowchart LR
    subgraph SUP ["Sección Superior"]
        direction LR
        subgraph LED_R ["Indicador Rojo"]
            R1["R1 (220 Ω)"] --- D1["LED D1 (RED)"]
        end

        PING_T["PINGSENSOR_NIVEL_TANQUE<br/>(5V | SIG | GND)"]
        SERVO["SERVOBLOQUEO_MOLINO<br/>(PWR | SIG | GND)"]
        LCD["UPANTALLA<br/>LCD 16x2 I2C<br/>(VCC | SDA | SCL | GND)"]

        U1["U1: Arduino UNO<br/>5V, GND, D2, D4, D7,<br/>D8, D9, D13, SDA, SCL"]

        U1 -- "D13" --> R1
        D1 --> GND_SUP["U1_GND"]
        U1 -- "D4" --> PING_T
        U1 -- "D9 (PWM)" --> SERVO
        U1 -- "SDA" --> LCD
        U1 -- "SCL" --> LCD

        V5_SUP["U1_5V"] --> PING_T
        V5_SUP --> SERVO
        V5_SUP --> LCD
        PING_T --> GND_SUP
        SERVO --> GND_SUP
        LCD --> GND_SUP
    end

    subgraph INF ["Sección Inferior"]
        direction LR
        PING_M["PINGSENSOR_FUNCIONAMIENTO_MOLINO<br/>(5V | SIG | GND)"]
        BTN["SIMULACIÓN_CORTE_DE_LUZ<br/>(Pulsador)"]
        R2["R2 (1 kΩ)"]
        R3["R3 (220 Ω)"]
        D2["LED D2 (GREEN)"]

        V5_INF["U1_5V"] --> PING_M
        V5_INF --> BTN
        PING_M -- "SIG" --> NET_D7["U1_D7"]
        BTN --> NET_D2["U1_D2"]
        NET_D2 --> R2 --> GND_INF["U1_GND"]
        NET_D8["U1_D8"] --> R3 --- D2 --> GND_INF
        PING_M --> GND_INF
    end