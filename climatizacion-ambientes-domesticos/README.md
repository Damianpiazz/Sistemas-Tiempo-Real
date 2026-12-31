# Climatización Automática de Ambientes Domésticos

## 1. Especificación del Sistema

El proyecto **G1 — Climatización de ambientes** es un sistema embebido de supervision y control orientado a automatizar la temperatura y la humedad de un espacio residencial, implementado sobre una **Raspberry Pi 3** con **Raspbian OS** y Python. A diferencia de los entornos industriales, donde predominan PLC dedicados y exigencias de planta pesada, el ámbito doméstico admite arquitecturas basadas en computadoras de placa única de bajo costo, sensores digitales integrados y plataformas de mensajería para supervisión remota.

El trabajo distingue una **arquitectura integral propuesta** (capaz de comandar un equipo de aire acondicionado mediante señales infrarrojas con LIRC y protocolo NEC) de un **prototipo práctico implementado** sobre Raspberry Pi 3, acotado por restricciones de recursos, tiempos y costos: la lectura real del sensor DHT22, la configuración y supervisión remota vía Telegram y la señalización visual del estado térmico mediante dos LEDs.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer temperatura y humedad ambiente mediante un sensor **DHT22** conectado al GPIO 4, con resistencia *pull-up* de 220 Ω en la línea de datos. |
| RF2 | Solicitar al usuario, a través del bot de Telegram (`CoopeBot`), el valor de referencia deseado (temperatura en °C) y el intervalo de muestreo en segundos. |
| RF3 | Reportar en cada ciclo la temperatura y la humedad medidas, tanto por consola como por mensaje al chat de Telegram configurado. |
| RF4 | Señalizar el estado térmico comparando la temperatura medida contra la consigna: **LED rojo** (GPIO 17) si `T < V.R.` y **LED verde** (GPIO 27) en caso contrario, ambos con resistencia limitadora de 220 Ω. |
| RF5 | Permitir la detención remota del monitoreo: al detectar un mensaje nuevo en Telegram (por ejemplo `"Basta"`), interrumpir el bucle y apagar ambos LEDs. |
| RF6 | Ante fallo de lectura del sensor, informar el error por consola y Telegram sin interrumpir el ciclo de muestreo. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Seleccionar componentes de disponibilidad comercial, bajo costo y sencilla integración (librería `Adafruit_DHT`), propios del ámbito residencial y de las Smart Cities. |
| RNF2 | El período de muestreo debe ser configurable por el usuario en tiempo de ejecución (segundos), sin recompilar ni modificar el código. |
| RNF3 | Declarar explícitamente que el prototipo reemplaza funcionalmente a los LEDs Tx/Rx infrarrojos y al aire acondicionado de la arquitectura completa por una señalización binaria de dos colores. |
| RNF4 | Al finalizar la ejecución (detención remota o interrupción), dejar los actuadores en estado seguro: ambos LEDs apagados. |

## 2. Arquitectura y Diagrama en Bloques del Sistema

### 2.1 Estructura Funcional por Bloques

El sistema se organiza como un **lazo cerrado con supervisión remota**, donde la Raspberry Pi 3 cumple un rol funcional equivalente al de un PLC: compara de forma continua las variables medidas en la habitación contra la consigna establecida por el usuario y actúa en consecuencia. El flujo de información se organiza en tres caminos: **supervisión y consigna** (app ⇄ controlador), **actuación directa** (controlador → LEDs) y **realimentación** (DHT22 → controlador).

```mermaid
flowchart LR
    classDef entradas fill:#E3F2FD,stroke:#1565C0,stroke-width:2px,color:#0D47A1
    classDef control fill:#FFF8E1,stroke:#F9A825,stroke-width:2px,color:#3E2723
    classDef salidas fill:#E8F5E9,stroke:#2E7D32,stroke-width:2px,color:#1B5E20
    classDef externo fill:#F3E5F5,stroke:#6A1B9A,stroke-width:2px,stroke-dasharray:5 5,color:#4A148C

    subgraph ENTRADAS["🔌 Entradas y sensado"]
        direction TB
        DHT["🌡️ Sensor DHT22<br/>Temperatura y humedad<br/>GPIO 4 · pull-up 220 Ω"]:::entradas
        APP["📱 Aplicación móvil<br/>Telegram Bot (CoopeBot)<br/>Consigna · periodo · parada"]:::entradas
    end

    subgraph CONTROL["⚙️ Controlador — Raspberry Pi 3 (Raspbian)"]
        direction TB
        PY["🐍 Script Python<br/>Adafruit_DHT · gpiozero · requests"]
        LOGICA["🧠 Lógica de control<br/>Comparación T vs V.R.<br/>Ciclo con espera temporizada"]
        PY --> LOGICA
    end

    subgraph SALIDAS["🚨 Salidas y señalización"]
        direction TB
        LEDR["🔴 LED rojo<br/>GPIO 17 + 220 Ω<br/>T < V.R."]:::salidas
        LEDV["🟢 LED verde<br/>GPIO 27 + 220 Ω<br/>T ≥ V.R."]:::salidas
        REP["📡 Reporte Telegram<br/>T y H por ciclo"]:::salidas
    end

    AC["❄️ Aire acondicionado<br/>Control IR (LIRC · protocolo NEC)<br/>Fase proyectada — no incluida"]:::externo

    DHT -->|"Datos digitales"| LOGICA
    APP -->|"Consigna y periodo"| LOGICA
    LOGICA --> LEDR
    LOGICA --> LEDV
    LOGICA --> REP
    REP -.->|"Lecturas periódicas"| APP
    AC -.->|"Reemplaza a los LEDs<br/>en la fase completa"| LEDR
```

El diagrama agrupa los componentes según su función dentro del lazo y abstrae los detalles físicos del cableado. La línea punteada distingue la fase proyectada del sistema (actuación infrarroja sobre el aire acondicionado con LIRC/NEC), no incluida en el prototipo.

| Bloque | Tipo | Entrada(s) que recibe | Salida(s) que genera |
|--------|------|------------------------|----------------------|
| **Aplicación móvil** | Interfaz / Supervisión | Lecturas de temperatura y humedad desde el controlador | Consigna deseada, periodo de muestreo y comando de detención |
| **Raspberry Pi 3** | Controlador (rol de PLC) | Consigna (app) y mediciones digitales (DHT22) | Conmutación de LEDs por GPIO y reportes hacia la app |
| **Sensor DHT22** | Sensor de realimentación | Temperatura y humedad física del ambiente | Datos digitales hacia el controlador |
| **LEDs rojo / verde** | Señalización / Actuación simplificada | Señales GPIO del controlador | Estado térmico visible (falla de confort / confort) |
| **Aire acondicionado (proyectado)** | Elemento final de control | Pulsos IR bajo protocolo NEC (LIRC) | Flujo térmico y variación de humedad en la habitación |

### 2.2 Mapa de Conexión y Partición Hardware-Software

| Componente Hardware | Pin / Conexión | Detalle de circuito | Responsabilidad del Software (Python) |
|---------------------|----------------|---------------------|----------------------------------------|
| Sensor DHT22 | Alimentación `3.3 V` / `GND`; datos en **GPIO 4** (`DHT_PIN = 4`) | Pin NC sin conexión; *pull-up* de 220 Ω entre VCC y la línea de datos | Lectura con `Adafruit_DHT.read_retry(DHT22, 4)` |
| LED rojo | **GPIO 17** (`ledR = LED(17)`) | Serie con resistencia limitadora de 220 Ω hacia GND | `gpiozero.LED`; encendido cuando `T < V.R.` |
| LED verde | **GPIO 27** (`ledG = LED(27)`) | Serie con resistencia limitadora de 220 Ω hacia GND | `gpiozero.LED`; encendido cuando `T ≥ V.R.` |
| Interfaz de red | WiFi de la Raspberry Pi 3 | API HTTP de Telegram (`requests`) | Envío de reportes, consulta de `getUpdates` y captura de consigna/parada |

### 2.3 Diagrama de Estados del Ciclo de Control

El ciclo de vida del prototipo sigue la secuencia modelada formalmente en la Red de Petri de la sección 3: inicialización, carga de consigna, medición, comparación, actuación condicional, espera temporizada y reevaluación.

```mermaid
stateDiagram-v2
    [*] --> INICIO
    INICIO --> SET_VR : Sistema iniciado
    SET_VR --> MEDICION : Consigna confirmada
    MEDICION --> COMPARAR : Lectura DHT22 entregada
    COMPARAR --> SENAL : T ≠ V.R. (diferencia)
    COMPARAR --> CANCELAR : T = V.R. (coincidencia)
    SENAL --> CANCELAR : Señal emitida
    CANCELAR --> SET_VR : Usuario cancela o modifica
    CANCELAR --> SLEEP : Sin cancelación
    SLEEP --> CAMBIO : Transcurre el periodo (temporizada)
    CAMBIO --> MEDICION : Sin cambios en la consigna
    CAMBIO --> SET_VR : Usuario modificó la consigna
```

### 2.4 Secuencia de Interacción con Telegram

```mermaid
sequenceDiagram
    actor U as 👤 Usuario (Telegram)
    participant S as 🐍 Script (Raspberry Pi 3)
    participant T as ☁️ API de Telegram
    participant H as 🌡️ DHT22 / LEDs

    S->>T: sendMessage "¿Temperatura deseada? (°C)"
    U->>T: Responde "22"
    S->>T: getUpdates
    T-->>S: Consigna V.R. = 22
    S->>T: sendMessage "¿Tiempo de muestreo? (segundos)"
    U->>T: Responde "1"
    S->>T: getUpdates
    loop Cada ciclo
        S->>H: read_retry(DHT22, GPIO 4)
        H-->>S: Temperatura y humedad
        S->>T: sendMessage "Temperatura=… Humedad=…"
        S->>H: LED rojo o verde según T vs V.R.
        S->>T: getUpdates
        alt Mensaje nuevo (p. ej. "Basta")
            U->>T: Comando de detención
            T-->>S: Update nuevo detectado
            S->>H: Apaga ambos LEDs (estado seguro)
        end
    end
```

## 3. Modelo Formal mediante Red de Petri

Para validar la secuencia lógica y los estados de decisión del sistema antes de su implementación, se modeló el comportamiento completo mediante una **Red de Petri** (construida y simulada en HPSim). La red captura el ciclo completo desde la inicialización y carga de consignas hasta la medición, actuación condicional, posibilidad de cancelación, espera temporizada y reevaluación.

Formalmente, la Red de Petri se define como la 4-upla $C = (P, T, I, O)$ con marcado inicial $M_0 = (1, 0, 0, 0, 0, 0, 0, 0)$: al comenzar la ejecución existe un único *token* disponible en la plaza inicial `P0`.

### 3.1 Conjunto de Plazas ($P$)

| Plaza | Nombre en el modelo | Marcado inicial | Significado funcional |
|-------|---------------------|-----------------|------------------------|
| `P0` | `INICIO` | $1$ | Estado inicial del sistema al comenzar la ejecución |
| `P1` | `SET V.R.` | $0$ | Ingreso o actualización del valor de referencia deseado por el usuario |
| `P2` | `MEDICIÓN` | $0$ | Adquisición de temperatura y humedad actuales mediante el sensor DHT22 |
| `P3` | `¿V.A. = V.R.?` | $0$ | Evaluación comparativa entre el valor actual medido y el valor de referencia |
| `P4` | `SEÑAL` | $0$ | Estímulo de los actuadores para emitir la orden hacia el climatizador |
| `P5` | `¿CANCELAR?` | $0$ | Verificación de si el usuario desea anular o modificar el valor ingresado |
| `P6` | `SLEEP` | $0$ | Espera temporizada durante el intervalo definido por el usuario entre muestreos |
| `P7` | `¿CAMBIO?` | $0$ | Verificación posterior al reposo sobre si el usuario modificó la referencia |

### 3.2 Conjunto de Transiciones ($T$) y Funciones de Entrada/Salida

El conjunto de transiciones es $T = \{T0, T1, \ldots, T10\}$. La transición `T8` se representa como **transición temporizada** (rectángulo hueco) que modela el transcurso del tiempo de espera configurado para `SLEEP`.

| Transición | Entrada $I(T_j)$ | Salida $O(T_j)$ | Condición o evento que modela |
|------------|------------------|-----------------|--------------------------------|
| `T0` | $\{P0\}$ | $\{P1\}$ | Arranque del sistema hacia la carga inicial de referencia |
| `T1` | $\{P1\}$ | $\{P2\}$ | Valor de referencia confirmado; inicio de medición |
| `T2` | $\{P2\}$ | $\{P3\}$ | Lectura del sensor entregada al controlador para comparación |
| `T3` | $\{P3\}$ | $\{P4\}$ | Bifurcación por diferencia: el valor actual no coincide con la referencia ($V.A. \neq V.R.$) |
| `T4` | $\{P4\}$ | $\{P5\}$ | Señal enviada al equipo de climatización |
| `T5` | $\{P3\}$ | $\{P5\}$ | Bifurcación por coincidencia: el valor actual iguala a la referencia ($V.A. = V.R.$) |
| `T6` | $\{P5\}$ | $\{P1\}$ | El usuario decide cancelar o cambiar el valor de referencia ingresado |
| `T7` | $\{P5\}$ | $\{P6\}$ | Sin cancelación; el sistema pasa a estado de espera |
| `T8` | $\{P6\}$ | $\{P7\}$ | Transición temporizada: transcurre el tiempo de espera definido por el usuario |
| `T9` | $\{P7\}$ | $\{P2\}$ | Sin cambios en la referencia; inicia un nuevo ciclo de medición |
| `T10` | $\{P7\}$ | $\{P1\}$ | El usuario modificó el valor deseado; vuelve a configurar la referencia |

### 3.3 Dinámica de Operación y Análisis de Propiedades

La ejecución inicia con el *token* en `P0` (`INICIO`) y avanza inmediatamente por `T0` hacia `P1` (`SET V.R.`), donde el usuario fija la temperatura deseada. Al dispararse `T1`, el sistema entra en `P2` (`MEDICIÓN`), etapa en la que el DHT22 lee el ambiente y entrega los datos al controlador. En `P3` (`¿V.A. = V.R.?`) ocurre la primera bifurcación lógica: si el valor medido difiere de la referencia se dispara `T3` hacia `P4` (`SEÑAL`) antes de pasar a `P5`; si los valores coinciden, se evita la actuación y se avanza directamente por `T5` hacia `P5`.

Una vez en `P5` (`¿CANCELAR?`), el modelo contempla la interacción humana: si el usuario se arrepiente de la consigna, `T6` retorna el flujo a `P1`; en caso contrario, `T7` lleva el sistema a `P6` (`SLEEP`), donde permanece durante el tiempo determinado por el usuario hasta que la transición temporizada `T8` habilita `P7` (`¿CAMBIO?`). Finalmente, en `P7` el algoritmo comprueba si existió una nueva modificación de consigna: si la hubo, retorna por `T10` a `P1`; si no, reinicia el lazo de control por `T9` hacia `P2` (`MEDICIÓN`).

Respecto al análisis formal del modelo:

* **Conservación y 1-seguridad**: toda transición $T_j$ consume exactamente un token de su única plaza de entrada y produce exactamente un token en su única plaza de salida, por lo que la suma de marcas se mantiene invariante ($\sum_{i=0}^{7} \mu(p_i) = 1$). El modelo es estrictamente acotado y 1-seguro.
* **Exclusión mutua de estados**: al existir un único token en circulación, nunca pueden coexistir dos etapas activas simultáneamente.
* **Lazos y vivacidad**: los circuitos `P5 → P6 → P7 → P2` (ciclo de medición) y `P5 → P1`, `P7 → P1` (reconfiguración de consigna) garantizan que el sistema puede tanto sostener el lazo de control como reconfigurarse sin deadlock.

## 4. Implementación, Planificación Temporal y Verificación

### 4.1 Inicialización y Lógica de Control

El script `climatizacion.py` se ejecuta desde la terminal de Raspbian OS e implementa la partición hardware-software descrita en la sección 2.2. La versión actual del prototipo sigue la estructura del código documentado en el informe, con las siguientes mejoras de ingeniería:

* **Configuración por variables de entorno**: el token del bot y el `chat_id` se leen de `TELEGRAM_BOT_TOKEN` y `TELEGRAM_CHAT_ID`, evitando secretos embebidos en el código; el script falla de forma explícita y temprana si el token no está configurado.
* **Manejo robusto de errores**: las llamadas HTTP usan *timeout* y verificación de estado; la lectura del sensor se protege contra valores nulos (fallo del DHT22 → aviso sin cortar el ciclo) y la consigna/periodo se validan como numéricos antes de entrar al bucle.
* **Estado seguro**: un bloque `finally` garantiza que ambos LEDs queden apagados ante detención remota, error o interrupción.
* **Observabilidad**: salidas por consola mediante `logging` (timestamp, nivel y mensaje) además de los reportes por Telegram.

El núcleo de decisión conserva la lógica del informe: en cada iteración se lee el sensor, se reporta `Temperatura=…C Humedad=…%` y se aplica la regla de umbral sobre la temperatura — `float(temperature) < float(vr)` enciende el LED rojo y apaga el verde; en caso contrario enciende el verde y apaga el rojo. Al final de cada iteración se consulta `getUpdates` y, si aparece un mensaje nuevo respecto de la marca previa, se interrumpe el bucle (`break`) y se apagan los LEDs.

### 4.2 Planificación Temporal del Ciclo

El prototipo organiza su tiempo real mediante esperas explícitas por período, conforme al modelo `SLEEP` de la Red de Petri:

* **Configuración inicial**: el bot pregunta la consigna y aguarda una respuesta; el script espera un máximo de `10` segundos por cada captura antes de consultar `getUpdates`.
* **Ciclo de control**: cada iteración duerme `secs` segundos (período de muestreo definido por el usuario, p. ej. `1`), lee el sensor, reporta y actúa. El período nominal es el elegido por el usuario; cualquier desviación de la lectura sobre ese período refleja el *jitter* del sistema.
* **Detección de parada**: la consulta de `getUpdates` al final de cada iteración acota la latencia de detención remota a un período de muestreo.

### 4.3 Casos de Prueba y Verificación del Prototipo

| Caso de Prueba | Condición | Resultado Esperado |
|----------------|-----------|--------------------|
| Arranque sin token configurado | `TELEGRAM_BOT_TOKEN` ausente | Error explícito antes de tocar los GPIO |
| Consigna válida, sensor operativo | V.R. = 22 °C, período = 1 s | Reportes `Temperatura=…C Humedad=…%` en consola y Telegram cada ciclo |
| Temperatura por debajo de la consigna | `T < V.R.` | LED rojo encendido, LED verde apagado |
| Temperatura igual o superior a la consigna | `T ≥ V.R.` | LED verde encendido, LED rojo apagado |
| Fallo de lectura del sensor | `read_retry` devuelve `None` | Aviso por consola y Telegram; LEDs sin cambio; el ciclo continúa |
| Consigna no numérica | Respuesta `"abc"` al pedir V.R. | Error de validación con el texto recibido |
| Detención remota | Usuario envía `"Basta"` | Bucle interrumpido en la siguiente iteración; ambos LEDs apagados |

Las capturas de prueba incluidas en el informe acreditan dos escenarios de ejecución reales: en la terminal de Raspberry Pi, salidas sucesivas con lecturas como `Temperatura =25.6*C Humedad =51.8%`; y en la aplicación de Telegram (`CoopeBot`), siete lecturas consecutivas entre `24.1*C` y `24.2*C` (humedad entre `62.1%` y `62.2%`) hasta recibir el mensaje `"Basta"`, momento en el que finalizó el monitoreo.

### 4.4 Alcance Académico y Limitaciones del Prototipo

* **Señalización binaria en lugar de actuación real**: los LEDs rojo y verde reemplazan funcionalmente a los LEDs Tx/Rx infrarrojos y al aire acondicionado de la arquitectura completa; la fase final exige la librería **LIRC** y el **protocolo NEC** para emitir las órdenes al equipo climatizador.
* **Control exclusivo de temperatura**: aunque humedad y temperatura se reportan juntas, la decisión de actuación evalúa únicamente la temperatura frente a la consigna; el control activo de humedad queda fuera del prototipo.
* **Espera fija en la configuración**: la captura de consigna y periodo usa esperas de `10` segundos y una comparación de `getUpdates` completa; una solución más robusta reemplazaría la espera fija por un esquema que permita modificar la consigna dinámicamente sin detener el script.
* **Entorno dependiente de hardware**: las librerías `Adafruit_DHT` y `gpiozero` solo operan en Raspberry Pi con Raspbian; el script no es ejecutable en otras plataformas sin adaptar la capa de acceso a pines y sensor.
* **Suplantación del simulador**: al no contemplar TinkerCad proyectos con Raspberry Pi, el esquema físico se documentó con **Fritzing** y la validación se realizó sobre el prototipo real.

## 5. Parámetros Operativos

| Parámetro | Valor | Unidad | Función |
|-----------|-------|--------|---------|
| Período de muestreo | configurable (p. ej. `1`) | s | Intervalo entre ciclos de lectura, reporte y actuación definido por el usuario |
| Espera de respuesta en configuración | `10` | s | Tiempo máximo aguardado por la respuesta del usuario en Telegram |
| Sensor ambiental | DHT22 | — | Temperatura (termistor) y humedad (capacitivo); lectura con reintento |
| Pin de datos del sensor | GPIO 4 | — | Línea digital del DHT22 con *pull-up* de 220 Ω |
| LED rojo | GPIO 17 + 220 Ω | — | Confort térmico faltante (`T < V.R.`) |
| LED verde | GPIO 27 + 220 Ω | — | Confort térmico alcanzado (`T ≥ V.R.`) |
| Umbral de actuación | V.R. (consigna) | °C | Temperatura deseada enviada por el usuario vía Telegram |
| Interfaz de supervisión | Telegram API (`CoopeBot`) | — | Reportes periódicos, captura de consigna/periodo y comando de detención |
| Frecuencia de consulta de actualizaciones | 1 por ciclo | — | Detección de mensajes nuevos (modificación de consigna o parada) |