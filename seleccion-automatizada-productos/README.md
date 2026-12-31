# Seleccion Automatizada de Productos (SAP)

## 1. Especificacion del Sistema

El Sistema de Seleccion Automatizada de Productos (SAP) es un sistema embebido de seleccion y despacho de productos diseñado para reducir la acumulacion de personas en lugares cerrados (supermercados, farmacias, etc.) durante tiempos de pandemia. El cliente selecciona los productos deseados mediante una app de celular o computadora; la lista de compras llega a un robot automatizado que selecciona cada producto de las estanterias y lo traslada a una cinta transportadora para su posterior envio al cliente. El sistema incluye un brazo robotico con múltiples servomotores, lectura de comandos por Bluetooth (modulo HC-05/HC-06), deteccion de presencia mediante sensor ultrasónico HC-SR04 y movimiento estructural mediante motor Yaskawa 750W.

El firmware implementa el control de siete servomotores (base, hombros, codos, muneca y gripper) mediante comandos recibidos por Bluetooth, con capacidad de guardar secuencias de posiciones (SAVE), ejecutarlas (RUN), pausarlas (PAUSE) y reiniciarlas (RESET).

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | El sistema debe permitir registrar a los clientes como usuarios. |
| RF2 | El sistema debe mostrar a cada cliente los productos a seleccionar. |
| RF3 | El sistema debe permitir mostrar la cantidad de productos a seleccionar. |
| RF4 | El sistema debe permitir registrar la lista de compras de los productos. |
| RF5 | El sistema debe validar la seleccion del siguiente producto. |
| RF6 | El robot debe recibri la lista de compras y procesar cada articulo para interpretarlo. |
| RF7 | El robot debe dirigirse al lugar donde se encuentra cada articulo en el orden de la lista procesada. |
| RF8 | Si existe stock del articulo requerido, el robot debe tomarlo y trasladarlo hasta la cinta transportadora. |
| RF9 | El robot debe informar en caso de que no haya stock del producto requerido. |
| RF10 | El sistema debe repetir el proceso con el siguiente producto de la lista hasta finalizar la compra. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | El sistema debe permitir controlar el acceso a la aplicacion desde dispositivos de clientes logueados. |
| RNF2 | El sistema contara con una interfaz simple que permita el facil manejo de la aplicacion. |
| RNF3 | La compra podra durar lo que sea necesario para el cliente. |
| RNF4 | El sistema debe permitir la autenticacion de los clientes. |
| RNF5 | Arquitectura de codiseño hardware/software que combina flexibilidad de diseno y localizacion eficiente de funciones. |
| RNF6 | Control de siete servomotores mediante modulo Bluetooth HC-05/HC-06 (pins D3 RX, D4 TX a 9600 baudios). |
| RNF7 | Movimiento estructural del robot mediante motor SGMJV-08AAA6C Yaskawa 750W (300 rpm, 2.39 Nm, con freno, 13 bits). |
| RNF8 | Deteccion de presencia mediante sensor ultrasonico HC-SR04 (rango 1.7 cm a 4.5 m, 40 kHz). |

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
        APP["App cliente / Computadora<br/>seleccion de productos<br/>lista de compras"]
        BT["Modulo Bluetooth HC-05/HC-06<br/>RX D3 / TX D4<br/>9600 baudios"]
        SR04["Sensor ultrasonico HC-SR04<br/>deteccion de presencia<br/>1.7 cm a 4.5 m"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Uno)"]
        direction TB
        COM["Recepcion de comandos Bluetooth<br/>s1-s7 (servos), SAVE, RESET, RUN,<br/>PAUSE, ss (velocidad)"]
        LOGICA["Logica de seleccion automatizada<br/>procesamiento de lista de compras<br/>movimiento del brazo robotico<br/>deteccion de stock"]
        SERVO["Control de 7 servomotores<br/>D5 Base, D6 Hombro2, D7 Codo1,<br/>D8 Muneca Yaw, D9 Muneca Pitch,<br/>D10 Garra, D11 Hombro1"]
    end

    COM --> LOGICA
    LOGICA <--> SERVO

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        BRAZO["Brazo robotico<br/>7 servos (SG90, MG995/MG996R)<br/>seleccion y toma de productos"]
        CINTA["Cinta transportadora<br/>traslado de productos seleccionados"]
        MOTOR["Motor Yaskawa 750W<br/>movimiento estructural del robot<br/>300 rpm, 2.39 Nm"]
    end

    %% Conexiones Entradas -> MCU
    APP -->|"Lista de compras"| BT
    BT -->|"UART D3/D4"| MCU
    SR04 -->|"Presencia"| MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"PWM D5-D11"| BRAZO
    MCU -->|"Senal de accion"| CINTA
    MCU -->|"Control de movimiento"| MOTOR

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable.

### Esquema de conexiones (Arduino UNO)

```mermaid
flowchart LR
    subgraph ARDUINO [Arduino UNO]
        D3["D3 - RX Bluetooth"]
        D4["D4 - TX Bluetooth"]
        D5["D5 - Servo BASE"]
        D6["D6 - Servo Hombro2 / Antebrazo"]
        D7["D7 - Servo Codo1 / Brazo"]
        D8["D8 - Servo Muneca Yaw"]
        D9["D9 - Servo Muneca Pitch"]
        D10["D10 - Servo Garra / Gripper"]
        D11["D11 - Servo Hombro1"]
        PWR["5V / GND - alimentacion servos"]
    end

    BT["Modulo Bluetooth HC-05/HC-06"]
    SR04["Sensor HC-SR04"]
    S1["Servo BASE (SG90/MG996R)"]
    S2["Servo Hombro2 (MG995/MG996R)"]
    S3["Servo Codo1 (MG995/MG996R)"]
    S4["Servo Muneca Yaw (MG995)"]
    S5["Servo Muneca Pitch (MG995)"]
    S6["Servo Garra (MG995)"]
    S7["Servo Hombro1 (MG995/MG996R)"]
    MOT["Motor Yaskawa 750W<br/>movimiento estructural"]

    D3 <--> BT
    D4 <--> BT
    D5 --> S1
    D6 --> S2
    D7 --> S3
    D8 --> S4
    D9 --> S5
    D10 --> S6
    D11 --> S7
    PWR -.-> S1 & S2 & S3 & S4 & S5 & S6 & S7
    SR04 -.-> ARDUINO
    MOT -.-> ARDUINO
```

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| App cliente / Computadora | Interfaz para seleccion de productos y registro de lista de compras |
| Modulo Bluetooth HC-05/HC-06 | Recepcion de comandos inalambricos; RX D3, TX D4, 9600 baudios; 3 resistencias 1K |
| Sensor ultrasonico HC-SR04 | Deteccion de presencia; rango 1.7 cm a 4.5 m; 40 kHz; 5V cc |
| Fuente de alimentación 5V | Modelo SF50010; 5V salida, 1A, para electronica de control |
| Fuente de alimentación 12V | Modelo F.12v2000Ma; 12V salida, 2000 mA, para actuadores de mayor consumo |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| Recepcion Bluetooth | Lectura de cadenas por SoftwareSerial (pins 3,4); comandos `s1`-`s7` para posicion de servos, `SAVE`, `RESET`, `RUN`, `PAUSE`, `ss` para velocidad global |
| Logica de seleccion | Procesamiento de lista de compras recibida, determinacion de orden de articulos, control de flujo de seleccion |
| Control de servos | 7 servomotores con control individual de posicion y velocidad; pares complementados (s2+s3=180) para hombros |
| Almacenamiento de secuencias | Matrices s1-s7 (50 posiciones cada una) para guardar y reproducir movimientos |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin | Funcion y comportamiento |
|--------|-----|--------------------------|
| Servo BASE | **D5** (PWM) | Rotacion base del brazo robotico; SG90 o MG996R |
| Servo Hombro2 / Antebrazo | **D6** (PWM) | Movimiento antebrazo; complementado con Hombro1 (s2+s3=180) |
| Servo Codo1 / Brazo | **D7** (PWM) | Movimiento codo1 del brazo |
| Servo Muñeca Yaw | **D8** (PWM) | Rotacion de muneca en eje Y |
| Servo Muñeca Pitch | **D9** (PWM) | Inclinacion de muneca |
| Servo Garra / Gripper | **D10** (PWM) | Apertura y cierre de pinza para tomar producto |
| Servo Hombro1 | **D11** (PWM) | Movimiento hombro1; complementado con Hombro2 |
| Cinta transportadora | — | Traslado de productos seleccionados hacia sector de despacho |
| Motor Yaskawa 750W | — | Movimiento estructural completo del robot |

### 2.1.4 Notas al pie

1. **Complementariedad de hombros:** servos 2 y 3 trabajan en pareja complementada (s2 + s3 = 180°) para movimiento coordinado de hombros.
2. **Rangos de servo:** cada servo tiene configuracion personalizada de ancho de pulso minimo y maximo (por ejemplo, servo1: 510-1200 µs para MG996R base; servo6: 800-1290 µs para muneca).
3. **Velocidades de servo:** definidas por variable (s1Vel=15, s2Vel=25, s4Vel=20, s5Vel=20, s6Vel=15, s7Vel=15); valor menor = mas rapido.
4. **Comandos Bluetooth:** `s1` a `s7` seguidos del angulo (ej: `s1120`); `SAVE` guarda posicion actual en secuencia; `RESET` borra secuencia; `RUN` ejecuta secuencia guardada; `PAUSE` pausa ejecucion; `ss` seguido de valor ajusta velocidad global.
5. **Alimentacion separada:** servos alimentados por fuente externa 5V y 12V; Arduino Nano/Uno controla senales PWM.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Modulo Bluetooth HC-05/HC-06 | D3 (RX), D4 (TX), UART 9600 | Recepcion de comandos de control y posiciones de servos desde app cliente |
| Sensor ultrasonico HC-SR04 | Digital (deteccion presencia) | Deteccion de objetos/personas en entorno del robot |
| Servo BASE | D5 (PWM) | Rotacion de base del brazo robotico |
| Servo Hombro2 / Antebrazo | D6 (PWM) | Movimiento de antebrazo (par con Hombro1) |
| Servo Codo1 / Brazo | D7 (PWM) | Movimiento de codo1 |
| Servo Muñeca Yaw | D8 (PWM) | Rotacion de muneca en yaw |
| Servo Muñeca Pitch | D9 (PWM) | Inclinacion de muneca en pitch |
| Servo Garra / Gripper | D10 (PWM) | Agarre y suelta de productos |
| Servo Hombro1 | D11 (PWM) | Movimiento de hombro1 (par con Hombro2) |
| Motor Yaskawa SGMJV-08AAA6C | Control de movimiento | Desplazamiento estructural del robot (300 rpm, 2.39 Nm, freno) |
| Arduino Uno (ATmega328P) | CPU / PWM / UART | Procesamiento de lista de compras, control de servos, logica de seleccion |
| Pantalla / Interfaz app | — | Visualizacion de productos y lista de compras para el cliente |

### 2.3 Diagrama de Estado (Maquina de Control)

```mermaid
stateDiagram-v2
    [*] --> STANDBY

    STANDBY --> SELECCION_APP : cliente inicia compra desde app (T0)
    SELECCION_APP --> PROCESAMIENTO : lista de compras recibida (T1)
    PROCESAMIENTO --> SELECCION_PRODUCTO : lectura primer producto (T2)

    SELECCION_PRODUCTO --> HAY_STOCK : producto disponible (T4)
    SELECCION_PRODUCTO --> SIN_STOCK : producto sin stock (T3)

    HAY_STOCK --> TOMAR_PRODUCTO : robot toma producto (T5)
    TOMAR_PRODUCTO --> CINTA_TRANSPORTADORA : traslado a cinta (T6)
    CINTA_TRANSPORTADORA --> SIGUIENTE_PRODUCTO : producto entregado (T7)

    SIN_STOCK --> AVISO_SIN_STOCK : robot informa falta (T9)
    AVISO_SIN_STOCK --> SIGUIENTE_PRODUCTO : continuar con siguiente (T10)

    SIGUIENTE_PRODUCTO --> PROCESAMIENTO : leer siguiente producto (T8)

    PROCESAMIENTO --> FIN_COMPRA : lista finalizada (T11)
    FIN_COMPRA --> STANDBY : robot listo para nueva compra (T12)

    note right of SELECCION_PRODUCTO: Robot lee producto y busca en gondola.
    note right of HAY_STOCK: Stock disponible -> tomar y llevar a cinta.
    note right of SIN_STOCK: Sin stock -> avisar y pasar al siguiente.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Seleccion Automatizada de Productos

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{P_0, P_1, P_2, P_3, P_4, P_5, P_6, P_7, P_8, P_9, P_{10}\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9, t_{10}, t_{11}, t_{12}\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)$, ubicando el unico token inicial en $P_0$ (`stand by`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas:

| Marcado | Plaza Activa | Estado del Sistema | Servomotores (D5-D11) | Cinta Transportadora | Aviso / Pantalla |
|---------|--------------|--------------------|-----------------------|----------------------|------------------|
| $M_0$ | $P_0$ | `stand by` (inicial) | Posicion reposo | Detenida | Esperando compra |
| $M_1$ | $P_1$ | `seleccion manual desde app` | Posicion reposo | Detenida | Mostrando productos |
| $M_2$ | $P_2$ | `procesamiento` | Posicion reposo | Detenida | Procesando lista |
| $M_3$ | $P_3$ | `selecciona productos` | Moviendo hacia producto | Detenida | Seleccionando producto actual |
| $M_4$ | $P_4$ | `si hay stock` | Posicion producto | Detenida | Stock confirmado |
| $M_5$ | $P_5$ | `tomar producto` | Agarrando producto | Detenida | Tomando producto |
| $M_6$ | $P_6$ | `no hay stock` | Posicion producto | Detenida | Sin stock |
| $M_7$ | $P_7$ | `avisa que no hay producto` | Posicion reposo | Detenida | Mensaje de falta de stock |
| $M_8$ | $P_8$ | `cinta transportadora` | Suelto producto | En movimiento | Producto en cinta |
| $M_9$ | $P_9$ | `siguiente producto` | Posicion reposo | Detenida | Listo para siguiente |
| $M_{10}$ | $P_{10}$ | `fin de compra` | Posicion reposo | Detenida | Compra finalizada |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{P_0\}$ | $\{P_1\}$ | Cliente inicia la compra desde la app |
| $t_1$ | $\{P_1\}$ | $\{P_2\}$ | Lista completa de productos obtenida del cliente |
| $t_2$ | $\{P_2\}$ | $\{P_3\}$ | Lectura del primer producto de la lista |
| $t_3$ | $\{P_3\}$ | $\{P_6\}$ | No hay stock del producto requerido |
| $t_4$ | $\{P_3\}$ | $\{P_4\}$ | Hay stock del producto requerido |
| $t_5$ | $\{P_4\}$ | $\{P_5\}$ | Robot toma el producto de la gondola |
| $t_6$ | $\{P_5\}$ | $\{P_8\}$ | Producto llevado a la cinta transportadora |
| $t_7$ | $\{P_8\}$ | $\{P_9\}$ | Producto entregado en cinta, pasar al siguiente |
| $t_8$ | $\{P_9\}$ | $\{P_2\}$ | Repetir proceso con el siguiente producto |
| $t_9$ | $\{P_6\}$ | $\{P_7\}$ | Robot avisa que no hay producto (faltante de stock) |
| $t_{10}$ | $\{P_7\}$ | $\{P_9\}$ | Continuar con el siguiente producto tras aviso |
| $t_{11}$ | $\{P_2\}$ | $\{P_{10}\}$ | Procesamiento de lista finalizado |
| $t_{12}$ | $\{P_{10}\}$ | $\{P_0\}$ | Robot vuelve a stand by para próxima compra |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($P_0$ marcada, estado `stand by`). Se dispara $t_0$ cuando el cliente inicia la compra desde la app, llevando el token a $P_1$ (`seleccion manual desde app`). Luego $t_1$ procesa la lista recibida y lleva el token a $P_2$ (`procesamiento`).

Desde $P_2$, el sistema lee producto por producto ($t_2$ hacia $P_3$). En $P_3$ (`selecciona productos`) se genera una bifurcación:
* Si hay stock ($t_4$), el token va a $P_4$ (`si hay stock`), luego $t_5$ lleva a $P_5$ (`tomar producto`), $t_6$ a $P_8$ (`cinta transportadora`), y $t_7$ a $P_9$ (`siguiente producto`).
* Si no hay stock ($t_3$), el token va a $P_6$ (`no hay stock`), luego $t_9$ a $P_7$ (`avisa que no hay producto`), y $t_{10}$ a $P_9$ (`siguiente producto`).

Desde $P_9$, $t_8$ retorna a $P_2$ para procesar el siguiente producto. Cuando la lista finaliza, $t_{11}$ lleva a $P_{10}$ (`fin de compra`) y $t_{12}$ retorna a $P_0$ (`stand by`).

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transicion $t_j \in T$ consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{10} \mu(P_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Ciclo de control**: el modelo retorna siempre a $P_0` tras finalizar la compra, por lo que el ciclo de seleccion no se bloquea y se repite para cada nuevo cliente.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware inicializa la comunicacion serie a 115200 bps y el modulo Bluetooth mediante `SoftwareSerial` en los pins 3 (RX) y 4 (TX) a 9600 baudios con timeout de 10 ms. Se adjuntan siete servomotores con rangos de pulso personalizados: servo1 (BASE) en pin 5 (510-1200 µs), servo2 (HOMBRO1) en pin 11 (650-1400 µs), servo3 (HOMBRO2) en pin 6 (650-1400 µs), servo4 (CODO1) en pin 7 (650-1400 µs), servo5 (CODO2) en pin 8 (650-1400 µs), servo6 (MUNECA) en pin 9 (800-1290 µs), servo7 (GRIPPER) en pin 10 (700-1290 µs). Se inicializan las posiciones actuales y anteriores: BASE=90, HOMBRO1=100, HOMBRO2=80, CODO1=115, CODO2=60, MUNECA=90, GRIPPER=60.

El nucleo de decision del programa se implementa en `loop()`, invocado reiteradamente. La estructura de `loop()` materializa el orden exacto: verifica si hay datos disponibles por Bluetooth; si los hay, lee la cadena y procesa el comando:
* `s1`-`s7`: lee el angulo objetivo y mueve el servo correspondiente paso a paso hacia dicha posicion, con retardo segun su velocidad asignada; actualiza la posicion anterior.
* Para servos 2 y 3 (hombros): mueve ambos de forma complementaria (servo3 = 180 - servo2).
* `SAVE`: almacena las posiciones actuales de todos los servos en matrices indexadas por `index` e incrementa el indice.
* `RESET`: borra todas las matrices de posiciones y reinicia `index = 0`.
* `RUN`: ejecuta la secuencia guardada recorriendo las matrices; permite interrupciones por `PAUSE` (espera hasta recibir `RUN` o `RESET`) y ajuste de velocidad global mediante `ss` seguido de un valor.
* `ss`: ajusta la velocidad global `velG` usada durante la ejecucion de secuencias RUN.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware opera en un ciclo continuo de loop sin retardo bloqueante entre verificaciones de Bluetooth, salvo los retardos inherentes al movimiento paso a paso de los servos (`delay(sVel)` o `delay(velG)`). Las velocidades de servo están definidas en unidades arbitrarias (10 rapido, 15 medio, 20 lento) y se aplican como retardos entre incrementos de 1 grado.

La simulacion se realizo como una simplificacion del proyecto debido a la falta de herramientas para el hardware completo; se mostro un brazo robotico que no se desplaza pero es capaz de tomar objetos y moverlos a lugares cercanos. No se reportan metricas de jitter ni latencia maxima garantizada.

### 4.3 Casos de Prueba y Verificacion de Bordes del ADC

La siguiente tabla define los escenarios de verificacion que recorren los estados de la maquina de control y los comandos de servo:

| Caso de Prueba | Comando Bluetooth | Servo Afectado | Angulo Objetivo | Comportamiento Esperado | Estado Esperado |
|----------------|-------------------|----------------|-----------------|-------------------------|-----------------|
| Inicio de compra | — | — | — | Token pasa de stand by a seleccion app | `P1` |
| Lista recibida | — | — | — | Procesamiento de lista iniciado | `P2` |
| Leer producto | — | — | — | Robot se dirige al producto | `P3` |
| Producto con stock | — | — | — | Robot toma producto y lleva a cinta | `P4` → `P5` → `P8` |
| Producto sin stock | — | — | — | Robot avisa falta y pasa al siguiente | `P6` → `P7` → `P9` |
| Mover BASE a 120° | `s1120` | Servo 1 (D5) | 120° | BASE gira suavemente a 120° | — |
| Mover Hombros complementados | `s2100` | Servos 2 y 3 (D6, D11) | 100° / 80° | Hombro1 a 100°, Hombro2 a 80° (suma 180) | — |
| Guardar secuencia | `SAVE` | Todos | — | Posiciones guardadas en matriz, index++ | — |
| Ejecutar secuencia | `RUN` | Todos | Secuencia guardada | Reproduce posiciones guardadas en orden | — |
| Pausar ejecucion | `PAUSE` | — | — | Ejecucion detenida hasta RUN o RESET | — |
| Cambiar velocidad global | `ss50` | — | 50 | Velocidad de ejecucion RUN ajustada a 50 | — |
| Reiniciar secuencia | `RESET` | Todos | — | Matrices borradas, index=0 | — |
| Borde servo BASE 0° | `s10` | Servo 1 (D5) | 0° | BASE llega a limite inferior 0° | — |
| Borde servo BASE 180° | `s1180` | Servo 1 (D5) | 180° | BASE llega a limite superior 180° | — |

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Simplificacion del brazo robotico**: la implementacion de firmware es una simplificacion; el brazo no se desplaza fisicamente, solo toma y mueve objetos cercanos. No se logro automatizar el sistema completo por falta de herramientas.
* **Sin validacion de stock real**: el sistema asume informacion de stock disponible; no se implementa sensado real de inventario en estanterias.
* **Sin app cliente implementada**: la especicion menciona una app de celular o computadora, pero el firmware solo implementa recepcion de comandos Bluetooth sin la aplicacion cliente.
* **Sin integracion con cinta transportadora real**: la cinta se menciona en la arquitectura pero no se controla directamente desde el firmware Arduino mostrado.
* **Sin motor Yaskawa en el circuito de simulacion**: el motor de 750W que mueve la estructura completa no aparece en el circuito de Tinkercad (solo el brazo mecanico).
* **Comandos por cadena de texto**: el protocolo Bluetooth usa parseo de strings (`startsWith`, `substring`, `toInt`) sin validacion de checksum ni manejo de errores de comunicacion.

## 5. Parametros Operativos

| Parametro | Valor | Unidad | Funcion |
|-----------|-------|--------|---------|
| Pin RX Bluetooth | D3 | — | Recepcion UART desde modulo HC-05/HC-06 |
| Pin TX Bluetooth | D4 | — | Transmision UART hacia modulo HC-05/HC-06 |
| Baud rate Bluetooth | 9600 | bps | Velocidad de comunicacion con modulo Bluetooth |
| Baud rate serie debug | 115200 | bps | Velocidad de comunicacion serie para monitoreo |
| Timeout lectura Bluetooth | 10 | ms | Tiempo de espera para lectura de cadena Bluetooth |
| Servo BASE | D5 | PWM | Rotacion base del brazo (510-1200 µs) |
| Servo Hombro1 | D11 | PWM | Movimiento hombro1 (650-1400 µs) |
| Servo Hombro2 | D6 | PWM | Movimiento antebrazo/hombro2 (650-1400 µs) |
| Servo Codo1 | D7 | PWM | Movimiento codo1 (650-1400 µs) |
| Servo Codo2 | D8 | PWM | Movimiento codo2 / muneca yaw (650-1400 µs) |
| Servo Muñeca | D9 | PWM | Inclinacion de muneca pitch (800-1290 µs) |
| Servo Gripper | D10 | PWM | Apertura/cierre de pinza (700-1290 µs) |
| Velocidad servo BASE | 15 | — | Retardo entre grados (10 rapido, 15 medio, 20 lento) |
| Velocidad servo Hombro | 25 | — | Retardo entre grados para hombros |
| Velocidad servo Codos | 20 | — | Retardo entre grados para codos |
| Velocidad servo Muñeca | 15 | — | Retardo entre grados para muneca |
| Velocidad servo Gripper | 15 | — | Retardo entre grados para pinza |
| Velocidad global RUN | 25 | — | Velocidad por defecto en ejecucion de secuencia (ajustable via `ss`) |
| Capacidad matriz posiciones | 50 | posiciones | Numero máximo de posiciones almacenadas por servo |
| Posicion inicial BASE | 90 | ° | Posicion de reposo del servo base |
| Posicion inicial Hombro1 | 100 | ° | Posicion inicial hombro1 |
| Posicion inicial Hombro2 | 80 | ° | Posicion inicial hombro2 (complemento a 180) |
| Posicion inicial Codo1 | 115 | ° | Posicion inicial codo1 |
| Posicion inicial Codo2 | 60 | ° | Posicion inicial codo2 |
| Posicion inicial Muñeca | 90 | ° | Posicion inicial de muneca |
| Posicion inicial Gripper | 60 | ° | Posicion inicial de pinza |
| Sensor HC-SR04 rango | 1.7 a 450 | cm | Rango de medicion del sensor ultrasonico |
| Frecuencia HC-SR04 | 40 | kHz | Frecuencia de trabajo del sensor |
| Motor Yaskawa velocidad | 300 | rpm | Velocidad de rotacion del motor estructural |
| Motor Yaskawa torque | 2.39 | Nm | Torque del motor Yaskawa 750W |
| Motor Yaskawa resolucion | 13 | bits | Resolucion del encoder del motor |
