# SISTEMAS DE TIEMPO REAL — SENSORES Y ACTUADORES

## APLICACIONES CON SENSORES Y ACTUADORES

---

## Primera parte: Ejercicios resueltos

### 1) Control de temperatura para un horno eléctrico

Se requiere diseñar un sistema de control de temperatura para un horno eléctrico de cocción de piezas cerámicas donde las temperaturas pueden llegar a los $1000\,^\circ\text{C}$. Si el rango de entrada de la señal analógica para una placa Arduino es de $0$ a $5\,\text{V}$ y se utiliza un termopar tipo K (ver tabla de valores en la presentación de Power Point):

* **a)** ¿Cuál será la amplificación necesaria para obtener la mejor resolución de la señal?
* **b)** Si la resolución del conversor es de $10\text{ bits}$, ¿cuánto será la resolución en $\text{mV}$ por cada grado de aumento de temperatura?

#### 1°) Solución con sistema centralizado (computadora conectada por interfase digital)

```mermaid
flowchart LR
    subgraph HORNO ["Horno eléctrico"]
        T["Termopar"]
        CAL["Calefactor"]
    end
    ACOND["Acondicionador<br/>de señal"]
    AD["Convertidor<br/>A/D"]
    INT1["Interfase"]
    PC["Computadora<br/>(Controlador)"]
    PROG["Entrada<br/>programada"]
    INT2["Interfase"]
    AMP["Amplificador"]
    REL["Relevador"]

    T --> ACOND --> AD --> INT1 --> PC
    PROG --> PC
    PC --> INT2 --> AMP --> REL --> CAL
```

La temperatura de un horno se mide mediante un termopar o termocupla que es un dispositivo analógico; la temperatura analógica se convierte en una temperatura digital mediante un conversor A/D. La temperatura se introduce al controlador mediante una interfase. Esta temperatura digital se compara con una temperatura que se ingresa mediante un programa y si hay un error el controlador envía una señal al calefactor, a través de una interfase, un amplificador y un relevador, para hacer que la temperatura del horno adquiera el valor deseado.

#### 2°) Solución con Sistema Embebido (con placa Arduino)

```mermaid
flowchart LR
    subgraph HORNO ["Horno eléctrico"]
        T["Termopar"]
        CAL["Calefactor"]
    end
    ACOND["Acondicionador<br/>de señal"]
    INT1["Interfase"]
    ARD["Sistema Embebido<br/>(con Arduino)"]
    INT2["Interfase"]
    AMP["Amplificador"]
    REL["Relevador"]

    T --> ACOND --> INT1 -->|"Entrada analógica de la placa"| ARD
    ARD --> INT2 --> AMP --> REL --> CAL
```

#### Tabla de Termopares

| Material de la unión | Rango Típico ($^\circ\text{C}$) | Sensibilidad ($\mu\text{V}/^\circ\text{C}$) | Designación |
| :--- | :---: | :---: | :---: |
| Pt6%/Rodio - Pt(30%)/Rodio | $38$ a $1800$ | $7.7$ | B |
| Tungsteno(5%)/Renio - Tungsteno(26%)/Renio | $0$ a $2300$ | $16$ | C |
| Cromo - Constantan | $0$ a $982$ | $76$ | E |
| Hierro - Constantan | $0$ a $760$ | $55$ | J |
| Cromo - Aluminio | $-184$ a $1260$ | $39$ | K |
| Pt(13%)/Rodio - Pt | $0$ a $1593$ | $11.7$ | R |
| Pt(10%)/Rodio - Pt | $0$ a $1538$ | $10.4$ | S |
| Cobre - Constantan | $-184$ a $400$ | $45$ | T |

#### Resolución

* **a)** Según la tabla, la sensibilidad para un termopar tipo K es de $39\,\mu\text{V}/^\circ\text{C}$.

  Suponiendo que la temperatura del horno varíe de $0$ a $1000\,^\circ\text{C}$, el rango de variación de la salida del sensor será de:
  $$39\,\mu\text{V}/^\circ\text{C} \times 1000\,^\circ\text{C} = 39\,\text{mV} \quad (\text{rango de } 0 \text{ a } 39\,\text{mV})$$

  Como el rango de entrada de la placa es de $0$ a $5\,\text{V}$, la amplificación necesaria para cubrir todo el rango será:
  $$\frac{5\,\text{V}}{39\,\text{mV}} = 128$$

  Por lo tanto, la amplificación o ganancia será $128$.

  La sensibilidad será de:
  $$39\,\mu\text{V}/^\circ\text{C} \times 128 = 0.004992\,\text{V}/^\circ\text{C} \approx 5\,\text{mV}/^\circ\text{C}$$

* **b)** Resolución de $10\text{ bits}$. Es decir, $2^{10} = 1024$ niveles diferentes detectables por el conversor A/D.

  El rango de la señal es de $0$ a $5\,\text{V}$ (entradas analógicas Arduino). Por lo tanto, cada nivel detectable equivale a:
  $$\frac{5\,\text{V}}{1024} = 0.00488\,\text{V} = 4.88\,\text{mV}$$

  Es decir, la mínima variación detectable es $4.88\,\text{mV}$, que equivale aproximadamente a $1\,^\circ\text{C}$ según habíamos calculado en **a)**.

---

### 2) Medición de nivel de líquido con sensor de presión piezorresistivo

Para medir el nivel de un líquido (por ej. agua) en un tanque, se suelen utilizar medidores de nivel de líquido. Otra solución es utilizar un sensor de presión piezorresistivo ubicado en el fondo del tanque para medir la presión ejercida por la columna de líquido:

**Fórmula:**
$$h = \frac{p_2}{\rho \cdot g}$$

* $p_1$: presión ambiental
* $p_2$: presión en el fondo del depósito a altura $h$
* $\rho$: densidad del fluido

**Regla empírica:**
$$h\,[\text{m}] \approx p\,[\text{bar}] \times 10$$

*Medición de nivel hidrostático en depósitos abiertos — cálculo de la altura del relleno.*

Según esta fórmula, para una altura de agua de $h = 10\,\text{m}$ la presión será de $1\,\text{bar}$. ¿Será posible utilizar el sensor comercial **MPX5999D** de Freescale para esta aplicación (suponiendo una altura del tanque $h = 1.5\,\text{m}$)? Justificar la respuesta.

#### Solución

$$P_{\text{máx}}\,[\text{bar}] = \frac{h\,[\text{m}]}{10} = \frac{1.5}{10} = 0.15\,\text{bar}$$

Como $1\,\text{bar} = 100\,\text{kPa}$ (por definición):
$$0.15\,\text{bar} = 15\,\text{kPa}$$

Según la hoja de datos del **MPX5999D**:
* Para $0\,\text{kPa}$: $0.2\,\text{V}$ (mínimo)
* Para $1000\,\text{kPa}$: $4.7\,\text{V}$ (máximo)
* Para $15\,\text{kPa}$:
  $$\frac{15 \times (4.7 - 0.2)}{1000} = 0.0675\,\text{V} = 67.5\,\text{mV}$$

*(Nota: en el documento original figura el cálculo intermedio `15 x (4,7-0,2) / 1000 = 0,0705 V = 67,5 mV`; el resultado exacto de la expresión es $0.0675\,\text{V} = 67.5\,\text{mV}$.)*

Suponiendo una resolución de $10\text{ bits}$ del conversor A/D y rango de $5\,\text{V}$:
$$\text{Resolución en mV} = \frac{5\,\text{V}}{1024} = 4.88\,\text{mV}$$

Las indicaciones de la placa serán:
* Para $0\,\text{kPa}$ ($200\,\text{mV}$): $\frac{200}{4.88} \approx 41$
* Para $15\,\text{kPa}$ ($200\,\text{mV} + 67.5\,\text{mV} = 267.5\,\text{mV}$): $\frac{267.5}{4.88} \approx 55$
* Para $1000\,\text{kPa}$ ($4700\,\text{mV}$, valor máximo del sensor): $\frac{4700}{4.88} \approx 963$

---

## Segunda parte: Ejercicios para resolver

### 1)
Calcular el valor digital aproximado correspondiente a una señal analógica de entrada de $2\,\text{mV}$ proveniente de un termopar, con una amplificación $A = 10$, rango de $5\,\text{V}$ y una resolución del conversor de la placa de $10\text{ bits}$.

### 2)
Si se desea medir la salida de un higrómetro con una resolución mínima de $2\,\text{mV}$, ¿cuál será la resolución necesaria del conversor de la placa (suponiendo un rango de $0$ a $5\,\text{V}$)?

### 3)
Se requiere diseñar un sistema de control de temperatura para un horno eléctrico de cocción de piezas cerámicas donde las temperaturas pueden llegar a los $1000\,^\circ\text{C}$. Si el rango de entrada de la señal analógica para una placa Arduino es de $0$ a $5\,\text{V}$ y se utiliza un termopar tipo K (ver tabla de valores en la presentación):

* **a)** ¿Cuál será la amplificación necesaria para obtener la mejor resolución de la señal?
* **b)** Si la resolución del conversor es de $10\text{ bits}$, ¿cuánto será la resolución en $\text{mV}$ por cada grado de aumento de temperatura?

### 4)
Una forma de medir intensidad de corriente eléctrica continua o alterna de hasta $30\,\text{A}$ es mediante el sensor Hall **ACS712**. El sensor entrega un valor de $2.5\,\text{V}$ para una corriente de $0\,\text{A}$ y a partir de allí incrementa proporcionalmente de acuerdo a la sensibilidad, teniendo una relación lineal entre la salida de voltaje del sensor y la corriente.

A partir de la lectura $V$ podemos calcular la corriente según la siguiente ecuación:
$$I = \frac{V - 2.5}{\text{Sensibilidad}}$$

Buscar el valor de sensibilidad para el modelo de $5\,\text{A}$ y calcular el valor de corriente para una lectura del conversor de $10\text{ bits}$ de Arduino igual a $556$.

### 5)
Para un sistema de riego se requieren higrómetros de suelo. Un higrómetro comercial como el **Capacitive Soil Moisture Sensor v1.2** tiene un rango de salida de $0$ a $3\,\text{V}$. Valores habituales son $2.3\text{-}2.5\,\text{V}$ para sensor totalmente seco (en el aire) y $1.2\text{-}1.3\,\text{V}$ para sensor totalmente húmedo (en el agua). Si se conecta a una entrada analógica de una placa Arduino, ¿cuáles serán los valores que obtendríamos en el programa de lectura?

Con un conversor A/D de $10\text{ bits}$ y rango $0$ a $5\,\text{V}$, el valor digital se calcula como:
$$\text{ADC} = \text{round}\!\left(\frac{V}{5\,\text{V}} \times 1023\right)$$

Aplicado a los valores habituales del sensor:

* Seco ($2.3\text{-}2.5\,\text{V}$): $\approx 471\text{-}512$
* Húmedo ($1.2\text{-}1.3\,\text{V}$): $\approx 246\text{-}266$

### 6)
Uno de los sensores de temperatura más utilizados para valores de hasta $850\,^\circ\text{C}$ es la RTD de platino **Pt100**, la cual es lineal en el rango $-200$ a $850\,^\circ\text{C}$ (ver tabla). El nombre proviene de que su valor a $0\,^\circ\text{C}$ es de $100\,\Omega$. Se desea utilizar para medir temperatura ambiente en el rango de $-10$ a $40\,^\circ\text{C}$. Para ello se arma un divisor resistivo como el mostrado en la figura. La tensión de entrada $V_1$, que está conectada a la entrada analógica `A0` de una placa Arduino, es función de las resistencias del divisor. Calcular la variación de tensión para el rango de temperatura deseado y la amplificación necesaria para lograr aprovechar toda la escala de la entrada analógica.

#### Tabla Pt100

| Temperatura [$^\circ\text{C}$] | Temperatura [$^\circ\text{F}$] | Resistencia [$\Omega$] |
| :---: | :---: | :---: |
| $-200.00$ | $-328.00$ | $18.5201$ |
| $-100.00$ | $-148.00$ | $60.2558$ |
| $0.00$ | $32.00$ | $100.0000$ |
| $100.00$ | $212.00$ | $138.5055$ |
| $200.00$ | $392.00$ | $175.8560$ |
| $300.00$ | $572.00$ | $212.0515$ |
| $400.00$ | $752.00$ | $247.0920$ |
| $500.00$ | $932.00$ | $280.9775$ |
| $600.00$ | $1112.00$ | $313.7080$ |
| $700.00$ | $1292.00$ | $345.2835$ |
| $800.00$ | $1472.00$ | $375.7040$ |
| $850.00$ | $1562.00$ | $390.4811$ |

#### Divisor resistivo

```mermaid
flowchart TD
    VCC(["+5V"]) --> R1["R1 = 100 Ω"]
    R1 --> NODO(("●"))
    NODO --> A0(["A0 (Arduino)"])
    NODO --> PT100["PT100"]
    PT100 --> GND(["0V / GND"])
```

$$V_1 = 5\,\text{V} \cdot \frac{\text{PT100}}{R_1 + \text{PT100}}$$

### 7)
Los motores de paso (*steppers*) bipolares tienen dos arrollamientos y cuatro terminales para su conexionado. Seleccione un driver o controlador adecuado (como el **L298N** o similares) para su control desde una placa Arduino Uno, indicando un posible diagrama de conexionado.