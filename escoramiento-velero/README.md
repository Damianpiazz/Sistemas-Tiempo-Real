# Correccion de Adrizado de Veleros

## 1. Especificacion del Sistema

El Sistema de Correccion de Adrizado de Veleros es un sistema embebido de correccion de escoramiento implementado sobre microcontrolador Arduino UNO (ATmega328P). El dispositivo monitoriza de forma continua la inclinacion del barco (eje Y) mediante un sensor MPU6050 con funciones de giroscopio y accelerometro, y acciona un servomotor en el sentido opuesto a la rotacion detectada cuando se supera el umbral de +-20°, estabilizando nuevamente la embarcacion. Incluye indicacion visual mediante dos LEDs (estribor y babor) que reflejan el lado de la escora.

El firmware ejecuta un ciclo de lectura periodica cada 10 ms que adquiere los datos del MPU6050, calcula el angulo de escora, compara contra los umbrales de inclinacion admitidos y actualiza la posicion del servomotor y el estado de los LEDs.

### 1.1 Requerimientos Funcionales

| ID  | Requerimiento Funcional                                                                                                                          |
| --- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| RF1 | El sistema debe poder detectar cuando la embarcacion supera los +-20° de inclinacion en el Eje 'Y' mediante el sensor MPU6050.                  |
| RF2 | El sistema debe activar el servomotor en el sentido opuesto al detectado en la rotacion en caso de superarse el umbral de inclinacion aceptable. |
| RF3 | El sistema debe desactivar el servomotor cuando la inclinacion se encuentre dentro del umbral de inclinacion admitido.                           |

### 1.2 Requerimientos No Funcionales

| ID   | Requerimiento No Funcional                                                                                                                                                                                           |
| ---- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| RNF1 | Muestreo ciclico cada 10 ms de la inclinacion (eje Y) mediante el MPU6050, con actualizacion del servomotor y los LEDs en el mismo ciclo.                                                                            |
| RNF2 | Prioridad a la correccion de escora sobre la indicacion visual; los LEDs reflejan el lado de la escora sin intervenir en la decision de control del servomotor.                                                      |
| RNF3 | Declarar explicitamente que el sistema no contempla un control PID ni efectos reales de medios acuosos, corrientes maritimas o de rios ni mareas; el modelo es teorico y no garantiza el estado estanco del sistema. |
| RNF4 | Los LEDs de estribor (D7) y babor (D4) se encienden y apagan segun el lado de la escora, sin emplear esperas bloqueantes que afecten la lectura del sensor (salvo el retardo de ciclo del loop).                     |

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
        BAT["Bateria 9V<br/>Alimentacion del sistema"]
        MPU["Sensor MPU6050<br/>(giroscopio + acelerometro)<br/>Eje Y: angulo de escora<br/>I2C: A4 SDA, A5 SCL, INT D2"]
        PWR["Alimentacion 5 V / GND<br/>(desde la placa Arduino Uno)"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Microcontrolador<br/>ATmega328P (Arduino Uno)"]
        direction TB
        ADC["Lectura MPU6050 por I2C<br/>calculo de roll (angulo de escora)"]
        LOGICA["Logica de control<br/>ciclo cada 10 ms<br/>Umbrales: +20° / -20°<br/>Servo en sentido opuesto"]
        TEMP["Temporizacion<br/>delay(10 ms) entre lecturas<br/>actualizacion de servo y LEDs"]
    end

    ADC --> LOGICA
    LOGICA <--> TEMP

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        SERVO["Servomotor 3001HB<br/>(señal D6 / D9)<br/>gira en sentido opuesto para corregir<br/>posicion central 90°"]
        LED_EST["LED de Estribor<br/>(con R = 330 Ω)<br/>pin D7<br/>ENCENDIDO: escora > +20°"]
        LED_BAB["LED de Babor<br/>(con R = 330 Ω)<br/>pin D4<br/>ENCENDIDO: escora < -20°"]
    end

    %% Conexiones Entradas -> MCU
    BAT --> MCU
    MPU -->|"I2C A4/A5 + INT D2"| MCU
    PWR --> MCU

    %% Conexiones MCU -> Salidas
    MCU -->|"Pin D6 (señal servo)"| SERVO
    MCU -->|"Pin D7"| LED_EST
    MCU -->|"Pin D4"| LED_BAB

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes segun su funcion dentro del sistema y abstrae los detalles fisicos de cada cable.

### Esquema de conexiones (Tinkercad / Arduino UNO)

```mermaid
flowchart LR
    BAT["Bateria 9V"]
    subgraph ARDUINO ["Arduino UNO"]
        PWR["5V / GND"]
        A4["A4 (SDA)"]
        A5["A5 (SCL)"]
        D2["D2 (INT)"]
        D6["D6 / Señal Servo"]
    end
    SERVO["Micro Servomotor"]
    MPU["Modulo ITG-MPU6050<br/>(VCC, GND, SCL, SDA, XDA, XCL, AD0, INT)"]
    LED_EST["LED Estribor (D7, 330 Ω)"]
    LED_BAB["LED Babor (D4, 330 Ω)"]

    BAT --> ARDUINO
    PWR -.-> SERVO
    PWR -.-> MPU
    D6 --> SERVO
    A4 <--> MPU
    A5 --> MPU
    MPU --> D2
    D7 --> LED_EST
    D4 --> LED_BAB
```

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente             | Detalle                                                                                                                  |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------------ |
| Bateria 9V             | Alimenta la placa Arduino UNO y los componentes del sistema                                                              |
| Sensor MPU6050         | Mede aceleracion y giroscopio; se lee el eje Y para el angulo de escora; I2C por A4 (SDA) y A5 (SCL), interrupcion en D2 |
| Alimentacion 5 V / GND | Suministrada desde la placa Arduino UNO hacia el sensor y el servomotor                                                  |

### 2.1.2 Bloque central: Controlador (ATmega328P — Arduino UNO)

| Sub-bloque            | Detalle                                                                                                                                                                                                                                |
| --------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Lectura MPU6050 (I2C) | Obtiene ax, ay, az, gx, gy, gz; calcula pitch y roll; el roll representa el angulo de escora                                                                                                                                           |
| Logica de control     | Ciclo cada 10 ms; si roll > +20° activa servo en sentido opuesto y enciende LED estribor; si roll < -20° activa servo en sentido opuesto y enciende LED babor; si esta entre umbrales detiene el servo (pos = 90) y apaga ambos LEDs |
| Temporizacion         | Retardo de 10 ms entre lecturas (`delay(10)`) en el loop                                                                                                                                                                             |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida            | Pin                     | Funcion y comportamiento                                                                                                     |
| ----------------- | ----------------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| Servomotor 3001HB | **D6** (señal)   | Gira en sentido opuesto a la escora detectada para corregir el adrizado; posicion central 90° cuando esta dentro del umbral |
| LED de Estribor   | **D7** (+ 330 Ω) | Se enciende cuando la escora supera +20° (inclinacion a estribor/derecha)                                                   |
| LED de Babor      | **D4** (+ 330 Ω) | Se enciende cuando la escora supera -20° (inclinacion a babor/izquierda)                                                    |

### 2.1.4 Notas al pie

1. **Pin del servomotor:** el esquema de conexiones en Tinkercad senala D6 como senal del servo, mientras el codigo fuente usa `myservo.attach(9)`. En hardware fisico debe verificarse el pin real de conexion.
2. **Umbrales estrictos:** el codigo activa el servomotor solo cuando `roll > +20` o `roll < -20`; un valor exactamente igual a +20° o -20° se considera dentro del rango admitido.
3. **Línea de alimentación:** la bateria de 9V alimenta el Arduino; el servomotor y el MPU6050 reciben 5V/GND desde la placa en el esquema de simulacion.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware      | Pin / Interfaz               | Responsabilidad del Software (Firmware)                                                              |
| ------------------------ | ---------------------------- | ---------------------------------------------------------------------------------------------------- |
| Bateria 9V               | Alimentacion                 | Energia al sistema (Arduino, sensor, servo, LEDs)                                                    |
| Arduino UNO (ATmega328P) | CPU / I2C / Digital          | Lectura del MPU6050, calculo de angulo de escora, logica de umbrales y control del servomotor y LEDs |
| Sensor MPU6050           | A4 (SDA), A5 (SCL), D2 (INT) | Medicion de aceleracion y giroscopio; calculo del angulo de escora (eje Y) via I2C                   |
| Servomotor 3001HB        | D6 (señal) / codigo usa D9  | Movimiento en sentido opuesto para corregir la escora; posicion central 90° (adrizado)              |
| LED de Estribor          | D7 (+ 330 Ω)                | Indicador visual de escora a estribor (roll > +20°)                                                 |
| LED de Babor             | D4 (+ 330 Ω)                | Indicador visual de escora a babor (roll < -20°)                                                    |

### 2.3 Diagrama de Estado (Maquina de Control)

```mermaid
stateDiagram-v2
    [*] --> ESTABLE

    ESTABLE --> EVALUAR : inicio del ciclo (10 ms)

    EVALUAR --> ESCORA_DER : roll > +20°
    EVALUAR --> ESCORA_IZQ : roll < -20°
    EVALUAR --> DENTRO_UMBRAL : -20° <= roll <= +20°

    ESCORA_DER --> CORREGIR_DER : activar servo sentido opuesto
    ESCORA_IZQ --> CORREGIR_IZQ : activar servo sentido opuesto

    CORREGIR_DER --> DENTRO_UMBRAL : roll vuelve al umbral admitido
    CORREGIR_IZQ --> DENTRO_UMBRAL : roll vuelve al umbral admitido

    DENTRO_UMBRAL --> DETENER : detener servo (pos = 90)
    DETENER --> EVALUAR : reiniciar ciclo de evaluacion

    note right of ESCORA_DER: Escora a estribor/derecha.<br/>LED estribor ON, servo opuesto.
    note right of ESCORA_IZQ: Escora a babor/izquierda.<br/>LED babor ON, servo opuesto.
```

## 3. Modelo Formal mediante Red de Petri del Sistema de Correccion de Adrizado de Veleros

La logica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $M_0$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6, p_7\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8\}$
* **Marcado inicial**: $M_0 = (1, 0, 0, 0, 0, 0, 0, 0)$, ubicando el unico token inicial en $p_0$ (`ESTABLE`).

Cada plaza representa un estado mutuamente excluyente del sistema y determina el patron exacto de salidas fisicas:

| Marcado | Plaza Activa | Estado del Sistema            | Servomotor             | LED Estribor (D7) | LED Babor (D4) |
| ------- | ------------ | ----------------------------- | ---------------------- | ----------------- | -------------- |
| $M_0$ | $p_0$      | `ESTABLE` (inicial)         | Posicion 90°          | OFF               | OFF            |
| $M_1$ | $p_1$      | `EVALUAR` (inclinacion)     | Mantener posicion      | OFF               | OFF            |
| $M_2$ | $p_2$      | `ESCORA_DER` (roll > +20°) | Activar opuesto        | ON                | OFF            |
| $M_3$ | $p_3$      | `ESCORA_IZQ` (roll < -20°) | Activar opuesto        | OFF               | ON             |
| $M_4$ | $p_4$      | `CORREGIR_DER`              | Mover servo opuesto    | ON                | OFF            |
| $M_5$ | $p_5$      | `CORREGIR_IZQ`              | Mover servo opuesto    | OFF               | ON             |
| $M_6$ | $p_6$      | `DENTRO_UMBRAL`             | Detener al estabilizar | OFF               | OFF            |
| $M_7$ | $p_7$      | `DETENER`                   | Servo detenido (90°)  | OFF               | OFF            |

### 3.2 Funciones de Entrada, Salida y Guardas de las Transiciones

| Transicion | Entrada $I(t)$ | Salida $O(t)$ | Guarda Logica / Temporal Asociada                          |
| ---------- | ---------------- | --------------- | ---------------------------------------------------------- |
| $t_0$    | $\{p_0\}$      | $\{p_1\}$     | Inicio del ciclo de evaluacion de inclinacion (cada 10 ms) |
| $t_1$    | $\{p_1\}$      | $\{p_2\}$     | $roll > +20$° (escora a derecha/estribor)               |
| $t_2$    | $\{p_1\}$      | $\{p_3\}$     | $roll < -20$° (escora a izquierda/babor)                |
| $t_3$    | $\{p_2\}$      | $\{p_4\}$     | Activar servomotor en sentido opuesto (derecha)            |
| $t_4$    | $\{p_3\}$      | $\{p_5\}$     | Activar servomotor en sentido opuesto (izquierda)          |
| $t_5$    | $\{p_4\}$      | $\{p_6\}$     | Inclinacion retorna al umbral admitido                     |
| $t_6$    | $\{p_5\}$      | $\{p_6\}$     | Inclinacion retorna al umbral admitido                     |
| $t_7$    | $\{p_6\}$      | $\{p_7\}$     | Detener servomotor (posicion 90°)                         |
| $t_8$    | $\{p_7\}$      | $\{p_1\}$     | Reiniciar ciclo de evaluacion                              |

### 3.3 Dinamica de Operacion y Analisis de Propiedades

Al energizarse, la red inicia en $M_0$ ($p_0$ marcada). Cada 10 ms se dispara $t_0$ llevando el token a $p_1$ (evaluar inclinacion). Desde $p_1$, si el angulo de escora supera +20°, $t_1$ transita a $p_2$ (escora a derecha), donde se enciende el LED de estribor y se activa el servomotor en sentido opuesto ($p_4$); si el angulo es menor a -20°, $t_2$ transita a $p_3$ (escora a izquierda), donde se enciende el LED de babor y se activa el servomotor en sentido opuesto ($p_5$). Cuando la inclinacion vuelve al umbral admitido, $t_5$ o $t_6$ llevan el token a $p_6$ (dentro de umbral), $t_7$ detiene el servomotor ($p_7$) y $t_8$ retorna a $p_1$ para iniciar un nuevo ciclo.

Respecto al analisis formal del modelo:

* **Conservacion y 1-seguridad**: dado que toda transicion $t_j \in T$ consume exactamente un token de su unica plaza de entrada y produce exactamente un token en su unica plaza de salida, la suma de marcas se mantiene invariante ($\sum_{i=0}^{7} \mu(p_i) = 1$). Por lo tanto, el modelo abstracto es estrictamente acotado y 1-seguro.
* **Exclusion mutua de estados**: al existir un unico token en circulacion, nunca pueden coexistir dos estados principales activos simultaneamente.
* **Ciclo de control**: el modelo retorna siempre a $p_1$ tras atender la correccion, por lo que el ciclo de control no se bloquea y se repite periodicamente cada 10 ms.

## 4. Implementacion de Firmware, Planificacion Temporal y Verificacion

### 4.1 Inicializacion Segura y Logica de Evaluacion

Durante `setup()`, el firmware abre el puerto serie a 9600 baudios, inicializa el bus I2C con `Wire.begin()`, inicializa el sensor con `mpu.initialize()`, adjunta el servomotor al pin de control (`myservo.attach(9)`), configura los pines de los LEDs (`lede = 7`, `ledb = 4`) como salidas y los apaga (`digitalWrite(..., LOW)`).

El nucleo de decision del programa se implementa en `loop()`, invocado ciclicamente cada 10 ms. La estructura de `loop()` materializa el orden exacto: lee los datos del MPU6050 (`mpu.getMotion6`), calcula `pitch` y `roll` mediante `atan2`, y segun el valor de `roll`: si supera +20° incrementa la posicion del servo, enciende el LED de estribor y apaga el de babor; si es menor a -20° decrementa la posicion del servo, enciende el LED de babor y apaga el de estribor; si esta entre ambos umbrales apaga ambos LEDs y fija el servo en posicion central (90°). Finalmente escribe la posicion en el servomotor (`myservo.write(pos)`) y espera 10 ms.

### 4.2 Metricas Temporales y Evidencias en Simulacion

El firmware opera con un ciclo de control de 10 ms. Cada ciclo realiza: lectura del MPU6050, calculo del angulo de escora, comparacion contra los umbrales +-20°, actualizacion del servomotor y los LEDs.

El tiempo de respuesta del sistema es determinista dentro de cada ciclo de 10 ms, lo que permite reaccionar rapidamente ante variaciones de la escora. No se realizo la simulacion en Tinkercad porque dicho aplicativo no contempla el sensor MPU6050.

### 4.3 Casos de Prueba y Verificacion de Bordes del Sensor

La siguiente tabla define los escenarios de verificacion que recorren los estados de escora a derecha, izquierda y dentro del umbral admitido:

| Caso de Prueba (roll)         | Servo              | LED Estribor (D7) | LED Babor (D4) | Estado Esperado                       |
| ----------------------------- | ------------------ | ----------------- | -------------- | ------------------------------------- |
| +25° (supera +20°)          | pos += 1 (opuesto) | ON                | OFF            | `ESCORA_DER` / `CORREGIR_DER`     |
| -25° (supera -20°)          | pos -= 1 (opuesto) | OFF               | ON             | `ESCORA_IZQ` / `CORREGIR_IZQ`     |
| 0° (dentro del umbral)       | pos = 90           | OFF               | OFF            | `DENTRO_UMBRAL`                     |
| +20° (borde superior exacto) | pos = 90           | OFF               | OFF            | `DENTRO_UMBRAL` (no es > +20)       |
| -20° (borde inferior exacto) | pos = 90           | OFF               | OFF            | `DENTRO_UMBRAL` (no es < -20)       |
| +20.1° (justo por encima)    | pos += 1           | ON                | OFF            | `ESCORA_DER`                        |
| -20.1° (justo por debajo)    | pos -= 1           | OFF               | ON             | `ESCORA_IZQ`                        |
| Transicion de +25° a +10°   | pos = 90           | OFF               | OFF            | `DENTRO_UMBRAL` (retorno al umbral) |

En el borde superior, un valor de roll = +20° se considera dentro del rango admitido (el servomotor se detiene), mientras que +20.1° dispara la correccion a estribor. De forma analoga, -20° se considera admitido y -20.1° dispara la correccion a babor.

### 4.4 Alcance Academico y Limitaciones del Prototipo

* **Ausencia de control PID**: el proyecto no contempla un sistema de control mediante PID o similar, en virtud de que su estudio y aplicacion excede el propósito de la materia; el control es por umbrales simples de activacion/desactivacion del servomotor.
* **Modelo teorico sin efectos acuosos**: no se toman en cuenta efectos reales de medios acuosos (aguas dulces o saladas), ni fuerzas de corrientes maritimas o de rios ni mareas.
* **Simulacion no realizada en Tinkercad**: el aplicativo no contempla el sensor MPU6050, por lo que no se pudo ejecutar la simulacion por software; solo se trazo el esquema de conexiones.
* **Estado estanco no garantizado**: al ser un modelo teorico no es requerido garantizar el estado estanco del sistema.
* **Lectura directa sin filtrado**: el angulo de escora se calcula directamente del sensor sin filtro de ruido ni compensacion de deriva del giroscopio.

## 5. Parametros Operativos

| Parametro                      | Valor                      | Unidad | Funcion                                                                |
| ------------------------------ | -------------------------- | ------ | ---------------------------------------------------------------------- |
| Umbral superior de inclinacion | +20                        | °     | Limite de activacion del servomotor (escora a estribor/derecha)        |
| Umbral inferior de inclinacion | -20                        | °     | Limite de activacion del servomotor (escora a babor/izquierda)         |
| Ciclo de lectura y control     | 10                         | ms     | Lectura MPU6050, evaluacion de umbrales, actualizacion de servo y LEDs |
| Sensor de inclinacion          | MPU6050                    | —     | Giroscopio + acelerometro, 6 DoF, interfaz I2C                         |
| Pin MPU6050 SDA                | A4                         | —     | Datos I2C del sensor                                                   |
| Pin MPU6050 SCL                | A5                         | —     | Reloj I2C del sensor                                                   |
| Pin MPU6050 INT                | D2                         | —     | Interrupcion del sensor                                                |
| Pin servomotor                 | D6 (esquema) / D9 (codigo) | —     | Senal de control del servomotor 3001HB                                 |
| LED de Estribor                | D7 (+ 330 Ω)              | —     | Indicador de escora > +20°                                            |
| LED de Babor                   | D4 (+ 330 Ω)              | —     | Indicador de escora < -20°                                            |
| Posicion central del servo     | 90                         | °     | Posicion neutra / embarcacion adrizada                                 |
| Fuente de alimentacion         | 9                          | V      | Bateria que alimenta al Arduino y componentes                          |

## 6. Anexo: Determinacion de la Orientacion

### 6.1 IMU y Grados de Libertad

La unidad de medida inercial (IMU) empleada esta formada por un chip de 9 grados de libertad (9DOF), capaz de medir nueve magnitudes independientes:

| Sensor       | Ejes | Grados de Libertad | Magnitud Medida                |
| ------------ | ---- | ------------------ | ------------------------------ |
| Acelerometro | 3    | 3DOF               | Aceleracion lineal (m/s² o g) |
| Giroscopio   | 3    | 3DOF               | Velocidad angular (°/seg)     |
| Magnetometro | 3    | 3DOF               | Campo magnetico (µT)          |

Para el control de correccion de adrizado del velero, solo se requieren dos rotaciones:

* **Roll (eje X)**: inclinación lateral, correspondiente a la escora de la embarcacion.
* **Pitch (eje Y)**: inclinación longitudinal.

Se prescinde del **Yaw (eje Z)**, que corresponde a la rotación sobre el eje vertical y no afecta directamente a la deteccion de escora en este modelo.

### 6.2 Pitch, Roll y Yaw

Los angulos de Euler definen la orientacion de un cuerpo rigido en el espacio tridimensional:

* **Pitch ($\theta$)**: rotacion alrededor del eje Y. Indica cuanto inclina la proa hacia arriba o hacia abajo.
* **Roll ($\phi$)**: rotacion alrededor del eje X. Indica cuanto inclina la embarcacion hacia estribor o babor (escora).
* **Yaw ($\psi$)**: rotacion alrededor del eje Z. Indica cuanto gira la embarcacion sobre su eje vertical (rumbo).

En este proyecto, el angulo de escora se corresponde directamente con el **Roll**.

### 6.3 Filtro Complementario (Descartado)

Los sensores inerciales presentan limitaciones complementarias:

* **Acelerometro**: no es fiable a corto plazo debido al ruido y a las aceleraciones lineales del movimiento.
* **Giroscopio**: presenta deriva (*drift*) a medio plazo, acumulando error en la integracion angular.

La solucion teorica consiste en combinar ambos sensores mediante un **filtro complementario**, el cual se comporta como:

* Filtro de paso alto para la senal del giroscopio (respuesta rapida a corto plazo).
* Filtro de paso bajo para la senal del acelerometro (estabilidad a medio y largo plazo).

La ecuacion del filtro complementario se expresa como:

$$
\text{angulo}_{filtrado} = \alpha \cdot (\text{angulo}_{previo} + \omega_{giroscopio} \cdot \Delta t) + (1 - \alpha) \cdot \text{angulo}_{acelerometro}
$$

donde:

* $\alpha$ es el coeficiente de fusion (típicamente $0.98$),
* $\omega_{giroscopio}$ es la velocidad angular medida,
* $\Delta t$ es el periodo de muestreo.

**Problema detectado en este proyecto**: una vez implementado, la variacion de los angulos no se produce de forma inmediata. Al pasar rapidamente de una inclinacion de $0^\circ$ a $90^\circ$, el incremento resulta progresivo (tarda del orden de segundos), lo cual no resulta util para el control de tiempo real del velero, donde se requiere una respuesta mas inmediata.

**Decisión**: se opto por utilizar **unicamente la senal del acelerometro** para determinar la inclinacion. Aunque este sensor se ve influenciado por movimientos y ruido, para el proposito del proyecto es suficiente y permite una respuesta mas rapida.

### 6.4 Formulas Finales (Solo Acelerometro)

Las formulas utilizadas para obtener el Pitch y el Roll a partir de los valores del acelerometro son:

$$
\text{pitch} = \text{atan2}\left(accel_X, \sqrt{accel_Y^2 + accel_Z^2}\right)
$$

$$
\text{roll} = \text{atan2}\left(accel_Y, \sqrt{accel_X^2 + accel_Z^2}\right)
$$

donde:

* $accel_X, accel_Y, accel_Z$ son las lecturas en bruto (RAW) del acelerometro en los ejes X, Y y Z respectivamente.
* $\text{atan2}(y, x)$ es la función tangente inversa de dos argumentos que devuelve el angulo en radianes, convertido luego a grados.

**Nota**: estos angulos varían en el rango de $-90^\circ$ a $+90^\circ$.

### 6.5 Implementacion en Código

A nivel de código, las formulas anteriores se representan de la siguiente forma:

```cpp
pitch = atan2(accelX, sqrt(accelY * accelY + accelZ * accelZ));
roll  = atan2(accelY, sqrt(accelX * accelX + accelZ * accelZ));
```

### 6.6 Librería del Sensor y Rangos Ajustables

La librería utilizada para el sensor de movimiento proporciona acceso al acelerometro, giroscopio y magnetometro. Los rangos de operacion ajustables son:

| Sensor       | Rangos Disponibles                                                                  | Valor por Defecto             |
| ------------ | ----------------------------------------------------------------------------------- | ----------------------------- |
| Acelerometro | $\pm 2\text{g} / \pm 4\text{g} / \pm 8\text{g} / \pm 16\text{g}$                  | $\pm 4\text{g}$             |
| Magnetometro | $\pm 4\text{G} / \pm 8\text{G} / \pm 12\text{G} / \pm 16\text{G}$                 | $\pm 4\text{G}$             |
| Giroscopio   | $\pm 245^\circ/\text{seg} / \pm 500^\circ/\text{seg} / \pm 2000^\circ/\text{seg}$ | $\pm 2000^\circ/\text{seg}$ |

### 6.7 Modificacion de la Librería para Valores RAW (Bruto)

La librería estandar expresa los valores del acelerometro en el Sistema Internacional (g's), del giroscopio en °/seg y del magnetometro en µT. Para aplicar las formulas de Seccion 6.4, se requieren los valores en bruto (RAW) de tipo entero de 16 bits.

Por ello, se modifico el archivo `LSM9DS1.cpp` de la librería, comentando la conversion a unidades internacionales y dejando la asignacion directa de los datos RAW.

#### 6.7.1 Acelerometro

```cpp
int LSM9DS1Class::readAcceleration(float& x, float& y, float& z)
{
  int16_t data[3];
  if (!readRegisters(LSM9DS1_ADDRESS, LSM9DS1_OUT_X_XL, (uint8_t*)data, sizeof(data))) {
    x = NAN;
    y = NAN;
    z = NAN;
    return 0;
  }
/* Esta parte es la que hay que comentar */
/*
  x = data[0] * 4.0 / 32768.0;
  y = data[1] * 4.0 / 32768.0;
  z = data[2] * 4.0 / 32768.0;
*/
/* Esta parte es la que hay que añadir */
  x = data[0];
  y = data[1];
  z = data[2];
  return 1;
}
```

#### 6.7.2 Giroscopio

```cpp
int LSM9DS1Class::readGyroscope(float& x, float& y, float& z)
{
  int16_t data[3];
  if (!readRegisters(LSM9DS1_ADDRESS, LSM9DS1_OUT_X_G, (uint8_t*)data, sizeof(data))) {
    x = NAN;
    y = NAN;
    z = NAN;
    return 0;
  }
/* Esta parte es la que hay que comentar */
/*
  x = data[0] * 2000.0 / 32768.0;
  y = data[1] * 2000.0 / 32768.0;
  z = data[2] * 2000.0 / 32768.0;
*/
/* Esta parte es la que hay que añadir */
  x = data[0];
  y = data[1];
  z = data[2];
  return 1;
}
```

#### 6.7.3 Magnetometro

```cpp
int LSM9DS1Class::readMagneticField(float& x, float& y, float& z)
{
  int16_t data[3];
  if (!readRegisters(LSM9DS1_ADDRESS_M, LSM9DS1_OUT_X_L_M, (uint8_t*)data, sizeof(data))) {
    x = NAN;
    y = NAN;
    z = NAN;
    return 0;
  }
/* Esta parte es la que hay que comentar */
/*
  x = data[0] * 4.0 * 100.0 / 32768.0;
  y = data[1] * 4.0 * 100.0 / 32768.0;
  z = data[2] * 4.0 * 100.0 / 32768.0;
*/
/* Esta parte es la que hay que añadir */
  x = data[0];
  y = data[1];
  z = data[2];
  return 1;
}
```
