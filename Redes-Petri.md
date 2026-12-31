# Redes de Petri: Fundamentos y Ejercicios Resueltos

---

## 1. Fundamentos matemáticos

### 1.1 Definición formal

Una Red de Petri es una cuádruple $C = (P, T, I, O)$ donde:

* $P = \{p_1, p_2, \ldots, p_n\}$ es el conjunto finito de **plazas** (lugares).
* $T = \{t_1, t_2, \ldots, t_m\}$ es el conjunto finito de **transiciones**, con $P \cap T = \emptyset$ y $P \cup T \neq \emptyset$.
* $I: T \times P \rightarrow \mathbb{N}$ es la función de **entrada** (arcos plaza $\rightarrow$ transición).
* $O: T \times P \rightarrow \mathbb{N}$ es la función de **salida** (arcos transición $\rightarrow$ plaza).

La **marcación** (o markings) es una función $M: P \rightarrow \mathbb{N}$ que asigna a cada plaza la cantidad de fichas (tokens) contenidas. Expresada como vector columna:

$$
M = \big(\mu(p_1),\, \mu(p_2),\, \ldots,\, \mu(p_n)\big)^T
$$

La **matriz de incidencia** se define como:

$$
A = O - I \in \mathbb{Z}^{n \times m}, \qquad a_{ij} = O(p_i, t_j) - I(p_i, t_j)
$$

### 1.2 Habilitación y disparo

Una transición $t_j$ está **habilitada** bajo la marcación $M$ si todas sus plazas de entrada tienen fichas suficientes:

$$
\forall p_i \in P: \quad M(p_i) \ge I(p_i, t_j)
$$

Al dispararse, $t_j$ consume una ficha de cada plaza de entrada y produce una ficha en cada plaza de salida, generando la marcación resultante:

$$
M'(p_i) = M(p_i) - I(p_i, t_j) + O(p_i, t_j)
\qquad \Longleftrightarrow \qquad
M' = M + A \cdot t_j
$$

### 1.3 Ecuación de estado

Dada una secuencia de disparo $\sigma = t_{j_1} t_{j_2} \cdots t_{j_k}$, la marcación alcanzada $M_k$ verifica:

$$
M_k = M_0 + A \cdot \sigma
$$

donde $\sigma \in \mathbb{N}^m$ es el vector de recuento de apariciones de cada transición en la secuencia.

### 1.4 Propiedades formales

| Propiedad | Definición formal |
|-----------|-------------------|
| **k-acotada** | $\exists k \in \mathbb{N} : \forall M \in R(M_0),\ \forall p \in P : M(p) \le k$ |
| **1-segura** | k-acotada con $k = 1$ |
| **Conservativa** | $\exists$ Invariante de plazas $Y > 0$ tal que $Y^T \cdot M = Y^T \cdot M_0,\ \forall M \in R(M_0)$ |
| **Viva** | $\forall t_j \in T,\ \forall M \in R(M_0),\ \exists \sigma \in T^*$ tal que $M \xrightarrow{\sigma}$ y $t_j$ se dispara en alguna extensión de $\sigma$ |
| **Reversible** | $M_0 \in R(M),\ \forall M \in R(M_0)$ |
| **Bloqueo (deadlock)** | $\exists M \in R(M_0)$ sin transiciones habilitadas |

---

## 2. Ejercicios resueltos

### Ejercicio n° 1

Para la red de Petri de la siguiente figura:

```mermaid
flowchart LR
    p1(("p1"))
    t1["t1"]
    p2(("● p2"))
    p3(("● p3"))
    t2["t2"]
    p4(("● p4"))
    t3["t3"]
    t4["t4"]
    t5["t5"]
    p5(("p5"))
    t6["t6"]

    p1 --> t1
    t1 --> p2
    t1 --> p3
    p2 --> t2
    p3 --> t2
    t2 --> p4
    p4 --> t3
    t3 --> p1
    p4 --> t4
    p4 --> t5
    t5 -- "2" --> p5
    p5 -- "2" --> t6
    t6 --> p1

    classDef place fill:#ffffff,stroke:#000000,stroke-width:1.5px;
    classDef trans fill:#ffffff,stroke:#000000,stroke-width:2px;
    class p1,p2,p3,p4,p5 place;
    class t1,t2,t3,t4,t5,t6 trans;
```

*(Nota: `t5` tiene dos arcos paralelos hacia `p5` y `p5` tiene dos arcos paralelos hacia `t6`, representados aquí con peso 2.)*

#### a) Estructura correspondiente

Funciones de entrada y salida (arcos con peso indicado en $I$ y $O$):

* $I$: $I(p_1,t_1)=1$; $I(p_2,t_2)=I(p_3,t_2)=1$; $I(p_4,t_3)=I(p_4,t_4)=I(p_4,t_5)=1$; $I(p_5,t_6)=2$.
* $O$: $O(p_2,t_1)=O(p_3,t_1)=1$; $O(p_4,t_2)=1$; $O(p_1,t_3)=O(p_1,t_6)=1$; $O(p_5,t_5)=2$.

Matriz de incidencia $A = O - I$ (filas $p_1 \ldots p_5$, columnas $t_1 \ldots t_6$):

$$
A = \begin{pmatrix}
-1 & 0 & +1 & 0 & 0 & +1 \\
+1 & -1 & 0 & 0 & 0 & 0 \\
+1 & -1 & 0 & 0 & 0 & 0 \\
0 & +1 & -1 & -1 & -1 & 0 \\
0 & 0 & 0 & 0 & +2 & -2
\end{pmatrix}
$$

Obsérvese que $t_4$ es una transición "sumidero" (solo tiene plaza de entrada): al dispararse destruye una ficha de $p_4$ sin producirla en ninguna parte.

#### b) Marcación como función y como vector

Como función:

$$
M_0(p_1) = 0,\quad M_0(p_2) = 1,\quad M_0(p_3) = 1,\quad M_0(p_4) = 1,\quad M_0(p_5) = 0
$$

Como vector:

$$
M_0 = (0,\, 1,\, 1,\, 1,\, 0)^T
$$

#### c) Transiciones habilitadas

Una transición $t_j$ está habilitada si $M_0(p_i) \ge I(p_i, t_j)$ para toda $p_i$:

| Transición | Plazas de entrada requeridas | ¿Habilitada? |
|------------|------------------------------|--------------|
| $t_1$ | $p_1 \ge 1$ | No ($M_0(p_1) = 0$) |
| $t_2$ | $p_2 \ge 1,\ p_3 \ge 1$ | **Sí** |
| $t_3$ | $p_4 \ge 1$ | **Sí** |
| $t_4$ | $p_4 \ge 1$ | **Sí** |
| $t_5$ | $p_4 \ge 1$ | **Sí** |
| $t_6$ | $p_5 \ge 2$ | No ($M_0(p_5) = 0$) |

**Transiciones habilitadas: $t_2$, $t_3$, $t_4$ y $t_5$.**

#### d) Marcaciones resultantes

**Disparo de $t_5$** sobre $M_0$. La columna $t_5$ de $A$ es $(0,0,0,-1,+2)^T$:

$$
M_1 = M_0 + A \cdot t_5 = (0,1,1,1,0)^T + (0,0,0,-1,2)^T = (0,\, 1,\, 1,\, 0,\, 2)^T
$$

**Disparo de $t_2$** sobre $M_1$. La columna $t_2$ es $(0,-1,-1,+1,0)^T$:

$$
M_2 = M_1 + A \cdot t_2 = (0,1,1,0,2)^T + (0,-1,-1,1,0)^T = (0,\, 0,\, 0,\, 1,\, 2)^T
$$

**Disparo de $t_6$** sobre $M_2$. La columna $t_6$ es $(+1,0,0,0,-2)^T$:

$$
M_3 = M_2 + A \cdot t_6 = (0,0,0,1,2)^T + (1,0,0,0,-2)^T = (1,\, 0,\, 0,\, 1,\, 0)^T
$$

Verificación de habilitación: en $M_2$, $t_6$ requiere $p_5 \ge 2$ y $M_2(p_5) = 2$ ✓. En $M_3$, $t_1$ vuelve a habilitarse ($p_1 = 1$).

---

### Ejercicio n° 2

En la siguiente red de Petri marcada:

```mermaid
flowchart TD
    p1(("● p1"))
    t1["t1"]
    t2["t2"]
    p2(("p2"))
    p3(("p3"))
    p4(("p4"))
    t3["t3"]
    t4["t4"]
    t5["t5"]

    p1 --> t1
    p1 --> t2
    t1 --> p2
    t2 --> p3
    t2 --> p4
    p2 --> t3
    p3 --> t4
    p4 --> t5
    t3 --> p1
    t4 --> p1
    t5 --> p1

    classDef place fill:#ffffff,stroke:#000000,stroke-width:1.5px;
    classDef trans fill:#ffffff,stroke:#000000,stroke-width:2px;
    class p1,p2,p3,p4 place;
    class t1,t2,t3,t4,t5 trans;
```

Matriz de incidencia (filas $p_1 \ldots p_4$, columnas $t_1 \ldots t_5$):

$$
A = \begin{pmatrix}
-1 & -1 & +1 & +1 & +1 \\
+1 & 0 & -1 & 0 & 0 \\
0 & +1 & 0 & -1 & 0 \\
0 & +1 & 0 & 0 & -1
\end{pmatrix}
$$

#### a) Secuencia de marcaciones para $t_1, t_3, t_2, t_4, t_5, t_2, t_4, t_5$

Partiendo de $M_0 = (1,0,0,0)^T$ y aplicando $M_{k} = M_{k-1} + A \cdot t_{j_k}$:

| Paso | Disparo | Marcación resultante |
|------|---------|----------------------|
| 0 | — | $(1, 0, 0, 0)$ |
| 1 | $t_1$ | $(0, 1, 0, 0)$ |
| 2 | $t_3$ | $(1, 0, 0, 0)$ |
| 3 | $t_2$ | $(0, 0, 1, 1)$ |
| 4 | $t_4$ | $(1, 0, 0, 1)$ |
| 5 | $t_5$ | $(2, 0, 0, 0)$ |
| 6 | $t_2$ | $(1, 0, 1, 1)$ |
| 7 | $t_4$ | $(2, 0, 0, 1)$ |
| 8 | $t_5$ | $(3, 0, 0, 0)$ |

Secuencia de marcaciones:

$$
(1,0,0,0) \rightarrow (0,1,0,0) \rightarrow (1,0,0,0) \rightarrow (0,0,1,1) \rightarrow (1,0,0,1) \rightarrow (2,0,0,0) \rightarrow (1,0,1,1) \rightarrow (2,0,0,1) \rightarrow (3,0,0,0)
$$

Todos los disparos son legítimos (cada transición estaba habilitada en su marcación previa).

#### b) Secuencia de transiciones dada la secuencia de marcaciones

Dada $(2,0,0,0) \rightarrow (1,1,0,0) \rightarrow (0,1,1,1) \rightarrow (1,1,0,1)$:

1. $(2,0,0,0) \rightarrow (1,1,0,0)$: $p_1$ pierde 1 ficha, $p_2$ gana 1 → coincide exactamente con la columna de $t_1$: $(-1,+1,0,0)^T$. **Dispara $t_1$.**
2. $(1,1,0,0) \rightarrow (0,1,1,1)$: $p_1$ pierde 1, $p_3$ y $p_4$ ganan 1 → columna de $t_2$: $(-1,0,+1,+1)^T$. **Dispara $t_2$.**
3. $(0,1,1,1) \rightarrow (1,1,0,1)$: $p_3$ pierde 1, $p_1$ gana 1 → columna de $t_4$: $(+1,0,-1,0)^T$. **Dispara $t_4$.**

**Secuencia de transiciones: $t_1,\ t_2,\ t_4$.**

#### c) ¿Por qué la red es "no acotada"?

Considérese la secuencia cíclica $\sigma = (t_2\, t_4\, t_5)^k$ para $k \in \mathbb{N}$:

$$
M_0 = (1,0,0,0) \xrightarrow{t_2} (0,0,1,1) \xrightarrow{t_4} (1,0,0,1) \xrightarrow{t_5} (2,0,0,0)
$$

Cada repetición del ciclo consume **una** ficha de $p_1$ (vía $t_2$) pero devuelve **dos** fichas a $p_1$ (vía $t_4$ y $t_5$, pues $t_2$ produce fichas tanto en $p_3$ como en $p_4$). En general:

$$
\mu(p_1)\big((t_2 t_4 t_5)^k\big) = 1 + k
$$

Por lo tanto, para todo $k \in \mathbb{N}$ existe una marcación alcanzada con $\mu(p_1) > k$: **no existe cota $k$ tal que $M(p_1) \le k$ para toda $M$ alcanzable**, y la red es **no acotada**. Formalmente, el vector de recuento $\sigma = (k, 0, k, k, k)^T$ vía la ecuación de estado muestra crecimiento lineal no acotado en $p_1$.

---

### Ejercicio n° 3

En la siguiente red de Petri:

```mermaid
flowchart TD
    t1["t1"]
    p1(("● p1"))
    t2["t2"]
    t3["t3"]
    t4["t4"]
    p2(("p2"))
    p3(("p3"))
    p4(("p4"))
    t5["t5"]
    t6["t6"]
    t7["t7"]

    p1 --> t1
    t1 --> p1
    p1 --> t2
    p1 --> t3
    p1 --> t4
    t2 --> p2
    t3 --> p3
    t4 --> p4
    p2 --> t5
    t5 --> p2
    p3 --> t6
    t6 --> p1
    p4 --> t7
    t7 --> p1

    classDef place fill:#ffffff,stroke:#000000,stroke-width:1.5px;
    classDef trans fill:#ffffff,stroke:#000000,stroke-width:2px;
    class p1,p2,p3,p4 place;
    class t1,t2,t3,t4,t5,t6,t7 trans;
```

#### ¿Se podrá alcanzar la marcación inicial?

**Sí.** Partiendo de $M_0 = (1,0,0,0)^T$ existen al menos tres secuencias que retornan a $M_0$:

1. $t_3, t_6$: $(1,0,0,0) \xrightarrow{t_3} (0,0,1,0) \xrightarrow{t_6} (1,0,0,0)$.
2. $t_4, t_7$: $(1,0,0,0) \xrightarrow{t_4} (0,0,0,1) \xrightarrow{t_7} (1,0,0,0)$.
3. $t_1$ (auto-loop): $(1,0,0,0) \xrightarrow{t_1} (1,0,0,0)$, la marcación no cambia.

La red es **conservativa** con invariante de plazas $Y = (1,1,1,1)^T$: toda transición consume exactamente una ficha y produce exactamente una, por lo que $\sum_i \mu(p_i) = 1$ en toda marcación alcanzable (la red es 1-segura).

#### Inconveniente si representara un sistema de control real

Si se dispara $t_2$, el token queda atrapado en $p_2$: la única transición con entrada en $p_2$ es $t_5$, y su única salida es $p_2$ (auto-loop). Desde la marcación $M = (0,1,0,0)^T$:

$$
\text{Habilitadas: } t_5 \text{ (únicamente)}, \qquad t_5: (0,1,0,0) \xrightarrow{t_5} (0,1,0,0)
$$

El sistema entra en un **punto de no retorno**: el proceso queda secuestrado en $p_2$ reproduciendo indefinidamente $t_5$ sin progreso (bloqueo operativo con ciclo inútil). Las ramas $t_3/t_6$ y $t_4/t_7$ sí retornan a $p_1$, pero la rama $t_2$ es absorbing state.

#### Solución

Agregar una transición de retorno desde $p_2$ hacia $p_1$ (por ejemplo $t_5': p_2 \rightarrow p_1$), de modo que todo el token pueda circular entre las plazas y el sistema no presente estados absorbing no deseados. Alternativamente, suprimir la rama $t_2$/$p_2$ si no forma parte de la especificación del proceso controlado.

---

### Ejercicio n° 4: La exclusión mutua

**Problema:** modelar el mecanismo de exclusión mutua aplicado a dos procesos que comparten un archivo, de forma que no puedan acceder simultáneamente al mismo.

#### Modelado

Se modela el recurso compartido (el archivo) con una plaza binaria: una ficha significa "recurso libre". Cada proceso posee un lugar de "puede entrar" y un lugar de "en sección crítica".

**Conjunto de plazas:**

$$
P = \{R,\ L_1,\ L_2,\ C_1,\ C_2\}
$$

* $R$: recurso (archivo) libre.
* $L_i$: proceso $i$ habilitado para solicitar acceso.
* $C_i$: proceso $i$ en sección crítica (accediendo al archivo).

**Marcación inicial:**

$$
M_0 = (1,\, 1,\, 1,\, 0,\, 0)^T
$$

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{entrar,1}$ | $L_1, R$ | $C_1$ | Proceso 1 entra a la sección crítica |
| $t_{salir,1}$ | $C_1$ | $L_1, R$ | Proceso 1 sale y libera el recurso |
| $t_{entrar,2}$ | $L_2, R$ | $C_2$ | Proceso 2 entra a la sección crítica |
| $t_{salir,2}$ | $C_2$ | $L_2, R$ | Proceso 2 sale y libera el recurso |

#### Verificación de la exclusión mutua

El invariante de plazas $Y = (1, 0, 0, 1, 1)^T$ sobre $\{R, C_1, C_2\}$ satisface:

$$
Y^T \cdot M = \mu(R) + \mu(C_1) + \mu(C_2) = 1 \qquad \forall M \in R(M_0)
$$

Puesto que $t_{entrar,1}$ y $t_{entrar,2}$ compiten por la ficha de $R$ (ambas requieren $\mu(R) \ge 1$), **nunca pueden estar marcadas $C_1$ y $C_2$ simultáneamente**: si $\mu(C_1) = 1$ entonces $\mu(R) = 0$ y $t_{entrar,2}$ queda inhabilitada. La exclusión mutua está garantizada estructuralmente.

---

### Ejercicio n° 5: El problema del productor y el consumidor

Sean 2 procesos que comparten un buffer o depósito intermedio con el fin de "amortiguar" las diferencias ocasionales de velocidad. Un proceso productor crea objetos y los coloca en el buffer. Un proceso consumidor espera hasta que haya un objeto en el buffer, lo saca y lo consume.

#### a) Modelado con un productor y un consumidor (buffer ilimitado)

**Plazas:**

$$
P = \{V,\ L\}
$$

* $V$: plazas libres del buffer (capacidad disponible).
* $L$: objetos llenos (productos disponibles para consumir).

**Marcación inicial:** $M_0 = (\infty, 0)^T$ (buffer vacío; en la práctica se modela con capacidad finita, véase inciso c).

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{producir}$ | $V$ | $L$ | El productor coloca un objeto en el buffer |
| $t_{consumir}$ | $L$ | $V$ | El consumidor retira y consume un objeto |

El productor se bloquea cuando $V = 0$ (buffer lleno) y el consumidor cuando $L = 0$ (buffer vacío).

#### b) Caso con $n$ productores y $m$ consumidores

La estructura de la red **no cambia**: se agregan $n$ instancias paralelas de $t_{producir}$ y $m$ instancias paralelas de $t_{consumir}$, todas compartiendo las mismas plazas $V$ y $L$.

$$
P = \{V, L\}, \quad T = \{t^{(1)}_{producir}, \ldots, t^{(n)}_{producir},\ t^{(1)}_{consumir}, \ldots, t^{(m)}_{consumir}\}
$$

Las plazas actúan como variables de condición: $V$ cuenta la capacidad libre y $L$ el inventario. El invariante $Y = (1,1)^T$ garantiza:

$$
\mu(V) + \mu(L) = \text{capacidad total del buffer} \qquad \forall M \in R(M_0)
$$

#### c) Productor, consumidor y buffer de capacidad $k$

**Plazas:**

$$
P = \{V, L\}
$$

* $V$: espacios libres del buffer.
* $L$: posiciones ocupadas del buffer.

**Marcación inicial:**

$$
M_0 = (k,\, 0)^T
$$

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{producir}$ | $V$ | $L$ | Productor deposita un objeto (requiere espacio libre) |
| $t_{consumir}$ | $L$ | $V$ | Consumidor retira un objeto (requiere objeto disponible) |

**Invariantes:**

$$
\mu(V) + \mu(L) = k \qquad \forall M \in R(M_0)
$$

* Si $\mu(L) = k$ (buffer lleno): $t_{producir}$ inhabilitada → el productor **espera** (esto resuelve la parada del consumidor cuando el buffer es finito).
* Si $\mu(V) = k$ (buffer vacío): $t_{consumir}$ inhabilitada → el consumidor **espera**.

La red es 2-acotada por par $(\mu(V), \mu(L))$ con $\mu(V) \le k$ y $\mu(L) \le k$, y viva salvo los bloqueos intencionales por llenado/vaciado.

---

### Ejercicio n° 6: El problema de la lectura y la escritura

Considere el problema de los lectores y escritores que comparten un archivo. Los procesos lectores tienen acceso al objeto sólo para ver su estado, sin posibilidad de modificarlo; se admite que varios tengan acceso simultáneamente. Los escritores pueden modificar el objeto, por lo que deben excluirse mutuamente entre sí y además excluir a todos los lectores.

#### a) Modelo para 2 lectores y 2 escritores

**Plazas:**

$$
P = \{L, E, A_1, A_2, B_1, B_2\}
$$

* $L$: permiso de lectura (2 fichas: permiten hasta 2 lectores concurrentes).
* $E$: mutex de escritura (1 ficha).
* $A_i$: lector $i$ activo (0 fichas).
* $B_j$: escritor $j$ activo (0 fichas).

**Marcación inicial:** $M_0 = (2,\, 1,\, 0,\, 0,\, 0,\, 0)^T$.

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{leer,i}$ | $L$ | $A_i$ | Lector $i$ comienza a leer ($i = 1, 2$) |
| $t_{fin\_lectura,i}$ | $A_i$ | $L$ | Lector $i$ termina de leer |
| $t_{escribir,j}$ | $E,\ L^{(2)}$ | $B_j$ | Escritor $j$ entra (consume $E$ y las 2 fichas de $L$) |
| $t_{fin\_escritura,j}$ | $B_j$ | $E,\ L^{(2)}$ | Escritor $j$ sale (devuelve $E$ y las 2 fichas de $L$) |

**Mecanismo de exclusión lector–escritor:** la transición $t_{escribir,j}$ tiene arco de peso 2 desde $L$ (ambas fichas de lectura). Un escritor solo puede entrar cuando $\mu(L) = 2$, es decir, cuando **ningún lector está activo** (cada lector activo consume una ficha de $L$). Al entrar, el escritor drena $L$ a 0, inhabilitando $t_{leer,1}$ y $t_{leer,2}$ (nuevos lectores bloqueados). Al salir, devuelve las 2 fichas, rehabilitando a los lectores.

**Exclusión escritor–escritor:** garantizada por $E$ con una sola ficha (mutua exclusión clásica, Ejercicio 4).

**Invariantes:**

$$
\mu(L) + 2\big(\mu(A_1) + \mu(A_2)\big) = 2, \qquad
\mu(E) + \mu(B_1) + \mu(B_2) = 1
$$

#### b) Caso con $n$ lectores conocidos

Se generaliza el arco de peso: $t_{escribir,j}$ consume $n$ fichas de $L$ (con $\mu_0(L) = n$) y devuelve $n$ al salir. El escritor entra solo cuando $\mu(L) = n$ (cero lectores activos) y drena $L$ a 0 durante su escritura.

$$
M_0 = (n,\, 1,\, \underbrace{0,\ldots,0}_{n\ \text{lectores}},\, \underbrace{0,\ldots,0}_{m\ \text{escritores}})^T
$$

**¿Qué sucede si la cantidad de lectores no es conocida?**

Una Red de Petri ordinary (P/T) tiene arcos con pesos fijos: no puede expressar "consumir todas las fichas disponibles de $L$" cuando $n$ es dinámico e infinito. En ese caso se requiere:

1. **Redes de Petri de alto nivel** (colored, con variables de conjunto) o
2. Un **mecanismo externo de conteo** (semáforo implementado en software), o
3. Reducir el problema: modelar la detección de "último lector" con plazas auxiliares $PRIMER\_LECTOR$ / $ULTIMO\_LECTOR$ que requieren conocer $n$ estáticamente.

Con $n$ desconocido, la exclusión mutua lector–escritor **no es modelable de forma finita** con arcos P/T estándar.

---

### Ejercicio n° 7: Ejercicio de los carros

Dos carros se encuentran inicialmente en las posiciones $A$ y $C$, donde sendos dispositivos detectan su presencia. Al presionar el interruptor $M$ ambos carros se desplazan a la derecha hasta llegar a las posiciones $B$ y $D$, donde otros dispositivos similares detectan la llegada de los carros. A partir de allí emprenden el regreso simultáneamente: solo partirán cuando ambos carros se encuentren en el extremo derecho. Al llegar ambos carros nuevamente a $A$ y $C$ se repetirá el proceso pulsando el interruptor $M$.

```mermaid
flowchart LR
    subgraph CTRL ["Interruptor"]
        M["M (Inicio)"]
    end
    subgraph VIA1 ["Carro 1 (T1)"]
        direction LR
        A["Sensor A"] <-->|"l1 ← | → r1"| B["Sensor B"]
    end
    subgraph VIA2 ["Carro 2 (T2)"]
        direction LR
        C["Sensor C"] <-->|"l2 ← | → r2"| D["Sensor D"]
    end
    M -.-> A
    M -.-> C
```

#### Modelado

**Plazas:**

$$
P = \{A,\ C,\ B,\ D\}
$$

* $A$: carro 1 en posición izquierda (sensor A ocupado).
* $C$: carro 2 en posición izquierda (sensor C ocupado).
* $B$: carro 1 en posición derecha (sensor B ocupado).
* $D$: carro 2 en posición derecha (sensor D ocupado).

**Marcación inicial:**

$$
M_0 = (1,\, 1,\, 0,\, 0)^T
$$

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{ida}$ (interruptor $M$) | $A,\ C$ | $B,\ D$ | Ambos carros avanzan a la derecha |
| $t_{vuelta}$ | $B,\ D$ | $A,\ C$ | Ambos carros regresan (solo si ambos llegaron) |

#### Análisis

* La transición $t_{vuelta}$ requiere fichas **simultáneas** en $B$ y $D$: modela exactamente la condición "solo partirán cuando ambos carros se encuentren en el extremo derecho".
* La red es **1-segura** y **viva** salvo el estado inicial (que requiere la pulsación de $M$): desde $M_0$, $t_{ida}$ habilita el ciclo completo $A,C \rightarrow B,D \rightarrow A,C$, retornando a $M_0$ (red **reversible**).
* El invariante $Y = (1,1,1,1)^T$ confirma conservación: exactamente 2 fichas en todo momento (una por carro).

---

### Ejercicio n° 8: Atención de clientes de un restaurante

El cliente realiza un pedido a un mozo. Para que el pedido sea atendido, el mozo debe estar libre. Una vez realizado el pedido, el cliente debe esperar hasta que el plato solicitado sea preparado. Para que el plato esté listo, debe ingresar en la cocina, habrá un tiempo de preparación y recién entonces estará listo. Una vez que el plato está listo y el mozo libre, será servido al cliente, que recién entonces podrá comenzar a comer.

#### Modelado

**Plazas:**

$$
P = \{C,\ ML,\ MS,\ PED,\ COC,\ PL,\ COM\}
$$

* $C$: cliente presente con su pedido por registrar (1 ficha inicial).
* $ML$: mozo libre (1 ficha inicial).
* $MS$: mozo ocupado atendiendo/sirviendo.
* $PED$: pedido registrado, esperando ingresar a cocina.
* $COC$: plato en preparación en la cocina.
* $PL$: plato listo para servir.
* $COM$: cliente comiendo.

**Marcación inicial:**

$$
M_0 = (1,\, 1,\, 0,\, 0,\, 0,\, 0,\, 0)^T
$$

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{pedir}$ | $C,\ ML$ | $PED,\ MS$ | Cliente registra pedido; mozo pasa a ocupado |
| $t_{cocina}$ | $PED$ | $COC$ | El plato ingresa a la cocina |
| $t_{preparar}$ | $COC$ | $PL$ | Tiempo de preparación (transición **temporizada** en HPSim) |
| $t_{servir}$ | $PL,\ MS$ | $COM,\ ML$ | Plato servido; mozo queda libre |
| $t_{comer}$ | $COM$ | $C'$ (fin) | Cliente termina de comer |

#### Secuencia típica de disparo

$$
t_{pedir} \rightarrow t_{cocina} \rightarrow t_{preparar} \rightarrow t_{servir} \rightarrow t_{comer}
$$

Marcaciones intermedias:

$$
(1,1,0,0,0,0,0) \xrightarrow{t_{pedir}} (0,0,1,1,0,0,0) \xrightarrow{t_{cocina}} (0,0,1,0,1,0,0) \xrightarrow{t_{preparar}} (0,0,1,0,0,1,0) \xrightarrow{t_{servir}} (0,1,0,0,0,0,1)
$$

Obsérvese que $t_{servir$ requiere $PL$ **y** $MS$: si el mozo aún no terminó otra atención, el plato listo espera en $PL$ (el cliente espera), modelando la condición "plato listo **y** mozo libre".

---

### Ejercicio n° 9: Sistema de control de llenado de tanque

El tanque posee un sensor de baja ($S_b$) que se activa cuando el nivel de agua es menor al mínimo admisible y un sensor de alta ($S_a$) que se activa si el nivel alcanza el máximo permitido. La descarga se realiza mediante la apertura de una válvula ($V$) y el llenado proviene de una cisterna a través de una bomba hidráulica ($B$). Es condición necesaria que la cisterna esté llena para que la bomba pueda encenderse ($B_{on}$); de lo contrario la bomba se mantendrá apagada ($B_{off}$).

```mermaid
flowchart LR
    CIST["Cisterna"] --> BOMBA["Bomba de agua (B)"]
    BOMBA -->|"Flujo de entrada"| TANQUE["Tanque<br/>• Nivel máximo (Sa)<br/>• Nivel mínimo (Sb)"]
    CTRL["Controlador"] <--> TANQUE
    TANQUE --> VALV["Válvula de vaciado (V)"]
    VALV -->|"Flujo de salida"| SALIDA(["Descarga"])
```

#### Modelado

**Plazas:**

$$
P = \{CIS,\ NB,\ NA,\ BON,\ BOFF,\ TC,\ TV\}
$$

* $CIS$: cisterna llena (1 ficha inicial: condición necesaria para $B_{on}$).
* $NB$: nivel por debajo del mínimo ($S_b$ activo).
* $NA$: nivel en el máximo ($S_a$ activo).
* $BON$: bomba encendida.
* $BOFF$: bomba apagada (1 ficha inicial).
* $TC$: tanque en proceso de llenado (transición temporizada).
* $TV$: tanque en proceso de vaciado (válvula abierta, temporizada).

**Marcación inicial:** $M_0 = (1,\, 1,\, 0,\, 0,\, 1,\, 0,\, 0)^T$ (nivel bajo, bomba apagada, cisterna llena).

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{encender}$ | $NB,\ CIS,\ BOFF$ | $BON,\ BOFF$ | $B_{on}$: nivel bajo **y** cisterna llena |
| $t_{apagar}$ | $NA,\ BON$ | $BOFF,\ BON$ | $B_{off}$: nivel máximo alcanzado |
| $t_{llenar}$ | $BON$ | $TC$ | Llenado en curso (temporizada) |
| $t_{nivel\_alto}$ | $TC$ | $NA$ | Fin del llenado: $S_a$ activo |
| $t_{abrir\_valvula}$ | $NA$ | $TV$ | Apertura de $V$ para descarga |
| $t_{nivel\_bajo}$ | $TV$ | $NB$ | Fin de la descarga: $S_b$ activo → nuevo ciclo |

#### Ciclo de operación

$$
NB \xrightarrow{t_{encender}} BON \xrightarrow{t_{llenar}} TC \xrightarrow{t_{nivel\_alto}} NA \xrightarrow{t_{abrir\_valvula}} TV \xrightarrow{t_{nivel\_bajo}} NB
$$

* Si la cisterna **no** está llena ($\mu(CIS) = 0$), $t_{encender}$ permanece inhabilitada: la bomba se mantiene apagada ($B_{off}$), respetando la condición necesaria del enunciado.
* Con temporizadores en HPSim, $t_{llenar}$ y $t_{nivel\_bajo}$ modelan los tiempos físicos de llenado y vaciado; el mismo recurso de timer puede compartirse entre ambas con una plaza $TIMER$ de una ficha.
* La red es **viva y reversible**: el ciclo $NB \leftrightarrow NA$ se repite indefinidamente mientras exista agua en la cisterna.

---

### Ejercicio n° 10: La cena de los filósofos

Cinco filósofos alternativamente comen y piensan. Están sentados a una mesa redonda con comida china en abundancia. Entre cada filósofo hay un palillo chino, pero para comer se deben disponer de dos palillos (el de su derecha y el de su izquierda). El problema ocurre cuando todos toman el palillo de su izquierda y esperan por el de su derecha: situación de **bloqueo** (deadlock) por mala sincronización en la ocupación de recursos.

#### Modelado

**Plazas:**

$$
P = \{F_1, \ldots, F_5,\ P_1, \ldots, P_5\}
$$

* $F_i$: filósofo $i$ en estado "pensando" (1 ficha inicial cada uno).
* $P_i$: palillo $i$ disponible (1 ficha inicial cada uno). El palillo $P_i$ está entre el filósofo $i$ y el $i+1$.

**Marcación inicial:**

$$
M_0 = (1,1,1,1,1,\ 1,1,1,1,1)^T
$$

**Transiciones (esquema con toma de palillos):**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{tomar\_izq,i}$ | $P_i$ | $TI_i$ | Filósofo $i$ toma el palillo izquierdo |
| $t_{tomar\_der,i}$ | $P_{i+1}$ | $TD_i$ | Filósofo $i$ toma el palillo derecho |
| $t_{comer,i}$ | $TI_i,\ TD_i$ | $F_i^{comer}$ | Come (ambos palillos en uso) |
| $t_{pensar,i}$ | $F_i^{comer}$ | $F_i,\ P_i,\ P_{i+1}$ | Devuelve palillos y vuelve a pensar |

con $i+1$ módulo 5 (el filósofo 5 toma $P_5$ y $P_1$).

#### Escenario de bloqueo (deadlock)

Si los cinco filósofos disparan simultáneamente $t_{tomar\_izq,i}$:

$$
M = (0,0,0,0,0,\ 0,0,0,0,0)^T \text{ en } P,\qquad TI_1 = TI_2 = \cdots = TI_5 = 1
$$

Cada filósofo retiene $P_i$ (su izquierdo) y espera $P_{i+1}$ (el derecho del vecino), que está retenido por el propio vecino. Ninguna transición $t_{comer,i}$ está habilitada (falta $TD_i$) y no existe ninguna otra transición habilitada: **deadlock**. Los cinco "morirán de hambre".

#### Marcación posible que evita el bloqueo

Una marcación segura es aquella donde **a lo sumo 4 filósofos compiten por palillos** y siempre existe al menos un palillo libre en la mesa. Por ejemplo, impedir que dos vecinos adyacentes retengan palillos simultáneamente mediante una plaza adicional $MAX\_4$ con 4 fichas que deben consumirse antes de $t_{tomar\_izq,i}$:

$$
t_{tomar\_izq,i}:\ \{MAX\_4\} \cup \{P_i\} \rightarrow \{TI_i\} \cup \{MAX\_4\ \text{devuelta al } t_{pensar,i}\}
$$

Alternativas clásicas de solución: (1) regla asimérica —el filósofo 5 toma primero el derecho—, (2) límite de comensales concurrentes, (3) protocolo con liberación de ambos palillos ante espera fallida (rollback).

---

### Ejercicio n° 11: Línea de armado de microcomputadoras

Cinco unidades: (1) monitores, (2) teclados, (3) cajas y fuentes, (4) placas de CPU, (5) ensamble. Cada unidad (1–4) siempre tiene trabajo de armado. Al terminar un módulo deben entregarlo a la unidad de ensamble y **no pueden reiniciar el armado hasta que ensamble reciba el módulo anterior**. Ensamble recibe los módulos y arma conjuntos.

#### Modelado

**Plazas:**

$$
P = \{L_1, L_2, L_3, L_4,\ E_1, E_2, E_3, E_4,\ A,\ P_1, P_2, P_3, P_4,\ CONJ\}
$$

* $L_i$ (1 ficha inicial): unidad $i$ libre para armar.
* $E_i$ (0): unidad $i$ terminó su módulo y espera que ensamble lo reciba.
* $A$ (1 ficha inicial): capacidad de ensamble disponible para recibir un módulo.
* $P_i$ (0): módulo $i$ recibido en el búfer de ensamble.
* $CONJ$ (0): conjunto ensamblado terminado.

**Marcación inicial:**

$$
M_0 = (\underbrace{1,1,1,1}_{L},\ \underbrace{0,0,0,0}_{E},\ 1,\ \underbrace{0,0,0,0}_{P},\ 0)^T
$$

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{armar,i}$ | $L_i$ | $E_i$ | Unidad $i$ arma un módulo |
| $t_{recibir,i}$ | $E_i,\ A$ | $L_i,\ P_i$ | Ensamble recibe el módulo $i$; unidad $i$ queda libre |
| $t_{ensamblar}$ | $P_1,\ P_2,\ P_3,\ P_4$ | $CONJ,\ A$ | Se arma el conjunto con los 4 módulos; ensamble vuelve a estar disponible |

#### Análisis

* La restricción "no pueden reiniciar hasta que ensamble reciba el módulo anterior" se modela con $E_i$: tras $t_{armar,i}$, la unidad queda esperando $t_{recibir,i}$, que requiere la ficha de $A$.
* $t_{ensamblar}$ exige los **cuatro** módulos en el búfer ($P_1$–$P_4$): modela que el conjunto se arma con un monitor, un teclado, una caja/fuente y una placa de CPU.
* Invariante de plazas: $\mu(L_1)+\mu(E_1) = 1$ para cada $i$ (cada unidad está en exactamente uno de los dos estados), y $\sum_{i=1}^{4} \big(\mu(P_i)\big) + \mu(A) \le 1$ acota el búfer.
* La red es **viva**: cada ciclo $t_{armar,i} \rightarrow t_{recibir,i} \rightarrow \cdots \rightarrow t_{ensamblar}$ puede repetirse indefinidamente.

---

### Ejercicio n° 12: Estaciones remotas de medición meteorológica

Cuatro estaciones remotas miden temperatura, humedad, presión y (si lloviera) milímetros de agua, guardando la información en un archivo. Cada estación tiene cuatro dispositivos de medición y un quinto que determina si llueve. Si las mediciones no son leídas por la estación luego de un cierto período, el valor es considerado "viejo" y debe efectuarse una nueva medición. Existe una central que pide información a las estaciones sobre el estado actual del tiempo.

#### Modelado (por estación $s \in \{1,2,3,4\}$)

**Plazas por estación:**

$$
P_s = \{DATO_s,\ VIEJO_s,\ MED_s\}
$$

* $DATO_s$ (1 ficha inicial): medición disponible y fresca en la estación $s$.
* $VIEJO_s$ (0): el valor dejó de ser leído a tiempo y se considera viejo.
* $MED_s$ (0): nueva medición en curso.

**Plazas globales:**

$$
P_G = \{LLUVIA,\ PEDIDO\_CENTRAL, TIMER\}
$$

* $LLUVIA$ (0 o 1 según el quinto dispositivo): determina si se registra la medición de milímetros de agua.
* $PEDIDO\_CENTRAL$ (0): solicitud externa de información.
* $TIMER$ (1 ficha): temporizador compartido para el período de validez.

**Transiciones por estación:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{medir,s}$ | $TIMER,\ MED_s$ | $DATO_s,\ TIMER$ | Nueva medición (temporizada: período de medición) |
| $t_{envejecer,s}$ | $DATO_s,\ TIMER$ | $VIEJO_s,\ TIMER$ | Transición **temporizada**: si $DATO_s$ no es leída en $T$ segundos, el valor envejece |
| $t_{leer,s}$ | $DATO_s$ (o $VIEJO_s \rightarrow MED_s$) | archivo / $MED_s$ | La estación lee el dato y lo guarda; si estaba viejo, inicia nueva medición |

**Transiciones globales:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{llueve}$ | (sensor de lluvia) | $LLUVIA$ | Activa la medición de milímetros de agua |
| $t_{pedido}$ | (solicitud externa) | $PEDIDO\_CENTRAL$ | La central pide el estado actual |
| $t_{informar,s}$ | $PEDIDO\_CENTRAL,\ DATO_s$ | $PEDIDO\_CENTRAL,\ DATO_s$ | La estación $s$ envía su dato fresco a la central (lectura que reinicia el timer) |

#### Análisis

* La transición $t_{envejecer,s}$ es **temporizada** (en HPSim, con duración $T$): modela exactamente el requisito "si las mediciones no son leídas luego de un cierto período, el valor es considerado viejo".
* La lectura por parte de la central ($t_{informar,s}$) o por la propia estación ($t_{leer,s}$) **consume** $DATO_s$ antes de que venza el timer, cancelando el envejecimiento: la lectura reinicia el ciclo de frescura.
* Si lloviera ($LLUVIA$ marcada), se habilita la medición adicional del quinto dispositivo; en caso contrario esa rama permanece inhabilitada.
* Con 4 estaciones, la red total es la unión disjointa de las cuatro subs-redes más las plazas globales, sincronizadas por $PEDIDO\_CENTRAL$ y $TIMER$.

---

### Ejercicio n° 13: Sistema expendedor con tres procesos y dos operadores

El sistema expendedor tiene tres procesos $M_1$, $M_2$ y $M_3$, y dos operadores $F_1$ y $F_2$. El operador $F_1$ puede manejar $M_1$ y $M_2$; el operador $F_2$ puede manejar $M_1$ y $M_3$. Las órdenes requieren dos procesos en cascada: primero $M_1$ y luego $M_2$ o $M_3$.

#### Modelado

**Plazas:**

$$
P = \{M1L,\ M2L,\ M3L,\ F1L,\ F2L,\ ORDEN,\ P1,\ PEND2,\ PEND3,\ FIN\}
$$

* $M1L, M2L, M3L$ (1 ficha inicial cada una): máquinas libres.
* $F1L, F2L$ (1 ficha inicial cada uno): operadores libres.
* $ORDEN$ (0): orden de trabajo pendiente de asignar.
* $P1$ (0): orden procesada por $M_1$, pendiente de $M_2$ o $M_3$.
* $PEND2, PEND3$ (0): orden en proceso cascadeado por $M_2$ o $M_3$ respectivamente.
* $FIN$ (0): orden completada.

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{nueva}$ | — | $ORDEN$ | Llega una nueva orden |
| $t_{asig\_M1F1}$ | $ORDEN,\ M1L,\ F1L$ | $P1$ | $F_1$ opera $M_1$ con la orden |
| $t_{asig\_M1F2}$ | $ORDEN,\ M1L,\ F2L$ | $P1$ | $F_2$ opera $M_1$ con la orden (alternativa) |
| $t_{M2}$ | $P1,\ M2L,\ F1L$ | $PEND2$ | Cascadeado por $M_2$ bajo $F_1$ |
| $t_{M3}$ | $P1,\ M3L,\ F2L$ | $PEND3$ | Cascadeado por $M_3$ bajo $F_2$ |
| $t_{fin2}$ | $PEND2$ | $FIN,\ M2L,\ F1L$ | Orden terminada; recursos liberados |
| $t_{fin3}$ | $PEND3$ | $FIN,\ M3L,\ F2L$ | Orden terminada; recursos liberados |

#### Análisis

* $M_1$ es un **recurso contendido**: las transiciones $t_{asig\_M1F1}$ y $t_{asig\_M1F2}$ compiten por $M1L$ (elección no determinista entre operadores).
* $M_2$ solo puede ser operado por $F_1$ y $M_3$ solo por $F_2$: si $F_1$ queda ocupado en $M_1$, las órdenes cascadeadas por $M_2$ esperan (aunque $M_2$ esté libre).
* La cascada $M_1 \rightarrow (M_2 \vee M_3)$ se modela con $P1$ como place de sincronización entre ambas etapas.
* Invariantes: $\mu(M1L) + \mu(\text{órdenes en } M1) = 1$; ídem para $F1L$ y $F2L$ con sus máquinas asignables.

---

### Ejercicio n° 14: Cadena de producción con horno y cinta buffer

Una cadena de producción está compuesta por dos cintas transportadoras, un horno y una máquina envasadora. Los productos ingresan por la cinta A, son horneados y luego envasados. La cinta B transporta los productos del horno a la envasadora y sirve como almacenamiento transitorio con capacidad de cien productos en caso de detención de la envasadora. Sensores detectan el estado operativo de la cadena. Se utiliza un mismo *timer* para controlar el tiempo de horneado y el tiempo necesario para vaciar la mitad del contenido de la cinta B cuando se han acumulado cien productos.

#### Modelado

**Plazas:**

$$
P = \{ENT, HOR, CINTA_B, ENV, TIMER, LLENA\_B, VACIANDO\}
$$

* $ENT$ (0): productos detectados en la cinta A (por sensor de entrada).
* $HOR$ (0): producto en el horno (capacidad 1 por simplificación; puede ampliarse).
* $CINTA_B$ (0, capacidad máxima 100): búfer transitorio entre horno y envasadora.
* $ENV$ (0): producto en la envasadora.
* $TIMER$ (1 ficha inicial): temporizador compartido (horneado y vaciado).
* $LLENA\_B$ (0): sensor de cinta B llena (100 productos) activado.
* $VACIANDO$ (0): vaciado de media cinta en curso.

**Transiciones:**

| Transición | Entrada | Salida | Significado |
|------------|---------|--------|-------------|
| $t_{ingresar}$ | $ENT$ (sensor cinta A) | $HOR$ | Producto pasa del horno a hornearse |
| $t_{horneado}$ | $HOR,\ TIMER$ | $CINTA_B$ | **Temporizada** (tiempo de horneado); devuelve $TIMER$ |
| $t_{envasar}$ | $CINTA_B,\ ENV$ | salida del sistema | Envasadora toma producto de la cinta B |
| $t_{detectar\_llena}$ | $CINTA_B^{(100)}$ | $LLENA\_B$ | Sensor detecta acumulación de 100 productos |
| $t_{vaciar}$ | $LLENA\_B,\ TIMER$ | $VACIANDO$ | Inicia vaciado de 50 productos |
| $t_{fin\_vaciado}$ | $VACIANDO,\ TIMER$ | $CINTA_B^{(50)}$ | **Temporizada**; devuelve $TIMER$ y 50 productos a la cinta |

#### Análisis

* **Timer compartido:** la plaza $TIMER$ con una sola ficha serializa el uso del temporizador entre $t_{horneado}$ y $t_{vaciar}$: solo una de las dos operaciones temporizadas puede estar en curso a la vez, modelando el requisito "se utiliza un mismo timer".
* **Capacidad 100:** se modela con un arco de peso 100 en $t_{detectar\_llena}$ (consume 100 fichas de $CINTA_B$) o con un contador auxiliar; el vaciado devuelve 50 fichas (la mitad).
* **Amortiguación:** si la envasadora se detiene ($t_{envasar}$ inhabilitada), $CINTA_B$ acumula productos hasta 100 sin detener el horneado: la cinta B cumple su rol de almacenamiento transitorio.
* Invariante de capacidad: $\mu(CINTA_B) \le 100$ para toda marcación alcanzada (red **100-acotada** en esa plaza).
* La red es viva mientras exista flujo de entrada y la envasadora opere; los bloqueos son transitorios y se resuelven con la accumulation del búfer.

---

## 3. Resumen de técnicas formales aplicadas

| Técnica | Ejercicios donde se aplicó |
|---------|----------------------------|
| Matriz de incidencia $A = O - I$ | 1, 2 |
| Ecuación de estado $M_k = M_0 + A\sigma$ | 1, 2 |
| Verificación de habilitación ($M \ge \cdot t$) | 1, 3, 7, 10 |
| Análisis de acotamiento / no acotamiento | 2, 5c, 14 |
| Invariantes de plazas (conservación) | 4, 5, 6, 7, 11 |
| Detección de deadlock / estados absorbing | 3, 10 |
| Transiciones temporizadas (tiempo real) | 8, 9, 12, 14 |
| Recursos contendidos y exclusión mutua | 4, 6, 13 |
| Redes vivas y reversibles | 7, 9, 11 |
