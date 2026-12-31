# Control de Temperatura y Luz

## 1. Especificacion del Sistema

El Sistema de Control de Temperatura y Luz es un sistema de automatización domótica diseñado para controlar de forma automática la temperatura y la iluminación de una habitación. El sistema monitorea la temperatura y humedad ambiente mediante un sensor DHT11 y detecta la presencia de personas mediante un sensor de movimiento PIR HC-SR501. Según las condiciones detectadas y un valor límite de temperatura ingresado por el usuario, el sistema acciona un enchufe inteligente Shelly Plug S para encender/apagar el aire acondicionado, y lámparas inteligentes LIFX para encender/apagar la luz. Los datos se envían a una computadora que funciona como servidor local (Node.js) y se visualizan en una página web desarrollada en React.js.

### 1.1 Requerimientos Funcionales

| ID | Requerimiento Funcional |
|----|-------------------------|
| RF1 | Leer la temperatura y humedad ambiente mediante el sensor DHT11 conectado al pin digital 8 del Arduino, utilizando el protocolo de comunicación 1-wire. |
| RF2 | Detectar movimiento de personas en la habitación mediante el sensor PIR HC-SR501 conectado al pin digital 2 del Arduino, con un alcance de hasta 7 metros mediante sensor infrarrojo. |
| RF3 | Encender automáticamente el aire acondicionado (mediante el enchufe inteligente Shelly Plug S) cuando la temperatura supere el valor límite ingresado por el usuario en la página web. |
| RF4 | Apagar automáticamente el aire acondicionado cuando la temperatura baje por debajo del valor límite ingresado por el usuario. |
| RF5 | Encender la luz de la habitación (mediante la lámpara inteligente LIFX Wifi E26) cuando se detecte movimiento a través del sensor PIR. |
| RF6 | Apagar la luz de la habitación cuando no haya movimiento detectado a través del sensor PIR. |
| RF7 | Mostrar una alerta en la página web cuando se supere el valor límite de temperatura o humedad ingresado por el usuario, la cual emitirá un sonido al superarse dicho valor. |
| RF8 | Transmitir los datos de temperatura, humedad y movimiento desde el Arduino a una computadora mediante comunicación serial USB a 9600 baudios, y exponerlos a través de un servidor local Node.js mediante peticiones HTTP GET. |
| RF9 | Visualizar los datos en una página web React.js que consulta al servidor cada 5 minutos (temperatura y humedad) y cada 1 minuto (movimiento), renderizando los resultados y permitiendo ingresar valores límite de temperatura y humedad. |

### 1.2 Requerimientos No Funcionales

| ID | Requerimiento No Funcional |
|----|----------------------------|
| RNF1 | Comunicación serial a 9600 baudios entre el Arduino y la computadora para el envío de datos de los sensores (temperatura, humedad y movimiento). |
| RNF2 | Prioridad al ahorro energético y económico mediante el encendido/apagado automático del aire acondicionado y las luces solo cuando sea necesario, evitando que queden dispositivos encendidos sin personas en la habitación. |
| RNF3 | Declarar explícitamente que el sensor DHT11 utiliza el protocolo 1-wire, presenta tamaño reducido, bajo consumo y capacidad de transmitir la señal hasta 20 metros de distancia. |
| RNF4 | La comunicación entre el servidor y los dispositivos inteligentes (Shelly y LIFX) se realiza mediante llamadas HTTP usando sus APIs abiertas (RPC Protocol Shelly y LIFX API). |
| RNF5 | Utilizar Arduino UNO como microcontrolador dado que no se requiere mucho procesamiento, sin necesidad de Raspberry o PLC. |
| RNF6 | Almacenar los datos del sensor de temperatura y movimiento en dos variables del servidor, consultables mediante petición GET al protocolo HTTP. |

## 2. Arquitectura y Diagrama en Bloques del Sistema

### 2.1 Estructura Funcional por Bloques

El sistema se organiza en tres grandes etapas siguiendo el flujo de izquierda a derecha: **Entradas → Controlador → Salidas**.

```mermaid
flowchart LR
    classDef default fill:#ffffff,stroke:#333333,stroke-width:1.5px,color:#000000;
    classDef mcu fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px,color:#000000;
    classDef dashed fill:#ffffff,stroke:#333333,stroke-width:1.5px,stroke-dasharray: 5 5,color:#000000;

    %% Entradas (Izquierda)
    subgraph Entradas [" "]
        direction TB
        DHT["Sensor DHT11<br/>temperatura y humedad<br/>pin digital 8"]
        PIR["Sensor PIR HC-SR501<br/>deteccion de movimiento<br/>pin digital 2"]
    end

    %% Microcontrolador (Centro)
    subgraph MCU ["Controlador<br/>Arduino UNO"]
        direction TB
        SERIAL["Comunicacion serie<br/>USB a 9600 baudios<br/>envio de datos de sensores"]
    end

    %% Servidor / Pagina web (Centro-Derecha)
    subgraph Servidor ["Computadora / Servidor Local"]
        direction TB
        NODE["Servidor Node.js<br/>lectura por puerto USB<br/>almacenamiento en variables<br/>peticiones HTTP GET"]
        REACT["Pagina web React.js<br/>consulta cada 5 min (temp/hum)<br/>consulta cada 1 min (mov)<br/>ingreso de valores limite"]
    end

    %% Salidas (Derecha)
    subgraph Salidas [" "]
        direction TB
        SHELLY["Enchufe inteligente<br/>Shelly Plug S<br/>control del aire acondicionado<br/>API abierta HTTP"]:::dashed
        LIFX["Lampara inteligente<br/>LIFX Wifi E26<br/>control de la luz<br/>API abierta HTTP"]:::dashed
    end

    %% Conexiones Entradas -> MCU
    DHT --> MCU
    PIR --> MCU

    %% Conexiones MCU -> Servidor
    MCU -->|"USB"| NODE

    %% Conexiones Servidor
    NODE --> REACT
    NODE -->|"HTTP / WiFi"| SHELLY
    NODE -->|"HTTP / WiFi"| LIFX

    style Entradas fill:none,stroke:none
    style Salidas fill:none,stroke:none
    style MCU fill:#f4f8fb,stroke:#1f4e79,stroke-width:2px
```

El diagrama agrupa los componentes según su función dentro del sistema y abstrae los detalles físicos de cada cable. Las comunicaciones WiFi hacia los dispositivos inteligentes son lógicas, gestionadas por el servidor local mediante sus APIs abiertas.

### Circuito en Tinkercad

*Circuito simulado en Tinkercad: Arduino UNO, sensor de movimiento PIR con una resistencia de 220 Ω y sensor de temperatura TMP (substituto del DHT11 no disponible en Tinkercad). La comunicación serial con Node.js, el servidor local y la página web React.js se describen a nivel lógico y no se incluyen en la simulación de Tinkercad.*

### 2.1.1 Bloque izquierdo: Entradas y alimentacion

| Componente | Detalle |
|------------|---------|
| Sensor de temperatura y humedad DHT11 | Mide la temperatura y humedad ambiente; protocolo 1-wire; pin digital **8**; tamaño reducido, bajo consumo, transmisión de señal hasta 20 metros |
| Sensor de movimiento PIR HC-SR501 | Detecta movimientos de personas mediante sensor infrarrojo; alcance hasta 7 metros; pin digital **2** |
| Alimentación | Arduino alimentado por USB desde la computadora |

### 2.1.2 Bloque central: Controlador (Arduino UNO)

| Sub-bloque | Detalle |
|------------|---------|
| Lectura de sensores DHT11 y PIR | Lectura de temperatura, humedad y estado de movimiento. El DHT11 requiere un tiempo entre medidas; el código espera 4000 ms entre lecturas |
| Microcontrolador Arduino UNO | Procesa las lecturas de sensores y las envía por comunicación serial a la computadora |
| Comunicación serie | Puerto USB a 9600 baudios (`Serial.begin(9600)`); envía datos con formato `humedad:xx,temperatura:xx` y mensajes de sensor activado/parado |

### 2.1.3 Bloque derecho: Salidas, actuadores e interfaz de usuario (HMI)

| Salida | Pin / Interfaz | Función y comportamiento |
|--------|----------------|--------------------------|
| LED (simulación) | Pin digital **13** | En Tinkercad, LED que se enciende al detectar movimiento y se apaga cuando cesa el movimiento |
| Enchufe inteligente Shelly Plug S | WiFi / API HTTP | Controla el encendido/apagado del aire acondicionado; 2500 W máx.; API abierta RPC |
| Lámpara inteligente LIFX Wifi E26 | WiFi / API HTTP | Controla el encendido/apagado de la luz de la habitación; API abierta HTTP |
| Servidor local Node.js | Puerto USB / HTTP | Lee los datos del Arduino por serial, los almacena en dos variables y los expone mediante peticiones HTTP GET |
| Página web React.js | HTTP | Consulta al servidor cada 5 min (temperatura/humedad) y cada 1 min (movimiento); renderiza resultados y permite ingresar valores límite |

### 2.1.4 Notas al pie

1. **Sensor en simulación:** en Tinkercad no se encontró el sensor DHT11, por lo que se utilizó un sensor de temperatura TMP como substituto. Además, se usó una sola resistencia de 220 Ω para el sensor PIR, dado que el DHT11 posee una resistencia integrada.
2. **Comunicación cableada:** el Arduino se conecta a la computadora mediante cable USB por conveniencia y para evitar las desventajas de la comunicación inalámbrica (duración de batería).
3. **Dispositivos inteligentes:** el enchufe Shelly Plug S y la lámpara LIFX se eligen por sus APIs abiertas y disponibilidad en el país; se podría usar cualquier modelo equivalente de cada marca.

### 2.2 Mapa de Conexionado y Particion Hardware-Software

| Componente Hardware | Pin / Interfaz | Responsabilidad del Software (Firmware) |
|---------------------|----------------|-----------------------------------------|
| Sensor DHT11 | Pin digital 8 | Lectura de temperatura y humedad mediante protocolo 1-wire (`dht.readHumidity()`, `dht.readTemperature()`) |
| Sensor PIR HC-SR501 | Pin digital 2 | Lectura digital de movimiento (`digitalRead`); detección de flanco para encendido/apagado de LED |
| LED | Pin digital 13 | Indicación visual de detección de movimiento en la simulación de Tinkercad |
| Arduino UNO | CPU / USB | Ejecución del bucle principal, lectura de sensores cada 4000 ms y envío por puerto serie a 9600 baudios |
| Computadora / Servidor local | Puerto USB / HTTP | Servidor Node.js que lee el puerto serial, almacena datos en variables y los expone mediante peticiones HTTP GET |
| Enchufe Shelly Plug S | WiFi / API HTTP | Encendido/apagado del aire acondicionado según el valor límite de temperatura |
| Lámpara LIFX Wifi E26 | WiFi / API HTTP | Encendido/apagado de la luz según detección de movimiento |
| Página web React.js | HTTP | Consulta al servidor cada 5 min (temperatura/humedad) y cada 1 min (movimiento); renderizado y alertas por valor límite |

### 2.3 Diagrama de Estado (Logica de Control)

```mermaid
stateDiagram-v2
    [*] --> P0

    P0 --> P1 : peticion al servidor para aire acondicionado
    P0 --> P5 : peticion al servidor para luz

    P1 --> P3 : aire apagado y temperatura mayor al valor ingresado
    P1 --> P0 : aire apagado y temperatura menor al valor ingresado
    P3 --> P0 : encendido del aire (t6)

    P1 --> P4 : aire prendido y temperatura menor al valor ingresado
    P4 --> P0 : apagado del aire (t5)
    P1 --> P0 : aire prendido y temperatura mayor al valor ingresado (t3)

    P5 --> P7 : luz apagada y hay movimiento
    P5 --> P0 : luz apagada y no hay movimiento
    P7 --> P0 : encendido de la luz (t12)

    P5 --> P8 : luz prendida y no hay movimiento
    P8 --> P0 : apagado de la luz (t13)
    P5 --> P0 : luz prendida y hay movimiento (t10)

    note right of P1
        p1: estado del aire acondicionado
        p2: temperatura mayor al valor ingresado
    end note

    note right of P5
        p5: estado de la luz
        p6: valor de movimiento
    end note
```

## 3. Modelo Formal mediante Red de Petri del Control de Temperatura y Luz

La lógica de control del sistema se modela formalmente mediante una Red de Petri de estados con guardas, compuesta por 9 plazas y 14 transiciones.

### 3.1 Conjuntos Formales y Significado de las Plazas

La estructura formal del modelo se define como $C = (P, T, I, O)$ con marcado inicial $n$:

* **Conjunto de plazas**: $P = \{p_0, p_1, p_2, p_3, p_4, p_5, p_6, p_7, p_8\}$
* **Conjunto de transiciones**: $T = \{t_0, t_1, t_2, t_3, t_4, t_5, t_6, t_7, t_8, t_9, t_{10}, t_{11}, t_{12}, t_{13}\}$
* **Marcado inicial**: $n = (1, 0, 0, 0, 0, 0, 0, 0, 0)`, ubicando el único token inicial en $p_0$.

Cada plaza representa una etapa del ciclo de control:

| Marcado | Plaza Activa | Estado del Sistema | Sensores y Actuadores |
|---------|--------------|--------------------|-----------------------|
| $n_0$ | $p_0$ | Entrada de petición al servidor | Lectura de valores solicitados para aire acondicionado o luz |
| $n_1$ | $p_1$ | Estado del aire acondicionado | $p_1$ representa si el aire está encendido o apagado |
| $n_2$ | $p_2$ | Temperatura mayor al valor ingresado | $p_2$ representa si la temperatura supera el límite del usuario |
| $n_3$ | $p_3$ | Aire encendido | Se aplica el encendido del aire acondicionado |
| $n_4$ | $p_4$ | Aire apagado | Se aplica el apagado del aire acondicionado |
| $n_5$ | $p_5$ | Estado de la luz | $p_5$ representa si la luz está encendida o apagada |
| $n_6$ | $p_6$ | Valor de movimiento | $p_6$ representa si hay movimiento o no |
| $n_7$ | $p_7$ | Luz encendida | Se aplica el encendido de la luz |
| $n_8$ | $p_8$ | Luz apagada | Se aplica el apagado de la luz |

### 3.2 Funciones de Entrada, Salida y Guardas de las 14 Transiciones

| Transición | Entrada $I(t)$ | Salida $O(t)$ | Guarda Lógica / Temporal Asociada |
|------------|----------------|---------------|-----------------------------------|
| $t_0$ | $\{p_0\}$ | $\{p_1, p_2\}$ | Ingreso de valores solicitados al servidor |
| $t_1$ | $\{p_1, p_2\}$ | $\{p_3\}$ | Aire apagado y temperatura mayor al valor ingresado |
| $t_2$ | $\{p_1, p_2\}$ | $\{p_0\}$ | Aire apagado y temperatura menor al valor ingresado; realimentación |
| $t_3$ | $\{p_1, p_2\}$ | $\{p_0\}$ | Aire prendido y temperatura mayor al valor ingresado; realimentación |
| $t_4$ | $\{p_1, p_2\}$ | $\{p_4\}$ | Aire prendido y temperatura menor al valor ingresado |
| $t_5$ | $\{p_4\}$ | $\{p_0\}$ | Apagado del aire; realimentación al sistema |
| $t_6$ | $\{p_3\}$ | $\{p_0\}$ | Encendido del aire; realimentación al sistema |
| $t_7$ | $\{p_0\}$ | $\{p_5, p_6\}$ | Ingreso de valores solicitados para el sistema de luz |
| $t_8$ | $\{p_5, p_6\}$ | $\{p_7\}$ | Luz apagada y hay movimiento |
| $t_9$ | $\{p_5, p_6\}$ | $\{p_0\}$ | Luz apagada y no hay movimiento; realimentación |
| $t_{10}$ | $\{p_5, p_6\}$ | $\{p_0\}$ | Luz prendida y hay movimiento; realimentación |
| $t_{11}$ | $\{p_5, p_6\}$ | $\{p_8\}$ | Luz prendida y no hay movimiento |
| $t_{12}$ | $\{p_7\}$ | $\{p_0\}$ | Encendido de la luz; realimentación al sistema |
| $t_{13}$ | $\{p_8\}$ | $\{p_0\}$ | Apagado de la luz; realimentación al sistema |

### 3.3 Dinámica de Operación y Análisis de Propiedades

Al iniciarse el sistema, la red está en $n_0$ ($p_0$ marcada). La transición $t_0$ lee los valores solicitados y distribuye el token a $p_1$ y $p_2$ (sistema de aire acondicionado) o a $p_5$ y $p_6$ (sistema de luz), ya que las peticiones llegan una a la vez.

Para el aire acondicionado: si el aire está apagado y la temperatura es mayor al valor ingresado, se dispara $t_1$ hacia $p_3$ (encendido). Si el aire está apagado y la temperatura es menor, $t_2$ retorna a $p_0$. Si el aire está prendido y la temperatura es menor, $t_4$ hacia $p_4$ (apagado). Si el aire está prendido y la temperatura es mayor, $t_3$ retorna a $p_0$.

Para la luz: si la luz está apagada y hay movimiento, $t_8$ hacia $p_7$ (encendido). Si está apagada y no hay movimiento, $t_9$ retorna a $p_0$. Si está prendida y no hay movimiento, $t_{11}$ hacia $p_8$ (apagado). Si está prendida y hay movimiento, $t_{10}$ retorna a $p_0$.

Respecto al análisis formal del modelo:

* **Evolución del marcado**: cada transición transfiere el token entre plazas siguiendo las entradas y salidas definidas, modelando el ciclo de control del aire acondicionado y la luz.
* **Exclusión de solicitudes concurrentes**: las peticiones para el sistema de aire y para el sistema de luz se realizan en distintos momentos, por lo que llegan una a la vez al servidor.
* **Ciclo de operación**: el sistema opera en un ciclo continuo de consulta al servidor, sin estado de bloqueo permanente; tras cada acción (encendido o apagado) se retorna al estado inicial $p_0$ para una nueva petición.

## 4. Implementación de Firmware, Planificación Temporal y Verificación

### 4.1 Inicialización Segura y Lógica de Evaluación

Durante `setup()`, el firmware inicia la comunicación serie a 9600 baudios (`Serial.begin(9600)`), inicializa el sensor DHT (`dht.begin()`), configura el pin 13 (LED) como salida y el pin 2 (PIR) como entrada.

El núcleo de decisión del programa se implementa en `loop()`. En cada ciclo se lee el sensor PIR (`digitalRead` del pin 2): si hay movimiento, enciende el LED (pin 13) e imprime "Sensor activado"; si no hay movimiento, apaga el LED e imprime "Sensor parado". Luego, espera 4000 ms entre medidas del DHT11, lee humedad y temperatura (`dht.readHumidity()`, `dht.readTemperature()`), verifica que no haya error (`isnan`) e imprime por serial: `humedad:xx,temperatura:xx`.

### 4.2 Métricas Temporales y Evidencias en Simulación

El firmware espera 4000 ms entre lecturas del DHT11 y lee el PIR en cada ciclo. Los resultados por consola muestran lecturas como `humedad:48.00,temperatura:24.20`, obtenidas con la estufa de la habitación prendida. El sensor PIR genera eventos de activación y paro con mensaje por consola.

### 4.3 Casos de Prueba y Verificación de Bordes

La siguiente tabla define los escenarios de verificación que recorren las condiciones de encendido y apagado del aire acondicionado y la luz:

| Caso de Prueba | Aire Acondicionado | Luz | Estado Esperado |
|----------------|--------------------|-----|-----------------|
| Temperatura mayor al valor ingresado, aire apagado | Enciende | — | $p_3$, luego realimentación a $p_0$ ($t_6$) |
| Temperatura menor al valor ingresado, aire prendido | Apaga | — | $p_4$, luego realimentación a $p_0$ ($t_5$) |
| Temperatura menor al valor ingresado, aire apagado | No cambia | — | Realimentación directa a $p_0$ ($t_2$) |
| Temperatura mayor al valor ingresado, aire prendido | No cambia | — | Realimentación directa a $p_0$ ($t_3$) |
| Hay movimiento, luz apagada | — | Enciende | $p_7$, luego realimentación a $p_0$ ($t_{12}$) |
| No hay movimiento, luz prendida | — | Apaga | $p_8$, luego realimentación a $p_0$ ($t_{13}$) |
| No hay movimiento, luz apagada | — | No cambia | Realimentación directa a $p_0$ ($t_9$) |
| Hay movimiento, luz prendida | — | No cambia | Realimentación directa a $p_0$ ($t_{10}$) |

### 4.4 Alcance Académico y Limitaciones del Prototipo

* **Sensor DHT11 simulado:** en Tinkercad no se encontró el sensor DHT11, por lo que se utilizó un sensor de temperatura TMP como substituto; no hay acondicionamiento de señales reales ni sensores físicos certificados.
* **Simulación por software limitada:** la simulación de Tinkercad utiliza Arduino UNO, PIR con resistencia de 220 Ω y sensor TMP; no incluye la comunicación serial con Node.js ni la página web React.js.
* **Control remoto mediante APIs:** el enchufe Shelly Plug S y la lámpara LIFX se controlan mediante llamadas HTTP a sus APIs abiertas; su disponibilidad física y configuración de red no se validan en la simulación.
* **Tiempo de lectura del DHT11:** el firmware espera 4000 ms entre lecturas del DHT11, lo que impone un periodo mínimo de actualización de la temperatura y humedad.

## 5. Parámetros Operativos

| Parámetro | Valor | Unidad | Función |
|-----------|-------|--------|---------|
| Pin sensor DHT11 | 8 | — | Lectura de temperatura y humedad (protocolo 1-wire) |
| Pin sensor PIR | 2 | — | Detección de movimiento (entrada digital) |
| Pin LED (simulación) | 13 | — | Indicación visual de movimiento en Tinkercad |
| Baud rate serial | 9600 | bps | Comunicación entre Arduino y computadora |
| Intervalo entre lecturas DHT11 | 4000 | ms | Tiempo de espera entre medidas de temperatura y humedad |
| Alcance sensor PIR | hasta 7 | metros | Distancia máxima de detección de movimiento |
| Transmisión señal DHT11 | hasta 20 | metros | Distancia máxima de transmisión del sensor DHT11 |
| Potencia máxima Shelly Plug S | 2500 | W | Potencia máxima soportada por el enchufe inteligente |
| Consulta servidor (temperatura/humedad) | 5 | min | Periodo de peticiones GET de la página web React.js |
| Consulta servidor (movimiento) | 1 | min | Periodo de peticiones GET de la página web React.js |
| Protocolo servidor-dispositivos | HTTP | — | Comunicación con Shelly y LIFX mediante APIs abiertas |

## 6. Especificación Técnica de APIs de Dispositivos Inteligentes

### 6.1 LIFX HTTP API — Control de Lámpara Inteligente LIFX Wifi E26

La lámpara inteligente LIFX Wifi E26 se controla mediante la **LIFX HTTP API**, una interfaz de estilo REST diseñada para mensajería de dispositivos físicos a través de peticiones HTTP. Todas las respuestas se devuelven en formato JSON y el intercambio de datos requiere el encabezado `Content-Type: application/json`.

#### 6.1.1 Parámetros de Autenticación y Seguridad

| Parámetro | Ubicación | Descripción |
|-----------|-----------|-------------|
| `Authorization` | Header HTTP | Token de acceso Bearer para autenticación contra la API de LIFX |
| `Content-Type` | Header HTTP | Debe ser `application/json` cuando se envía cuerpo JSON |
| `CORS` | Configuración del servidor | Soportado para consumo desde aplicaciones web cliente |

#### 6.1.2 Endpoints Principales

| Endpoint | Método | Descripción |
|----------|--------|-------------|
| `/lights/id` | GET | Obtiene el estado actual de una lámpara específica |
| `/lights/id/state` | POST | Envía comandos de cambio de estado (encendido, color, brillo) |
| `/lights/all/state` | POST | Envía comandos de cambio de estado a todas las lámparas |

#### 6.1.3 Ejemplo de Petición de Cambio de Estado (Encendido/Apagado)

```http
POST https://api.lifx.com/v1/lights/id/state
Authorization: Bearer <TOKEN_DE_ACCESO>
Content-Type: application/json

{
  "power": "on",
  "color": "white",
  "brightness": 1.0,
  "duration": 0
}
```

#### 6.1.4 Códigos de Estado HTTP Soportados

| Código | Significado | Acción Requerida |
|--------|-------------|------------------|
| `200` | OK | Petición procesada correctamente |
| `207` | Multi-Status | Parcialmente exitoso; revisar cuerpo de respuesta |
| `401` | Unauthorized | Token inválido o ausente |
| `404` | Not Found | Dispositivo no encontrado |
| `429` | Too Many Requests | Límite de velocidad excedido |
| `500` | Internal Server Error | Error interno del servicio LIFX |

#### 6.1.5 Consideraciones de CORS

La API soporta Cross-Origin Resource Sharing (CORS), permitiendo peticiones desde aplicaciones web cliente (React.js). Se debe tener especial cuidado para no filtrar tokens de acceso en el frontend cuando se utilice CORS.

---

### 6.2 Shelly JSON-RPC 2.0 — Control de Enchufe Inteligente Shelly Plug S

El enchufe inteligente Shelly Plug S se controla mediante **JSON-RPC 2.0**, un protocolo de llamadas a procedimiento remoto simétrico soportado por Shelly OS. Ambos pares (cliente y dispositivo) pueden invocar métodos y notificar eventos.

#### 6.2.1 Estructura de Frames de Comunicación

Existen tres tipos de frames en la comunicación entre el servidor local y el dispositivo Shelly:

##### 6.2.1.1 Request Frame (Solicitud)

El frame de solicitud es un objeto JSON con los siguientes atributos:

| Propiedad | Tipo | Descripción | Requerido |
|-----------|------|-------------|-----------|
| `jsonrpc` | string | Versión del protocolo ("2.0"). Puede omitirse | Opcional |
| `id` | number \| string | Identificador único para hacer match con la respuesta | Requerido |
| `src` | string | Nombre del origen de la petición | Requerido |
| `method` | string | Nombre del procedimiento a invocar (ej. `Switch.Set`) | Requerido |
| `params` | object | Parámetros del método | Opcional |

**Ejemplo 1 — Invocación de `Switch.GetConfig`:**

```json
{
   "jsonrpc": "2.0",
   "id": 1,
   "src": "user_1",
   "method": "Switch.GetConfig",
   "params": {
      "id": 2
   }
}
```

**Ejemplo 2 — Invocación de `Switch.Set`:**

```json
{
   "id": 2,
   "src": "user_1",
   "method": "Switch.Set",
   "params": {
     "id": 1,
     "on": true
   }
}
```

##### 6.2.1.2 Response Frame (Respuesta)

El frame de respuesta es un objeto JSON con los siguientes atributos:

| Propiedad | Tipo | Descripción |
|-----------|------|-------------|
| `id` | number \| string | Id de la comunicación |
| `src` | string | Nombre del origen de la respuesta |
| `dst` | string | Nombre del destino (origen de la petición) |
| `result` | object | Resultado del procedimiento si fue exitoso. Mutuamente excluyente con `error` |
| `error` | object | Descripción del error si la petición falló. Mutuamente excluyente con `result` |

**Ejemplo 1 — Respuesta exitosa:**

```json
{
   "id": 2,
   "src": "shellypro4pm-f008d1d8b8b8",
   "dst": "user_1",
   "result": {
      "was_on": false
   }
}
```

**Ejemplo 2 — Respuesta con error:**

```json
{
   "id": 1,
   "src": "shellypro4pm-f008d1d8b8b8",
   "dst": "user_1",
   "error": {
      "code": -105,
      "message": "Bad id=12"
   }
}
```

##### 6.2.1.3 Notification Frame (Notificación)

El frame de notificación es similar a una petición pero no espera respuesta. Contiene:

| Propiedad | Tipo | Descripción | Requerido |
|-----------|------|-------------|-----------|
| `src` | string | Origen de la respuesta | Requerido |
| `dst` | string | Destino de la notificación | Requerido |
| `method` | string | Método invocado | Requerido |
| `params` | object | Parámetros de la notificación | Requerido |

**Ejemplo — Notificación de cambio de estado:**

```json
{
   "src": "shellypro4pm-f008d1d8b8b8",
   "dst": "user_1",
   "method": "NotifyStatus",
   "params": {
      "ts": 1623243781.01,
      "switch:3": {
         "id": 3,
         "aenergy": {
            "by_minute": [0, 0.015, 0],
            "minute_ts": 1623243779,
            "total": 0.037
         }
      }
   }
}
```

#### 6.2.2 Espacios de Nombres y Métodos del Shelly

| Namespace | Descripción | Métodos Ejemplo |
|-----------|-------------|-----------------|
| `Shelly` | Gestión del sistema, configuración y estado | `Shelly.FactoryReset`, `Shelly.ResetWiFiConfig`, `Shelly.ListTimezones` |
| `Switch` | Componente de salida de potencia discreta (relé) | `Switch.Set`, `Switch.GetConfig` |

#### 6.2.3 Flujo de Control del Aire Acondicionado

1. El servidor local (Node.js) recibe la decisión de control desde el Arduino vía serial (temperatura vs. valor límite).
2. El servidor construye un `request frame` JSON-RPC 2.0 con `method: "Switch.Set"` y `params: {"id": 1, "on": true/false}`.
3. El servidor envía la petición por HTTP/WiFi al Shelly Plug S.
4. El Shelly responde con un `response frame` confirmando `was_on`.
5. El servidor actualiza su variable de estado y expone el resultado mediante HTTP GET a la página web React.js.

---

### 6.3 Integración Servidor Local → Dispositivos Inteligentes

El servidor local Node.js actúa como pasarela entre el Arduino (puerto serial USB a 9600 baudios) y los dispositivos inteligentes (HTTP/WiFi):

```
Arduino UNO ──(Serial 9600 bps)──▶ Node.js ──(HTTP JSON)──▶ Shelly Plug S / LIFX
```

| Capa | Protocolo | Puerto / Medio | Responsabilidad |
|------|-----------|----------------|-----------------|
| Arduino → Servidor | Serial ASCII | USB / 9600 bps | Envío de `humedad:XX,temperatura:XX` y eventos PIR |
| Servidor → Shelly | JSON-RPC 2.0 sobre HTTP | WiFi LAN | Encendido/apagado de aire acondicionado (`Switch.Set`) |
| Servidor → LIFX | REST sobre HTTP | WiFi LAN / Internet | Encendido/apagado de luz (`POST /lights/id/state`) |
| Servidor → React.js | HTTP GET | LAN local | Exposición de variables de temperatura, humedad y movimiento |

#### 6.3.1 Formato de Datos Expuesto por el Servidor

El servidor almacena dos variables consultables mediante peticiones HTTP GET:

* `temperatura`: valor en °C leído del DHT11
* `humedad`: valor en % leído del DHT11
* `movimiento`: estado booleano del sensor PIR

Frecuencia de consulta desde React.js:
* Temperatura y humedad: cada 5 minutos
* Movimiento: cada 1 minuto
