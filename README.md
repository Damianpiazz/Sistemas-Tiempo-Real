# Sistemas en Tiempo Real - Instrumentación, Modelado Formal y Control Embebido

**Documentación técnica del repositorio: de la especificación temporal y la instrumentación física hasta la implementación sobre microcontroladores, PLC y sistemas de supervisión.**

El repositorio reúne la base teórica de los sistemas en tiempo real (STR), instrumentación y acondicionamiento de señal, modelado concurrente con Redes de Petri, automatización con PLC/Ladder, arquitecturas SCADA y doce desarrollos de control integrador con sus especificaciones, modelos formales, firmware y verificaciones.

![Arduino](https://img.shields.io/badge/Arduino-00979D?logo=arduino&logoColor=white)
![ATmega328P](https://img.shields.io/badge/ATmega328P-1F4E79?logo=arduino&logoColor=white)
![Raspberry_Pi](https://img.shields.io/badge/Raspberry_Pi_3-A51A33?logo=raspberrypi&logoColor=white)
![ESP8266](https://img.shields.io/badge/ESP8266-0B7DAA?logo=espressif&logoColor=white)
![PLC](https://img.shields.io/badge/PLC_IEC_61131--3-2E7D32?logo=internetofthings&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=c%2B%2B&logoColor=white)
![Python](https://img.shields.io/badge/Python-3776AB?logo=python&logoColor=white)
![I2C](https://img.shields.io/badge/I2C_UART_MQTT_HTTP-607D8B?logo=iot&logoColor=white)

---

## Resumen de la teoría

El hilo conductor del repositorio es el diseño de sistemas computacionales acoplados a un proceso físico cuya corrección depende tanto de la lógica de control como del cumplimiento de restricciones temporales. El recorrido atraviesa cinco capas: **fundamentos temporales → instrumentación → modelado formal → plataformas de ejecución → integración y supervisión**.

### 1. Fundamentos de sistemas en tiempo real

Un **Sistema en Tiempo Real (STR)** es un sistema informático que interactúa con el entorno físico mediante sensores y actuadores y responde a estímulos externos dentro de un plazo determinado. La corrección de un STR no se agota en la exactitud del resultado: una respuesta lógicamente correcta pero tardía constituye un fallo del sistema. Se distinguen dos categorías según la consecuencia de incumplir el plazo: **tiempo real duro** (el retardo invalida la operación o compromete la seguridad, como un corte por sobretensión o incendio) y **tiempo real blando** (el retardo degrada la calidad del servicio, como un refresco de panel o una telemetría).

Cuatro rasgos estructuran el comportamiento de estos sistemas:

- **Asincronía de los estímulos:** la secuencia temporal de las entradas la impone el mundo físico y no el programa.
- **Adquisición y control a alta velocidad:** lectura de magnitudes y generación de acciones bajo ligaduras estrictas de tiempo y fiabilidad.
- **Dedicación específica:** el equipo suele consagrarse a un único proceso de control.
- **Irreversibilidad de la ejecución:** las acciones sobre el entorno no pueden deshacerse ni reejecutarse desde un punto anterior, por lo que la confiabilidad y el comportamiento ante fallas son parte del diseño.

Los dominios típicos comprenden automatización industrial, instrumentación, aeroespacial y control de tráfico aéreo, sistemas militares, investigación médica y científica, comunicaciones y gráficos computarizados. Cuando el volumen de datos históricos o de configuración crece, el patrón preferido son **bases de datos distribuidas** frente a centralizadas: dividen el tráfico de E/S, acortan colas, habilitan procesamiento paralelo y aportan tolerancia a fallos por redundancia.

Desde el punto de vista de la planificación, para un conjunto de $n$ tareas periódicas con tiempo de ejecución $C_i$ y período $T_i$, la condición necesaria de factibilidad sobre un procesador único es la utilización:

$$
U = \sum_{i=1}^{n} \frac{C_i}{T_i} \le 1
$$

En la planificación *Rate Monotonic* se asignan prioridades inversas a los períodos y el peor tiempo de respuesta de la tarea $i$ satisface la ecuación de respuesta:

$$
R_i = C_i + \sum_{j \lt i} \left\lceil \frac{R_i}{T_j} \right\rceil C_j, \qquad R_i \le T_i
$$

Estas expresiones constituyen el marco teórico de referencia; los prototipos del repositorio instrumentan empíricamente el cumplimiento temporal en lugar de declarar latencias máximas no medidas. En la implementación sobre ATmega328P se emplea un **super-loop no bloqueante** gobernado por `millis()`, evitando `delay()` en la rutina crítica, y se reportan tres métricas por UART:

| Métrica    | Definición                                              | Interpretación                                        |
| :---------- | :------------------------------------------------------- | :----------------------------------------------------- |
| `dt_ult`  | $\Delta t_k = t_k - t_{k-1}$                           | Intervalo real entre las dos últimas muestras         |
| `dt_max`  | $\max_k \Delta t_k$                                    | Peor separación observada; mide *jitter* y bloqueos |
| `control` | $t_{\text{fin}} - t_{\text{inicio}}$ vía `micros()` | Tiempo neto de la rutina crítica                      |

El *jitter* respecto del período nominal $T_s$ y el margen de holgura se expresan como:

$$
J = \max_k \left| \Delta t_k - T_s \right|, \qquad H = T_s - \max_k(\text{control}_k)
$$

Las desviaciones suelen originarse en operaciones no críticas compartidas: refresco de LCD por I2C, impresión serie cuando el buffer UART de 64 bytes se satura o lecturas bloqueantes de sensores ultrasónicos mediante `pulseIn()`. Un sistema de protección crítica real exige análisis formal de planificación y latencia garantizada, no solo promedios observados en simulación.

### 2. Instrumentación, sensores, actuadores y acondicionamiento

La arquitectura de control opera en **lazo cerrado**: el sensor mide la variable física $y(t)$, el controlador calcula el error $e(t) = y_{\text{ref}}(t) - y(t)$ y comanda un actuador que modifica el proceso. Los sensores realizan la transducción de magnitudes físicas o químicas a señales eléctricas; los actuadores convierten órdenes de baja potencia en acciones mecánicas, térmicas o lumínicas.

#### 2.1 Conversión analógico-digital

En Arduino UNO el ADC de **10 bits** sobre referencia de $5\text{ V}$ produce $2^{10}=1024$ niveles ($0\ldots1023$). La resolución por paso y el error de cuantización máximo son:

$$
q = \frac{V_{\text{ref}}}{2^{n}} = \frac{5\text{ V}}{1024} \approx 4{,}88\text{ mV/paso}, \qquad \left|\varepsilon_q\right| \le \frac{q}{2} \approx 2{,}44\text{ mV}
$$

El código digital correspondiente a una tensión de entrada $V_{\text{in}}$ es:

$$
N_{\text{ADC}} = \mathrm{round}\left(\frac{V_{\text{in}}}{V_{\text{ref}}}\ (2^{n}-1)\right)
$$

Cuando la señal del sensor es demasiado pequeña (termopares, pocos milivoltios) se intercala un **amplificador** previo al ADC para explotar la escala completa y maximizar la resolución por grado centígrado. Para sensores resistivos (Pt100, LDR) se emplea un **divisor resistivo** que transforma la variación de resistencia en tensión:

$$
V_{\text{out}} = V_{\text{in}}\ \frac{R_2}{R_1 + R_2}
$$

En los seguidores solares el LDR forma parte de un divisor con $R = 200\ \Omega$, cuya tensión de salida sigue la relación de Thévenin $V_{\text{out}} = V_{cc} R/(R + R_{\text{LDR}})$: crece con la irradiancia y decrece en sombra.

#### 2.2 Familia de sensores

| Familia                        | Características                                                             | Implementaciones en el repositorio                                                                                           |
| :----------------------------- | :--------------------------------------------------------------------------- | :--------------------------------------------------------------------------------------------------------------------------- |
| **RTD**                  | Lineales y estables; baja sensibilidad e inercia térmica elevada            | Pt100 ($100\ \Omega$ a $0\ ^\circ\text{C}$, lineal $-200$ a $850\ ^\circ\text{C}$), $R(T) \approx R_0(1+\alpha T)$ |
| **Termistores**          | Alta sensibilidad y precisión; fuertemente no lineales, rango acotado       | Detectores de seguridad y umbrales                                                                                           |
| **Termopares**           | Robustos, económicos, baja inercia; requieren compensación de unión fría | Tipo K para hornos hasta $1000\ ^\circ\text{C}$                                                                            |
| **Integrados**           | Precalibrados, bajo acondicionamiento; menor precisión y rango limitado     | LM35 ($10\text{ mV}/^\circ\text{C}$), TMP36, DHT11, DHT22                                                                  |
| **Ultrasónicos**        | Medición de distancia sin contacto por tiempo de eco                        | HC-SR04, PING)))                                                                                                             |
| **Inerciales**           | 6 DoF con ADC interno de 16 bits e interfaz I2C                              | MPU6050 (acelerómetro + giroscopio)                                                                                         |
| **Gaso/ambientales**     | NDIR para $\text{CO}_2$ por UART; gas combustible analógico               | MH-Z19B, MQ2                                                                                                                 |
| **Ópticos y presencia** | Fotorresistencia, infrarrojo de movimiento                                   | LDR, PIR HC-SR501                                                                                                            |

Conversiones empleadas con frecuencia en el firmware:

- **TMP36:** $T\ [^\circ\text{C}] = (V_{\text{out}} - 0{,}5)\times 100$, con $V_{\text{out}} = 5\ N_{\text{ADC}}/1023$.
- **LM35:** $T\ [^\circ\text{C}] = 100\ V_{\text{out}}$.
- **Sensor de corriente por efecto Hall ACS712:** salida centrada en $2{,}5\text{ V}$ para $I=0$, con $I = (V_{\text{out}} - 2{,}5)/S$, donde $S$ es la sensibilidad del modelo (por ejemplo $185\text{ mV/A}$ para 5 A).
- **Ultrasónido HC-SR04:** disparo de $10\ \mu\text{s}$ en `TRIG` y medida del eco en `ECHO`; con $c \approx 343\text{ m/s}$ a $20\ ^\circ\text{C}$:

$$
d = \frac{c\ \Delta t}{2} \quad\Longrightarrow\quad d\ [\text{cm}] \approx 0{,}01723\ \Delta t\ [\mu\text{s}]
$$

- **Nivel hidrostático:** $H = P / Sg$, donde $P$ es la presión medida por un transductor piezorresistivo y $Sg$ la gravedad específica del líquido. Complementan la instrumentación de nivel los métodos de burbujeo, flotador, conductancia, capacitancia, admitancia RF, desplazadores y pesaje.
- **Humedad de suelo capacitiva:** salida analógica $0\text{--}3\text{ V}$ ($\approx 2{,}3\text{--}2{,}5\text{ V}$ seco en aire, $\approx 1{,}2\text{--}1{,}3\text{ V}$ saturado en agua).

#### 2.3 Actuadores e interfaces de potencia

- **Relés electromecánicos y de estado sólido (SSR):** contactos COM/NO/NC para aislamiento y conmutación de cargas. El **FOTEK SSR-60DA** acepta mando $3\text{--}32\text{ VCC}$ y conmuta $24\text{--}380\text{ VCA}$ hasta $60\text{ A}$.
- **Servomotores:** posicionamiento angular por PWM (0–180°); modelos 3001HB, TD-8120MG (20 kg·cm) y SG90/MG995/MG996R.
- **Motores CC, bombas y cintas:** accionamiento por relé o etapa de potencia externa, con alimentación separada de la lógica.
- **Señalización:** LEDs, buzzer activo/pasivo con `tone()`, LCD 16×2 (paralela 4 bits o I2C `0x27`), OLED SH1106 (128×64, I2C `0x27`), balizas luminosas.
- **Actuadores en red:** Shelly Plug S y lámpara LIFX E26 comandados mediante API HTTP.

La modulación PWM de Arduino genera una onda de $490\text{ Hz}$ aproximada con ciclo de trabajo $D = t_{\text{on}}/T_{\text{PWM}} \in [0,1]$ codificado en `analogWrite()` de $0$ a $255$, de modo que el valor medio entregado a la carga es $V_{\text{prom}} = D\ V_{cc}$.

### 3. Modelado formal con Redes de Petri

Las **Redes de Petri** proporcionan el formalismo matemático y gráfico para especificar y analizar sistemas concurrentes de eventos discretos antes de escribir firmware o lógica industrial. Una estructura $C$ se define como la 4-upla:

$$
C = (P, T, I, O), \qquad P \cap T = \emptyset
$$

donde $P=\lbrace p_1,\dots,p_n\rbrace$ es el conjunto finito de **plazas** (condiciones), $T=\lbrace t_1,\dots,t_m\rbrace$ el de **transiciones** (eventos), $I:T\to \mathcal{B}(P)$ la función de entrada (precondiciones) y $O:T\to\mathcal{B}(P)$ la de salida (postcondiciones). El uso de bolsas admite multiplicidades $\char35(p_i,I(t_j))$ y $\char35(p_i,O(t_j))$. Gráficamente es un **multigrafo dirigido bipartito**: círculos para plazas, barras para transiciones, arcos para relaciones y *tokens* dentro de las plazas para indicar el estado.

El estado instantáneo es el vector de **marcado** $\mu \in \mathbb{N}^{n}$. Una transición $t_j$ está **habilitada** si y solo si:

$$
\mu(p_i) \ge \char35(p_i, I(t_j)) \quad \forall p_i \in P
$$

Al dispararse, consume los tokens de entrada y deposita los de salida:

$$
\mu'(p_i) = \mu(p_i) - \char35(p_i, I(t_j)) + \char35(p_i, O(t_j)) \quad \forall p_i \in P
$$

En forma matricial se definen $D_{j,i}^{-}=\char35(p_i,I(t_j))$, $D_{j,i}^{+}=\char35(p_i,O(t_j))$ y la **matriz de incidencia** $D = D^+ - D^-$. Si $\sigma$ es una secuencia de disparos válida con vector de conteo $f(\sigma)$, la **ecuación de estado** resulta:

$$
\mu' = \mu + f(\sigma)\ D
$$

El conjunto de marcas alcanzables desde $\mu_0$ se denota $R(C,\mu_0)$. Entre las propiedades analizadas figuran:

- **Acotación:** $\exists k \in \mathbb{N}$ tal que $\mu(p_i)\le k$ para toda $\mu \in R(C,\mu_0)$.
- **1-seguridad:** $\mu(p_i)\le 1\ \forall p_i,\forall \mu \in R(C,\mu_0)$; garantiza exclusividad mutua cuando un único token recorre las plazas de estado.
- **Vivacidad y ausencia de *deadlock*:** toda transición puede dispararse en algún punto de la evolución.

Los patrones canónicos documentados en `Redes-Petri.md` comprenden exclusión mutua, productor-consumidor con buffer de capacidad finita $k$, lectores-escritores, la cena de los filósofos (Dijkstra, 1968), líneas de armado y estaciones meteorológicas. Dado que una Red de Petri ordinaria no representa tiempo continuo ni prioridades, los modelos de los proyectos asocian **guardas booleanas y ventanas temporales evaluadas por el firmware** a las transiciones: bandas de tensión sostenidas $3000\text{ ms}$ para rearme o prioridad absoluta hacia `INCENDIO` cuando $T\ge70\ ^\circ\text{C}$.

### 4. Microcontroladores y plataforma Arduino

Arduino constituye la plataforma de prototipado de referencia para control embebido de baja y mediana complejidad. El **Arduino UNO** (ATmega328P) presenta las siguientes características nominales:

| Parámetro           | Especificación                                            |
| :------------------- | :--------------------------------------------------------- |
| Microcontrolador     | ATmega328P, 16 MHz, 1 núcleo                              |
| Alimentación        | 5 V de operación; 7–12 V recomendados (límites 6–20 V) |
| E/S digitales        | 14 (6 con PWM)                                             |
| Entradas analógicas | 6 (A0–A5, ADC 10 bits, reutilizables como GPIO)           |
| Corriente por pin    | 40 mA por E/S; 50 mA en pin 3,3 V                          |
| Memoria              | 32 KB Flash (0,5 KB bootloader), 2 KB SRAM, 1 KB EEPROM    |

El *sketch* se organiza en declaraciones globales, `void setup()` (inicialización única de pines, UART, I2C y periféricos) y `void loop()` (ejecución cíclica indefinida). Las primitivas fundamentales son `pinMode()`, `digitalRead()`, `digitalWrite()`, `analogRead()`, `analogWrite()`, `tone()`, `pulseIn()`, `delay()`/`delayMicroseconds()` y `millis()`/`micros()`. La distinción entre temporización bloqueante y no bloqueante es crítica:

```cpp
// super-loop no bloqueante: cada tarea consulta su propio período
if (ahora - ultima_lectura >= PERIODO_LECTURA) { /* rutina crítica */ }
if (ahora - ultimo_reporte >= PERIODO_REPORTE) { /* telemetría */ }
```

Los buses de comunicación empleados son:

- **UART:** `TX`(D1)/`RX`(D0) o USB a 9600 o 115200 baudios para telemetría, depuración y pasarelas hacia Node.js.
- **I2C (*Inter-Integrated Circuit*):** bus síncrono maestro-esclavo con `SDA` = A4, `SCL` = A5 y masa común; 100 kHz, 400 kHz o 1 MHz. Se usa para periféricos (LCD `0x27`, OLED SH1106, MPU6050) y para interconectar varios microcontroladores con direcciones distintas.

### 5. Controladores Lógicos Programables y lenguaje Ladder

Un **PLC** es un dispositivo digital con memoria programable orientado a implementar funciones lógicas, secuenciales, temporizadas, de conteo y aritméticas para máquinas y procesos industriales. Frente a la lógica cableada con relés reduce cableado, tiempo de puesta en marcha, espacio y costo de mantenimiento, y permite modificar la lógica sin alterar el tendido físico.

Existen diseños **compactos** (todo integrado) y **modulares** (bastidor con fuente, CPU y módulos de E/S intercambiables). Internamente combinan fuente, CPU con reloj, ROM de sistema, RAM de datos y de programa respaldada, buses internos, entradas aisladas con optoacopladores y salidas con interfaces de potencia. El **ciclo de scan** es determinista:

$$
\text{Inicio} \rightarrow \text{Autotest} \rightarrow \text{Lectura de entradas} \rightarrow \text{Ejecución del programa} \rightarrow \text{Actualización de salidas} \rightarrow \text{Autotest de ciclo}
$$

con duración $T_{\text{scan}} = T_{\text{in}} + T_{\text{prog}} + T_{\text{out}} + T_{\text{test}}$. El **Ladder (LD)** se evalúa de arriba hacia abajo y de izquierda a derecha entre dos rieles, mediante contactos NA (`| |`), NC (`|/|`), bobinas `( )`, marcas internas `M`, `SET`/`RESET`, temporizadores `TON`/`TOF` y contadores `CTU`/`CTD`.

Para un temporizador `TON` con entrada $IN$, tiempo acumulado $ACC(t)=\int_{0}^{t} IN(\tau)\ d\tau$ y preset $PT$:

$$
Q = 1 \iff \left( IN = 1 \right) \land \left( ACC \ge PT \right)
$$

En el caso de un `TOF`, la salida permanece activa durante $PT$ desde la caída de $IN$. La **auto-retención (sello)** y el **interbloqueo cruzado** entre actuadores reversibles son los patrones estructurales para enclavamiento y seguridad. El archivo `PLC.md` desarrolla cuatro automatismos completos con supuestos NO/NC, tabla de asignaciones, diagramas escalera en `img/`, código IEC 61131-3 en Structured Text y casos borde.

### 6. Sistemas SCADA

Los sistemas **SCADA** (*Supervisory Control And Data Acquisition*) ocupan la capa superior de supervisión de procesos distribuidos. Sus funciones abarcan control local o remoto, adquisición y procesamiento de datos en tiempo real, interacción con dispositivos de campo, registro histórico de eventos, paneles de alarma, mantenimiento preventivo y control de calidad.

La arquitectura enlaza la planta con la sala de control mediante seis bloques: **sensores y actuadores**, **RTU** (*Remote Terminal Unit*, adquisición remota y ejecución de órdenes), **PLC** como dispositivo de campo (en reemplazo o función de RTU), **red de comunicación** (módem, Ethernet, WiFi, fibra), **MTU** (*Master Terminal Unit*, única estación habilitada a iniciar la comunicación) y **HMI** (*Human Machine Interface*). Las trece responsabilidades de la MTU incluyen adquisición, *trending*, alarmas, control, sinópticos, informes, servidor espejo (*mirror*), interfaces corporativas, seguridad, administración de red y base de datos, aplicaciones especiales y soporte a modelado.

En este repositorio el rol de supervisión se materializa en soluciones híbridas: publicación MQTT/JSON hacia Raspberry y dashboards Ubidots (`fermentacion-ideal`), y pasarela Node.js + interfaz React sobre HTTP (`control-temperatura-luz`).

### 7. Computadoras de placa única: Raspberry Pi

La serie Raspberry Pi comprende **SBC** con sistema operativo Linux completo y **microcontroladores Pico** basados en RP2040/RP2350. La **Raspberry Pi 3 Modelo B** (Broadcom BCM2837, quad-core 1,2 GHz, 1 GB LPDDR2) incorpora un cabezal de 40 pines GPIO con PWM, I2C, SPI y UART. Frente a un microcontrolador presenta tres restricciones críticas:

- **Niveles lógicos de 3,3 V:** los GPIO **no toleran 5 V**; requieren adaptación de nivel antes de conectar periféricos de 5 V.
- **Sin conversores ADC/DAC internos:** la lectura de sensores analógicos exige un conversor externo o sensores digitales (DHT22, I2C, UART).
- **Almacenamiento externo:** el sistema operativo reside en tarjeta microSD (Raspberry Pi OS Lite, Estándar o Full).

El acceso a GPIO desde Python se realiza con `RPi.GPIO` en modo `GPIO.BCM` o `GPIO.BOARD` (`GPIO.setmode`, `GPIO.setup`, `GPIO.output`, `GPIO.input`). La comparación de recursos entre plataformas del ecosistema es:

| Dispositivo                             | RAM    | Flash   | Reloj   | Núcleos |
| :-------------------------------------- | :----- | :------ | :------ | :------- |
| **ATmega328P** (Arduino UNO/Nano) | 2 KB   | 32 KB   | 16 MHz  | 1        |
| **ESP8266**                       | 80 KB  | Externa | 80 MHz  | 1        |
| **RP2040** (Pico)                 | 264 KB | Externa | 133 MHz | 2        |
| **RP2350** (Pico 2)               | 520 KB | Externa | 150 MHz | 2        |
| **ESP32**                         | 520 KB | Externa | 240 MHz | 2        |

La elección entre microcontrolador y SBC responde al tipo de carga: el primero ofrece arranque inmediato, determinismo y bajo consumo para el lazo de control; la segunda aporta sistema operativo, red, almacenamiento y capacidades de supervisión remota.

---

## Inventario del repositorio

### Documentos técnicos transversales

| Archivo                                            | Contenido                                                                                                                                    |
| :------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------- |
| [resumen-cursada-str.md](resumen-cursada-str.md)                         | Síntesis integral de los ocho ejes teóricos y tabla de proyectos integradores                                                              |
| [Redes-Petri.md](Redes-Petri.md)                                 | Fundamentos matemáticos y catorce ejercicios resueltos (exclusión mutua, productor-consumidor, filósofos, tanque, líneas de producción) |
| [Sensores-Actuadores.md](Sensores-Actuadores.md)                         | Acondicionamiento, ADC, termopares, Pt100, divisores resistivos y medición de nivel por presión                                            |
| [PLC.md](PLC.md)                                         | Cuatro soluciones PLC (IEC 61131-3 / LogixPro) con asignaciones, ST, casos borde y diagramas en `img/`                                     |
| `img/01-plc-ladder.jpg` – `04-plc-ladder.jpg` | Diagramas escalera de los cuatro ejercicios de `PLC.md`                                                                                    |

### Catálogo de proyectos

| Directorio                              | Placa / plataforma                                                             | Sensores / entradas                                                       | Actuadores / salidas                                            | Comunicación                                           | Período nominal                         |
| :-------------------------------------- | :----------------------------------------------------------------------------- | :------------------------------------------------------------------------ | :-------------------------------------------------------------- | :------------------------------------------------------ | :--------------------------------------- |
| [`ahorro-energetico/`](ahorro-energetico/README.md)                  | **Arduino Uno R3 (ATmega328P)**                                          | 2× HC-SR04, relé BAW 220 VCA                                            | Bomba vía SSR-60DA, baliza, servo bloqueo, LCD 16×2 I2C       | I2C, UART 115200 bps                                    | 100 ms                                   |
| [`climatizacion-ambientes-domesticos/`](climatizacion-ambientes-domesticos/README.md) | **Raspberry Pi 3 Modelo B (Raspbian, Python)**                           | DHT22, consigna remota                                                    | 2× LED por GPIO, climatizador por IR (arquitectura)            | WiFi, API HTTP Telegram                                 | 1 s configurable                         |
| [`control-camara-frigorífica/`](control-camara-frigorífica/README.md)        | **Arduino UNO (ATmega328P)**                                             | TMP36 (`A1`), PING))) (`D7`)                                          | LED rojo (`D13`), LCD 16×2 paralelo                          | UART 115200 bps                                         | 1000 ms                                  |
| [`control-estacionamiento/`](control-estacionamiento/README.md)            | **Arduino UNO (ATmega328P)**                                             | HC-SR04 (`TRIG D7`, `ECHO D6`)                                        | Buzzer pasivo (`D8`), LED RGB (`D12`, `D13`)              | UART 115200 bps                                         | 10 ms                                    |
| [`control-temperatura-luz/`](control-temperatura-luz/README.md)            | **Arduino UNO + PC (Node.js / React.js)**                                | DHT11 (`D8`), PIR HC-SR501 (`D2`)                                     | LED (`D13`), Shelly Plug S, LIFX E26                          | USB UART 9600 bps, HTTP/JSON                            | 4000 ms (DHT11)                          |
| [`escoramiento-velero/`](escoramiento-velero/README.md)                | **Arduino UNO (ATmega328P)**                                             | MPU6050 6 DoF (`A4/A5`, `INT D2`)                                     | Servo 3001HB (`D9`), LEDs estribor/babor                      | I2C, UART 9600 bps                                      | 10 ms                                    |
| [`fermentacion-ideal/`](fermentacion-ideal/README.md)                 | **Arduino ESP8266** (arquitectura) / **Arduino UNO** (simulación) | TMP (`A0`), pot. humedad (`A1`), MQ2 (`A2`)                         | Buzzer (`D7`), válvula termostática WiFi                    | UART 9600 bps, MQTT/JSON puerto 1880, Ubidots           | 1000 ms                                  |
| [`invernadero-inteligente/`](invernadero-inteligente/README.md)            | **3× Arduino UNO (ATmega328P)**: 1 maestro + 2 esclavos                 | TMP36, humedad de suelo, LDR, teclado 4×4                                | Servo ventanas, ventilador, riego, calefacción, NeoPixels, LCD | I2C maestro-esclavo (dir. `8` y `7`), UART 9600 bps | Sin retardo en esclavos; 600 ms/pantalla |
| [`medidor-CO2/`](medidor-CO2/README.md)                        | **Arduino Nano (ATmega328P Old Bootloader)**                             | MH-Z19B NDIR, pulsador calibración                                       | OLED SH1106, LED RGB, buzzer pasivo                             | UART sensor (`D3/D4`), I2C `0x27`, serie 9600 bps   | 10 s (pantalla 1 s)                      |
| [`protector-tension-incendio/`](protector-tension-incendio/README.md)         | **Arduino UNO (ATmega328P)**                                             | Pot. tensión (`A2`), pot. temperatura (`A1`), LM35 opcional (`A0`) | Relé (`D8`), buzzer (`D9`), LEDs (`D6/D7/D10`), LCD I2C  | I2C `0x27`, UART 115200 bps                           | 100 ms                                   |
| [`seguimiento-solar/`](seguimiento-solar/README.md)                  | **Arduino UNO (ATmega328P)**                                             | 4× LDR (`A0`–`A3`), pot. manual (`A4`), 2 switches                | 2× servo TD-8120MG (`D5/D6`), LCD 16×2                      | UART 9600 bps                                           | 50 ms                                    |
| [`seleccion-automatizada-productos/`](seleccion-automatizada-productos/README.md)   | **Arduino Uno (ATmega328P)**                                             | HC-05/HC-06, HC-SR04, lista desde app                                     | 7× servo (`D5`–`D11`), cinta, motor Yaskawa 750 W         | Bluetooth UART 9600 bps, debug 115200 bps               | Eventos + retardos de servo              |

---

## Descripción de proyectos

### 1. Ahorro energético en extracción de agua — [`ahorro-energetico/`](ahorro-energetico/README.md)

**Placa:** Arduino Uno R3 (ATmega328P). **Rol:** control de priorización entre molino eólico y bomba centrífuga para el abastecimiento de un reservorio de $180\times180\text{ cm}$.

Dos HC-SR04 operados con un único pin alternando `pinMode` entre salida y entrada miden, respectivamente, la distancia a la superficie del agua (`D4`) y la posición del émbolo del vástago del molino (`D7`). Un relé BAW RA4P05-M7 con bobina de 220 VCA (`D2`) detecta la falla del suministro eléctrico. Las salidas son un servomotor de bloqueo (`D9`: $0^\circ$ desbloqueado / $90^\circ$ bloqueado), la bomba (`D8`) y una baliza (`D13`), ambos accionados mediante SSR FOTEK SSR-60DA, más un LCD 16×2 por I2C (`0x27`).

La altura de agua y el volumen acumulado se calculan con histerésis de $\pm5\text{ cm}$:

$$
h_{\text{tanque}} = H_{\text{sensor}} - d = 200 - d \quad [\text{cm}], \qquad V_{\text{tanque}} = A_{\text{tanque}}\ h_{\text{tanque}} = 3{,}24\ h_{\text{tanque}}\ \text{L}
$$

$$
Q_{\text{molino}} = \frac{30\ \text{L}}{290\ \text{cm}}\ \Delta x_{\text{vástago}}
$$

Los umbrales son `lleno` $\ge180\text{ cm}$ (bloqueo del molino y bomba apagada), `crítico` $100\text{ cm}$ (bomba solo si el consumo supera el histórico del molino, actualizado cada 1800 pasadas de `loop`) y `vacío` $\lt 30\text{ cm}$ (bomba obligatoria). Períodos: lectura y decisión 100 ms, LCD 500 ms, telemetría UART 1000 ms a 115200 bps. Modelo formal: Red de Petri de **7 plazas y 8 transiciones**, marcado inicial $M_0=(1,1,0,0,0,0,0)$.

### 2. Climatización automática de ambientes domésticos — [`climatizacion-ambientes-domesticos/`](climatizacion-ambientes-domesticos/README.md)

**Placa:** Raspberry Pi 3 Modelo B con Raspbian OS y Python. **Rol:** adquisición de temperatura y humedad, supervisión remota y señalización del estado térmico.

La arquitectura integral propuesta prevé el comando del climatizador por infrarrojos (LIRC, protocolo NEC) sobre los 40 pines GPIO a 3,3 V; el prototipo implementado adquiere el DHT22, reporta y recibe la consigna mediante la API HTTP de Telegram (`requests` con *timeout* y validación numérica) y conmuta dos LEDs de señalización. El período de muestreo `secs` es configurable por el usuario (p. ej. 1 s), con validación de lecturas nulas del sensor para no interrumpir el ciclo. Se documenta el esquema físico en Fritzing y la validación sobre prototipo real. Modelo formal: Red de Petri de **8 plazas y 11 transiciones**, con `T8` como transición temporizada que modela `SLEEP` y marcado inicial $M_0=(1,0,\dots,0)$.

### 3. Control de cámara frigorífica — [`control-camara-frigorífica/`](control-camara-frigorífica/README.md)

**Placa:** Arduino UNO (ATmega328P). **Rol:** vigilancia térmica y detección de apertura de puerta para conservación de carne.

El TMP36 en `A1` y el sensor ultrasónico PING))) en `D7` se leen cada 1000 ms con `delay(1000)`. La banda objetivo es $-15\ ^\circ\text{C} \le T \le 3\ ^\circ\text{C}$ con desviación admitida $\pm0{,}5\ ^\circ\text{C}$ y tiempo de respuesta inferior a 60 s; la puerta se considera abierta cuando la lectura de distancia supera 335 unidades, condición con prioridad sobre la normal. El LED rojo (`D13`, $220\ \Omega$) y el LCD 16×2 en paralelo 4 bits (`D2`–`D7`, `EN D11`, `RS D12`) reflejan alarma y estado, mientras que la telemetría se emite por UART a 115200 bps. Modelo formal: **9 plazas y 11 transiciones**, $M_0=(1,0,\dots,0)$. Limitación documentada: el ciclo bloqueante puede omitir eventos breves entre muestras y la medición ultrasónica es una aproximación, no un contacto mecánico de puerta.

### 4. Control de estacionamiento — [`control-estacionamiento/`](control-estacionamiento/README.md)

**Placa:** Arduino UNO (ATmega328P). **Rol:** gestión de disponibilidad de plazas y asistencia de maniobra por proximidad.

El HC-SR04 (`TRIG D7`, `ECHO D6`) alimenta una máquina de estados con bifurcación por distancia: $d\le50\text{ cm}$ → LED rojo (`D13`) y asistencia sonora; $d\gt 50\text{ cm}$ → LED verde (`D12`) indicando plaza libre. El buzzer pasivo (`D8`) genera 700 Hz para $d\le10\text{ cm}$, 550 Hz para $10\lt d\le20\text{ cm}$ y 350 Hz para $20\lt d\le30\text{ cm}$ mediante `tone()`/`noTone()`. El bucle incluye `delay(10)` para estabilidad en simulación; el requisito de respuesta del buzzer ($\le1\text{ ms}$) queda sujeto a verificación en hardware real. Modelo formal: **11 plazas y 14 transiciones**.

### 5. Control de temperatura y luz — [`control-temperatura-luz/`](control-temperatura-luz/README.md)

**Placa:** **Arduino UNO** en adquisición + **computadora con servidor Node.js y frontend React.js** en actuación y supervisión (arquitectura híbrida, sin Raspberry Pi ni PLC).

El Arduino lee DHT11 (`D8`) y PIR HC-SR501 (`D2`), enciende un LED de señalización (`D13`) y transmite telemetría por USB UART a 9600 baudios cada 4000 ms. El servidor Node.js almacena temperatura/humedad y movimiento en dos variables expuestas por HTTP GET y actúa como pasarela: **Shelly Plug S** mediante JSON-RPC 2.0 (`Switch.Set`) para el aire acondicionado y **LIFX E26** mediante `POST https://api.lifx.com/v1/lights/id/state` con token Bearer para iluminación. La interfaz React consulta cada 5 min (temperatura/humedad) y cada 1 min (movimiento) y permite ingresar los valores límite. Modelo formal: **9 plazas y 14 transiciones**. Se documenta el riesgo de exponer tokens de API en el frontend al habilitar CORS.

### 6. Corrección de adrizado de velero — [`escoramiento-velero/`](escoramiento-velero/README.md)

**Placa:** Arduino UNO (ATmega328P). **Rol:** estabilización activa del ángulo de escora (*roll*) de una embarcación RC.

El MPU6050 (6 DoF, I2C `A4/A5`, interrupción `D2`) se lee cada 10 ms mediante un super-loop no bloqueante con `millis()`. El ángulo $\phi_{\text{roll}}$ derivado del eje Y se compara con $\pm20^\circ$: fuera de la banda el servomotor 3001HB (`D9`, posición neutra $90^\circ$) se desplaza en sentido opuesto a la rotación y se enciende el LED de estribor (`D7`) o de babor (`D4`, $330\ \Omega$); dentro de la banda el servo retorna a $90^\circ$ y ambos LEDs se apagan. El arranque adopta estado *fail-safe* (servo centrado, LEDs apagados). Modelo formal: **8 plazas y 9 transiciones**.

### 7. Fermentación ideal — [`fermentacion-ideal/`](fermentacion-ideal/README.md)

**Placa:** **Arduino ESP8266 con WiFi integrado** en la arquitectura IoT; **Arduino UNO** en la simulación de Tinkercad. **Rol:** mantenimiento del clima de fermentación de panificación y alertas de gas.

Cada 1000 ms se leen temperatura (`A0`), humedad relativa simulada (`A1`) y concentración de gas MQ2 (`A2`), con conversión para el sensor TMP según $T[^\circ\text{C}] = (V_{\text{out}}-0{,}5)\times100$. Los rangos de confort son $32 \le T \le 35\ ^\circ\text{C}$ y $75\char37 \le H \le 90\char37$, con alarma de gas para lectura $\gt 20$. El buzzer (`D7`) emite tonos diferenciados por causa (700 Hz temperatura, 350 Hz humedad, 500 Hz gas) mediante `tone(pin, f, 100)`. La arquitectura comanda una válvula termostática WiFi sobre la caldera de condensación y publica JSON por **MQTT** hacia una Raspberry (puerto 1880) para su visualización en dashboards Ubidots ("Estado de Caldera" y "Calidad del Aire") con alertas por correo. Modelo formal: **3 plazas y 7 transiciones**.

### 8. Invernadero inteligente con I2C — [`invernadero-inteligente/`](invernadero-inteligente/README.md)

**Placa:** **3× Arduino Uno (ATmega328P)**: un maestro y dos esclavos con direcciones I2C `8` y `7`. **Rol:** control ambiental distribuido y supervisión centralizada.

Cada esclavo adquiere TMP36 (`A0`), humedad de suelo (`A1`) y fotorresistencia (`A2`), y gobierna localmente servo de ventanas (`D13`), ventilador (`D12`), riego (`D8`), calefacción (`D4`) y tira NeoPixels de 8 píxeles (`D11`). La conversión documentada del TMP36 y su formulación en tensión (`invernadero-esclavo.ino`) son:

$$
T\ [^\circ\text{C}] = -40 + 0{,}488155\ (N_{\text{ADC}} - 20) \approx \left(\frac{5\ N_{\text{ADC}}}{1023} - 0{,}5\right)\times 100
$$

Las guardas son $T\ge30\ ^\circ\text{C}$ → servo a $180^\circ$ y ventilador ON; $T\lt 15\ ^\circ\text{C}$ → calefacción ON; $H\le60\char37$ → riego ON; $Luz\le40\char37$ → iluminación violeta. El maestro consulta el teclado 4×4 (filas `13,10,9,8`, columnas `7,6,5,4`), solicita datos con `Wire.requestFrom()` al esclavo `1` o `2` y despliega temperatura, luz y humedad en LCD 16×2 (`D12,D11,D5,D4,D3,D2`) con 600 ms por pantalla. El bus I2C usa `SDA=A4`, `SCL=A5` y serie de depuración a 9600 bps. Modelo formal: **10 plazas y 13 transiciones**.

### 9. Medidor de CO₂ en ambientes cerrados — [`medidor-CO2/`](medidor-CO2/README.md)

**Placa:** Arduino Nano (ATmega328P, *Old Bootloader*). **Rol:** monitoreo de calidad del aire con alarma por concentración de $\text{CO}_2$.

El sensor NDIR MH-Z19B se comunica por UART en `D3`(RX)/`D4`(TX) y entrega la concentración en ppm. Tras un calentamiento inicial de 60 s, realiza una medición cada 10 s (1 s en el firmware actual) y actualiza la pantalla I2C (`A4/A5`, dirección `0x27`) cada 1 s; la especificación describe una OLED SH1106 de 128×64 px, mientras que `medidor-CO2.ino` inicializa un LCD 16×2 con `LiquidCrystal_I2C`. El umbral prudente es $C_{\text{CO}_2} \ge 800\text{ ppm}$ → LED rojo (`D8`) y buzzer (`D12`); por debajo, LED verde (`D9`); la calibración de cero (referencia $\approx400\text{ ppm}$ en aire exterior, $\sim30\text{ min}$) activa el LED azul (`D10`) mediante el pulsador en `D11` (`INPUT_PULLUP`) y se programa cada 30 min. Serie de depuración a 9600 bps. Modelo formal: **10 plazas y 10 transiciones**.

### 10. Protector de tensión y detector de incendio — [`protector-tension-incendio/`](protector-tension-incendio/README.md)

**Placa:** Arduino UNO (ATmega328P). **Rol:** protección eléctrica y disparo de alarma/enclavamiento de incendio con verificación empírica de temporización.

Firmware de **super-loop sin `delay()`**: `millis()` gobierna muestreo (100 ms), parpadeo de alarma (300 ms), LCD (500 ms) y telemetría (1000 ms a 115200 bps); `micros()` mide `control`. Las entradas analógicas son potenciómetro de tensión (`A2`, 0–300 V) y de temperatura (`A1`, 0–100 °C), con LM35 opcional en `A0`. Salidas: relé de corte (`D8`, COM/NO), buzzer (`D9`), LED verde `NORMAL` (`D6`), LED rojo falla/intermitente incendio (`D7`), LED azul de extinción simulada (`D10`) y LCD 16×2 I2C (`0x27`).

La máquina de cinco estados (`ESPERA_REARME`, `NORMAL`, `SUBTENSIÓN`, `SOBRETENSIÓN`, `INCENDIO`) aplica:

$$
V \lt 180\ \text{V} \Rightarrow \text{subtensión}, \qquad V \gt 242\ \text{V} \Rightarrow \text{sobretensión}, \qquad T \ge 70\ ^\circ\text{C} \Rightarrow \text{INCENDIO (enclavado)}
$$

El rearme exige $185 \le V \le 237\text{ V}$ sostenidos durante $3000\text{ ms}$ (histéresis de reconexión). `INCENDIO` tiene prioridad absoluta y requiere reset físico. Modelo formal: **5 plazas y 14 transiciones**.

### 11. Seguimiento solar 2X — [`seguimiento-solar/`](seguimiento-solar/README.md)

**Placa:** Arduino UNO (ATmega328P). **Rol:** orientación en dos ejes de un módulo fotovoltaico con modo manual y automático.

Cuatro LDR en divisores de $200\ \Omega$ (`A0` arriba-derecha, `A1` arriba-izquierda, `A2` abajo-derecha, `A3` abajo-izquierda) se promedian por pares; la diferencia $\overline{L_{\text{sup}}}-\overline{L_{\text{inf}}}$ y $\overline{L_{\text{izq}}}-\overline{L_{\text{der}}}$ determina el sentido de corrección de los servos TD-8120MG vertical (`~D5`) y horizontal (`~D6`) en pasos de $1^\circ$ por ciclo de 50 ms, acotados a $[0^\circ,180^\circ]$ (velocidad máxima efectiva $20^\circ/\text{s}$). El switch de modo (`D12`) y de eje (`D11`) incorporan antirrebote de 50 ms; en manual el potenciómetro de $250\text{ k}\Omega$ (`A4`) se mapea de $0\text{--}1023$ a $0\text{--}180^\circ$. El LCD 16×2 (`D13,D10,D3,D4,D2,D7`) muestra modo y posiciones solo ante cambios. Serie a 9600 bps. Modelo formal: **19 plazas y 23 transiciones**, 1-seguro y conservativo.

### 12. Selección automatizada de productos — [`seleccion-automatizada-productos/`](seleccion-automatizada-productos/README.md)

**Placa:** Arduino Uno (ATmega328P). **Rol:** brazo robótico de despacho gobernado por lista de compras recibida por Bluetooth.

Un módulo HC-05/HC-06 (`SoftwareSerial` en `D3` RX / `D4` TX a 9600 bps, timeout 10 ms) recibe comandos `s1`–`s7` (ángulo), `SAVE`, `RUN`, `PAUSE`, `RESET` y `ss` (velocidad global). Siete servos en `D5`–`D11` (base, hombros, codo, muñeca yaw/pitch y garra) se mueven paso a paso con retardos por servo (15–25 ms/grado) y pares complementados para hombros:

$$
\theta_{\text{Hombro2}} = 180^\circ - \theta_{\text{Hombro1}}
$$

Las secuencias se almacenan en matrices de 50 posiciones por servo y se reproducen con `RUN`. El HC-SR04 detecta presencia (rango 1,7–450 cm, 40 kHz); el motor Yaskawa SGMJV-08AAA6C de 750 W (300 rpm, 2,39 Nm, encoder de 13 bits) provee el desplazamiento estructural y una cinta transportadora recibe los productos. Alimentación separada de 5 V y 12 V para los servos; depuración serie a 115200 bps. Modelo formal: **11 plazas y 13 transiciones**, con bifurcación `hay stock` / `sin stock` y retorno a `stand by`.

---

## Puesta en marcha

Cada directorio de proyecto es autocontenido y documenta en su propio `README.md` la especificación funcional y no funcional, el diagrama de bloques, el mapa de conexionado, la Red de Petri con tablas de plazas/transiciones/guardas, el análisis de firmware y temporización, los casos de prueba de borde, los parámetros operativos y las limitaciones del prototipo.

1. **Firmware Arduino (UNO, Nano, ESP8266):** abrir el archivo `.ino` del directorio correspondiente en Arduino IDE, seleccionar la placa y el puerto, instalar las librerías requeridas (`Servo`, `Wire`, `LiquidCrystal`, `LiquidCrystal_I2C`, `DHT`, `MHZ19`, `MPU6050`) y cargar.
2. **Raspberry Pi 3:** grabar Raspberry Pi OS en microSD, habilitar I2C/GPIO y ejecutar el script Python con `RPi.GPIO`, `gpiozero` y `Adafruit_DHT`.
3. **Supervisión híbrida (`control-temperatura-luz`):** cargar el sketch sobre el Arduino UNO, levantar el servidor Node.js sobre el puerto serie y servir la interfaz React.js.
4. **PLC:** consultar `PLC.md` y los diagramas de `img/` para la lógica IEC 61131-3 y el equivalente LogixPro / Door Simulator.

### Convenciones del repositorio

- **Formalismo antes que código:** todo proyecto declara $C=(P,T,I,O)$, $M_0$ y las guardas de transición que gobiernan el cambio de estado.
- **Temporización explícita:** se documenta el período nominal y se distinguen ciclos bloqueantes (`delay()`) de super-loops no bloqueantes (`millis()`/`micros()` con `dt_ult`, `dt_max` y `control`).
- **Seguridad y *fail-safe*:** estados de arranque seguros, interbloqueos de actuadores reversibles, histéresis en umbrales y enclavamientos con rearme condicionado.
- **Trazabilidad:** los documentos `Sensores-Actuadores.md`, `Redes-Petri.md` y `PLC.md` se articulan con los proyectos mediante ecuaciones de conversión, matriz de incidencia y tablas de asignación de E/S.
