# Controladores Lógicos Programables (PLC)

**Documento técnico de resolución**  
Capa común: IEC 61131-3 (Ladder/LD + Structured Text/ST) para Ejercicios 1–3.  
Capa específica de plataforma: LogixPro / Rockwell-Allen-Bradley (convención de direccionamiento Logix 5000 usada por LogixPro) para Ejercicio 4.  
Las decisiones dependientes de plataforma, modelo o cableado físico se marcan explícitamente como supuestos.

---

## Ejercicio 1 — Sistema de enfriamiento con temporizador

### Enunciado
Mediante un pulsador de marcha se debe conectar el motor de un sistema de enfriamiento durante $15\text{ minutos}$, al cabo de los cuales se detendrá automáticamente. Existe un sensor de temperatura que podrá desconectarlo antes de tiempo para evitar un enfriamiento excesivo. Representar mediante diagrama escalera.

### 1. Supuestos y aclaraciones de diseño
- `E0.0` (Marcha): pulsador **NO** (normalmente abierto), momentáneo. Reposo = abierto (`0`); pulsado = cerrado (`1`).
- `E0.1` (Parada): pulsador **NC** (normalmente cerrado), momentáneo. Reposo = cerrado (`1`); pulsado = abre (`0`) y corta el mando.
- `E0.2` (Permiso térmico): contacto de sensor/termostato **NC** en condición normal (temperatura alta, se requiere enfriamiento) = cerrado (`1`). Ante sobreenfriamiento (temperatura baja alcanzada) el contacto **abre** (`0`) y desconecta el motor antes de los 15 min. Se asume señal digital ya acondicionada.
- `TMR00`: temporizador **TON** (retardo a la conexión), base $1\text{ s}$, `PT = 900 s` ($15\text{ min} \times 60\text{ s}$).
- La marcha se enclava con retención clásica (sello). Al caer el sello (`M200 = 0`) el TON se resetea automáticamente.
- No se modelan protecciones de potencia (térmico/guardamotor); se asume salida a contactor.

### 2. Cuadro de asignaciones

| Dirección / Símbolo | Tipo | Estado físico / lógica | Descripción |
| :--- | :--- | :--- | :--- |
| `E0.0` | Entrada digital | NO, momentáneo | Pulsador de marcha (Start) |
| `E0.1` | Entrada digital | NC, momentáneo | Pulsador de parada (Stop) |
| `E0.2` | Entrada digital | NC, abre por sobreenfriamiento | Sensor/termostato de temperatura (permiso de enfriamiento) |
| `M200` | Marca interna | Bit interno | Latch de marcha / comando de enfriamiento activo |
| `TMR00` | Temporizador TON | `PT = 900 s` ($15\text{ min}$) | Tiempo máximo de enfriamiento |
| `S0.1` | Salida digital | Salida a contactor | Motor del sistema de enfriamiento ($M$) |

### 3. Diagrama Escalera (Ladder)

![Diagrama escalera Ejercicio 1](img/01-plc-ladder.jpg)

### 4. Código IEC 61131-3 (Structured Text) — referencia

```iecst
(* Ejercicio 1: Enfriamiento con temporizador *)
(* E0_2_TempOK_NC = TRUE cuando NO hay sobreenfriamiento (contacto NC cerrado) *)

TMR00(IN := M200, PT := T#15m);

M200 := (E0_0_Start OR M200)
        AND E0_1_Stop_NC
        AND E0_2_TempOK_NC
        AND NOT TMR00.Q;

S0_1_Motor := M200;
```

### 5. Tabla de verificación / casos borde

| Caso | `E0.0` Start | `E0.1` Stop (NC) | `E0.2` Temp OK (NC) | `TMR00.DN` | `M200` / `S0.1` | Resultado esperado |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| 1. Reposo inicial | 0 | 1 | 1 | 0 | 0 | Motor detenido, temporizador reseteado |
| 2. Pulso de marcha | 1→0 | 1 | 1 | 0 | 1 | `M200` se enclava, motor arranca, TON inicia |
| 3. Marcha normal sostenida | 0 | 1 | 1 | 0 | 1 | El sello mantiene el motor; el TON acumula |
| 4. Timeout 15 min | 0 | 1 | 1 | 1 | 0 | `TMR00.DN` rompe el sello; motor para automáticamente |
| 5. Sobreenfriamiento antes de 15 min | 0 | 1 | 0 (abrió) | 0 | 0 | El sensor corta la marcha; motor para; TON se resetea |
| 6. Parada manual | 0 | 0 (abrió) | 1 | 0 | 0 | Stop NC abre el sello; motor para |
| 7. Arranque con sobreenfriamiento | 1 | 1 | 0 | 0 | 0 | No enclava: la condición térmica no es permisiva |

### 6. Notas de errores comunes a evitar
- **No invertir la lógica del sensor NC:** un contacto NC sano se lee como `1` en el PLC; usar `|/|` sobre una entrada NC ya invertida en campo produce doble negación y habilita el motor cuando debería cortar.
- **No dejar el TON habilitado al caer la marcha:** si `M200` no controla `IN` del TON, el temporizador puede no resetear y el próximo arranque se cortará antes de tiempo.

---

## Ejercicio 2 — Control de llenado de tanque

### Enunciado
En el siguiente sistema se desea que la bomba ($B$) llene el tanque con líquido hasta que se active el sensor de nivel alto ($S_A$). Entonces se detiene la bomba hasta que el nivel cae por debajo del sensor de nivel bajo ($S_B$). Luego arranca nuevamente la bomba repitiendo el proceso.

Ambos sensores serán **NC (normalmente cerrados)**. Cuando no estén sumergidos estarán en **ON** (encendido) y cuando lo estén estarán en **OFF** (apagado). Representar mediante un diagrama escalera.

```mermaid
flowchart LR
    BOMBA["Bomba de llenado (B)"] --> TANQUE["Tanque<br/>• Sensor nivel alto (SA)<br/>• Sensor nivel bajo (SB)<br/>• Drenaje"]
    TANQUE -->|"SA, SB"| PLC["PLC"]
    PLC --> BOMBA
```

### 1. Supuestos y aclaraciones de diseño
- `E0.0` (`SA`, nivel alto): sensor **NC**. No sumergido = contacto cerrado = entrada `1` (ON). Sumergido (nivel alto alcanzado) = contacto abierto = entrada `0` (OFF). Se usa como permiso de llenado (`| | SA`): mientras no esté alto, el contacto pasa.
- `E0.1` (`SB`, nivel bajo): sensor **NC**. No sumergido = contacto cerrado = entrada `1`. Sumergido = contacto abierto = entrada `0`. Se usa para disparar el rearranque (`| | SB`): cuando el nivel cae por debajo de SB, el contacto vuelve a cerrar.
- El control es automático (sin pulsadores de marcha/parada) para respetar el enunciado; se puede agregar Start/Stop como mejora, pero no es requerido.
- Se asume bomba comandada por contactor/salida digital; no se modelan caudalímetro ni protecciones hidráulicas.
- Histéresis obtenida por enclavamiento clásico: `SB` inicia el llenado, `SA` lo detiene; entre `SB` sumergido y `SA` no sumergido la bomba mantiene estado por sello.

### 2. Cuadro de asignaciones

| Dirección / Símbolo | Tipo | Estado físico / lógica | Descripción |
| :--- | :--- | :--- | :--- |
| `E0.0` (`SA`) | Entrada digital | NC físico: no sumergido = `1` (ON), sumergido = `0` (OFF) | Sensor de nivel alto |
| `E0.1` (`SB`) | Entrada digital | NC físico: no sumergido = `1` (ON), sumergido = `0` (OFF) | Sensor de nivel bajo |
| `M200` | Marca interna | Bit interno | Latch de comando de bomba / ciclo de llenado |
| `S0.0` (`B`) | Salida digital | Salida a contactor | Bomba de llenado |

### 3. Diagrama Escalera (Ladder)

![Diagrama escalera Ejercicio 2](img/02-plc-ladder.jpg)

**Lectura de la lógica:**
- Tanque vacío: `SA=1`, `SB=1` => `M200=1` (bomba arranca).
- Nivel entre `SB` y `SA`: `SB=0` (sumergido), `SA=1` (no sumergido) => el sello `M200` mantiene la bomba encendida.
- Nivel alto alcanzado: `SA=0` (sumergido) => abre el rung, `M200=0`, bomba para.
- Drenaje hasta debajo de `SB`: `SA` vuelve a `1`, pero `SB` sigue en `0` mientras esté sumergido => bomba permanece apagada. Cuando `SB` queda no sumergido (`SB=1`) y `SA=1`, la bomba rearranca.

### 4. Código IEC 61131-3 (Structured Text) — referencia

```iecst
(* Ejercicio 2: Llenado de tanque con histéresis *)
(* SA_NC / SB_NC: TRUE cuando NO están sumergidos (contacto NC cerrado) *)

M200_BombaCmd := E0_0_SA_NC AND (E0_1_SB_NC OR M200_BombaCmd);
S0_0_Bomba := M200_BombaCmd;
```

### 5. Tabla de verificación / casos borde

| Caso | `SA` (`E0.0`) | `SB` (`E0.1`) | `M200` / `S0.0` | Resultado esperado |
| :--- | :---: | :---: | :---: | :--- |
| 1. Tanque vacío (arranque inicial) | 1 (no sumergido) | 1 (no sumergido) | 1 | Bomba enciende y llena |
| 2. Nivel sube, pasa `SB` | 1 | 0 (sumergido) | 1 | Sello mantiene bomba encendida |
| 3. Nivel alcanza `SA` (alto) | 0 (sumergido) | 0 | 0 | Bomba se detiene |
| 4. Drenaje, cae debajo de `SA` pero sobre `SB` | 1 | 0 | 0 | Bomba sigue apagada (histéresis) |
| 5. Drenaje, cae debajo de `SB` (bajo) | 1 | 1 | 1 | Bomba rearranca automáticamente |
| 6. Falla de sensor SA (cable abierto / sumergido falso) | 0 | 1 | 0 | Falla segura: la bomba no arranca (NC fail-safe) |
| 7. Falla de sensor SB (cable abierto) | 1 | 0 | según estado previo | No rearranca; requiere revisión (comportamiento seguro ante corte) |

### 6. Notas de errores comunes a evitar
- **No invertir SA/SB por confundir "activo" con "sumergido":** el enunciado define NC y ON cuando no están sumergidos; en ladder se usan como `| |` (examinan el bit tal cual llega). Si se niegan, la bomba se comporta al revés.
- **No olvidar el sello:** sin auto-retención, la bomba se apagaría apenas `SB` se sumerge (abriría su contacto) y nunca llegaría a `SA`.

---

## Ejercicio 3 — Cinta transportadora de botellas

### Enunciado
Realizar el diagrama escalera del control de un sistema formado por una cinta transportadora de botellas movida por un motor $M$. Cuando cada botella llega a la posición de llenado (detectada mediante un sensor de posición $S$) la cinta se detiene. El llenado de la botella se produce mediante la apertura de la válvula $V$ que abre el paso de líquido desde un tanque $T$. Un indicador luminoso $L$ debe permanecer encendido sólo durante el tiempo de llenado de cada botella.

```mermaid
flowchart TD
    TANQUE["Tanque (T)"] --> VALV["Válvula (V)"]
    VALV --> BOT["Botella en posición<br/>Sensor (S)"]
    CINTA["Cinta transportadora<br/>Motor (M)"] --> BOT
    IND["Indicador luminoso (L)<br/>(Encendido durante el llenado)"]
```

### 1. Supuestos y aclaraciones de diseño
- `E0.0` (Start): pulsador **NO**, momentáneo.
- `E0.1` (Stop): pulsador **NC**, momentáneo.
- `E0.2` (`S`, sensor de posición): sensor **NO**. Sin botella = abierto (`0`). Botella en posición = cerrado (`1`). Se asume sensor tipo fotoeléctrico/inductivo ya acondicionado.
- `TMR00`: temporizador **TON**, base $1\text{ s}$, `PT = T` segundos. **Supuesto de diseño:** $T = 5\text{ s}$ (parametrizable según volumen de botella/caudal; en implementación real se ajusta en el HMI o en la constante del bloque).
- `M200`: modo marcha habilitado (sello Start/Stop).
- `M201`: ciclo de llenado activo (corta cinta, habilita válvula y lámpara).
- `M202`: liberación de botella (permite mover la cinta hasta que el sensor quede libre, evitando re-disparo inmediato).
- Secuencia: botella detectada → se activa llenado (`M201`) → TON cuenta → al cumplirse `T` se desactiva `M201` y se activa `M202` → la cinta arranca y evacúa la botella → al liberarse `S`, `M202` cae y el sistema queda listo para la próxima botella.
- La cinta **no se reactiva hasta terminar el llenado** porque `M201` (llenado activo) inhibe `S0.1` y el TON mantiene `M201` hasta `TMR00.DN`.

### 2. Cuadro de asignaciones

| Dirección / Símbolo | Tipo | Estado físico / lógica | Descripción |
| :--- | :--- | :--- | :--- |
| `E0.0` | Entrada digital | NO, momentáneo | Pulsador de marcha (Start) |
| `E0.1` | Entrada digital | NC, momentáneo | Pulsador de parada (Stop) |
| `E0.2` (`S`) | Entrada digital | NO: sin botella = `0`, botella detectada = `1` | Sensor de posición de botella |
| `M200` | Marca interna | Bit interno | Modo marcha del sistema (sello Start/Stop) |
| `M201` | Marca interna | Bit interno | Ciclo de llenado activo |
| `M202` | Marca interna | Bit interno | Liberación/evacuación de botella (post-llenado) |
| `TMR00` | Temporizador TON | `PT = T s` (supuesto $T=5\text{ s}$) | Tiempo de llenado de botella |
| `S0.1` (`M`) | Salida digital | Salida a contactor | Motor de cinta transportadora |
| `S0.2` (`V`) | Salida digital | Salida a electroválvula | Válvula de llenado |
| `S0.3` (`L`) | Salida digital | Salida a piloto | Indicador luminoso de llenado |

### 3. Diagrama Escalera (Ladder)

![Diagrama escalera Ejercicio 3](img/03-plc-ladder.jpg)

### 4. Código IEC 61131-3 (Structured Text) — referencia

```iecst
(* Ejercicio 3: Cinta transportadora con llenado temporizado *)
(* T = 5 s (parametrizable). Orden de evaluación pensado para capturar TMR00.Q antes de resetear. *)

M200_Run := (E0_0_Start OR M200_Run) AND E0_1_Stop_NC;

(* Temporizador: usa el estado de M201_Filling del scan previo *)
TMR00(IN := M201_Filling, PT := T#5s);

(* Liberación: captura el fin de llenado y sostiene hasta que la botella libere S *)
M202_Release := (TMR00.Q OR M202_Release) AND E0_2_Sensor AND M200_Run;

(* Ciclo de llenado: arranca con botella presente, sin liberación activa *)
M201_Filling := M200_Run
                AND ((E0_2_Sensor AND NOT M202_Release) OR M201_Filling)
                AND NOT TMR00.Q;

(* Salidas *)
S0_1_Motor := M200_Run AND NOT M201_Filling AND (NOT E0_2_Sensor OR M202_Release);
S0_2_Valve := M201_Filling;
S0_3_Lamp  := M201_Filling;
```

### 5. Tabla de verificación / casos borde

| Caso | `M200` | `S` (`E0.2`) | `M201` Llenado | `TMR00.DN` | `M202` Liberación | `M` | `V` | `L` | Resultado esperado |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| 1. Sistema en marcha, sin botella | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | Cinta circula, sin llenado |
| 2. Botella llega al sensor | 1 | 1 | 1 | 0 | 0 | 0 | 1 | 1 | Cinta para, válvula abre, lámpara enciende |
| 3. Llenado en curso (t < T) | 1 | 1 | 1 | 0 | 0 | 0 | 1 | 1 | TON acumula; cinta sigue detenida |
| 4. Fin de llenado (t = T) | 1 | 1 | 0 | 1 | 1 | 1 | 0 | 0 | Válvula cierra, lámpara apaga, cinta evacúa botella |
| 5. Botella sale del sensor (post-llenado) | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | Sistema listo para próxima botella |
| 6. Stop durante llenado | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | Parada segura: se corta llenado y movimiento |
| 7. Botella permanece atascada sobre sensor | 1 | 1 | 0 | 0 | 1→0* | 1* | 0 | 0 | *Según implementación: con M200 activo y S=1 tras liberar, se re-dispara ciclo; para evitarlo se puede exigir flanco de subida de S (mejora recomendada). |

### 6. Notas de errores comunes a evitar
- **No reactivar la cinta antes de terminar el llenado:** la condición del motor debe incluir `NOT M201`; si solo se usa `NOT S`, cualquier rebote del sensor re-arranca la cinta durante el llenado.
- **No generar re-disparo infinito con la botella aún en el sensor:** al terminar el TON hay que bloquear un nuevo ciclo mientras `S` siga activo (`M202`); sin esta liberación, el sistema vuelve a llenar la misma botella en bucle.

---

## Ejercicio 4 — Control de cierre y apertura de portón (LogixPro)

### Enunciado
Ejercicio de control de cierre y apertura del portón con **LogixPro**: se utilizarán los pulsadores de apertura y cierre para controlar el movimiento del portón. El movimiento no se mantendrá al soltar cualquiera de los interruptores, por lo que el interruptor de parada no es necesario ni se utiliza en este ejercicio. Sin embargo, se utilizan todas las demás entradas y salidas disponibles.

- Al pulsar el interruptor de apertura, la puerta se moverá hacia arriba (abrirá) si no está completamente abierta. La apertura continuará mientras se mantenga pulsado el interruptor. Si se suelta el interruptor o si se abre el interruptor de límite `LS1`, la puerta se detendrá inmediatamente.
- Al pulsar el interruptor de cierre, la puerta se moverá hacia abajo (cerrará) si no está completamente cerrada. El cierre continuará mientras se mantenga pulsado el interruptor. Si se suelta el interruptor o si el interruptor de límite `LS2` se cierra, el movimiento de la puerta se detendrá inmediatamente.
- Si la puerta ya está completamente abierta, presionar el interruptor de apertura no activará el motor.
- Si la puerta ya está completamente cerrada, presionar el interruptor de cierre no activará el motor.
- Bajo ninguna circunstancia se activarán ambos devanados del motor al mismo tiempo.
- El indicador de apertura se iluminará si la puerta está en la posición completamente abierta.
- El indicador de cierre se iluminará si la puerta está en la posición completamente cerrada.

### 1. Supuestos y aclaraciones de diseño
- Plataforma: **LogixPro Door Simulator** (convención Allen-Bradley/Rockwell de direccionamiento). Lógica en modo jog (sin retención): el movimiento existe solo mientras el pulsador está presionado y la condición de límite lo permite.
- `I:1/0` (Open PB): pulsador **NO**, momentáneo. Suelto = `0`; presionado = `1`.
- `I:1/1` (Close PB): pulsador **NO**, momentáneo. Suelto = `0`; presionado = `1`.
- `I:1/3` (`LS1`, límite apertura): final de carrera con comportamiento físico real indicado por LogixPro. **Se abre al estar completamente abierta** => cuando la puerta está completamente abierta, `LS1` abierto y la entrada lee `0`; cuando NO está completamente abierta, `LS1` cerrado y la entrada lee `1`. Por eso se usa `XIC I:1/3` como permiso "no totalmente abierta".
- `I:1/4` (`LS2`, límite cierre): final de carrera con comportamiento físico real indicado por LogixPro. **Se cierra al estar completamente cerrada** => cuando la puerta está completamente cerrada, `LS2` cerrado y la entrada lee `1`; cuando NO está completamente cerrada, `LS2` abierto y la entrada lee `0`. Por eso se usa `XIO I:1/4` como permiso "no totalmente cerrada" y `XIC I:1/4` para encender el indicador de cerrada.
- Interbloqueo cruzado por software: `O:2/0` exige `NOT O:2/1` y `O:2/1` exige `NOT O:2/0`. Además el mando es jog y los pulsadores son físicos distintos; el interbloqueo de rungs evita activación simultánea ante fallas de lógica o forzado.
- No se usa `I:1/2` (Stop del simulador) ni se retiene estado, según enunciado.

### 2. Cuadro de asignaciones

| Dirección / Símbolo | Tipo | Estado físico / lógica | Descripción |
| :--- | :--- | :--- | :--- |
| `I:1/0` (`Open_PB`) | Entrada digital | NO, momentáneo | Pulsador de apertura (subir) |
| `I:1/1` (`Close_PB`) | Entrada digital | NO, momentáneo | Pulsador de cierre (bajar) |
| `I:1/3` (`LS1_OpenLimit`) | Entrada digital | Límite físico: **abierto** cuando puerta completamente abierta (`0`), cerrado cuando no está completamente abierta (`1`) | Final de carrera de apertura |
| `I:1/4` (`LS2_CloseLimit`) | Entrada digital | Límite físico: **cerrado** cuando puerta completamente cerrada (`1`), abierto cuando no está completamente cerrada (`0`) | Final de carrera de cierre |
| `O:2/0` (`Motor_Up`) | Salida digital | Bobina de motor | Devanado de subida / apertura |
| `O:2/1` (`Motor_Down`) | Salida digital | Bobina de motor | Devanado de bajada / cierre |
| `O:2/3` (`Open_Indicator`) | Salida digital | Piloto | Indicador de puerta completamente abierta |
| `O:2/4` (`Shut_Indicator`) | Salida digital | Piloto | Indicador de puerta completamente cerrada |

### 3. Diagrama Escalera (Ladder)

![Diagrama escalera Ejercicio 4](img/04-plc-ladder.jpg)

### 4. Código IEC 61131-3 (Structured Text) — referencia (equivalente lógico)

```iecst
(* Ejercicio 4: Door Simulator LogixPro - equivalente lógico *)
(* LS1_OpenLimit: TRUE cuando NO está completamente abierta (contacto cerrado) *)
(* LS2_CloseLimit: TRUE cuando está completamente cerrada (contacto cerrado) *)

O_2_0_MotorUp := I_1_0_OpenPB
                 AND I_1_3_LS1_OpenLimit
                 AND NOT O_2_1_MotorDown;

O_2_1_MotorDown := I_1_1_ClosePB
                   AND NOT I_1_4_LS2_CloseLimit
                   AND NOT O_2_0_MotorUp;

O_2_3_OpenIndicator := NOT I_1_3_LS1_OpenLimit;
O_2_4_ShutIndicator := I_1_4_LS2_CloseLimit;
```

### 5. Tabla de verificación / casos borde

| Caso | `Open PB` | `Close PB` | `LS1` (`I:1/3`) | `LS2` (`I:1/4`) | `Motor Up` | `Motor Down` | `Open Ind.` | `Shut Ind.` | Resultado esperado |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| 1. Puerta cerrada, reposo | 0 | 0 | 1 (cerrado, no abierta) | 1 (cerrado, cerrada) | 0 | 0 | 0 | 1 | Indicador de cerrada ON; sin movimiento |
| 2. Pulsar abrir desde cerrada | 1 | 0 | 1 | 1→0 (sale de cerrada) | 1 | 0 | 0 | 0 | Motor sube mientras se mantiene pulsado |
| 3. Puerta llega a totalmente abierta | 1 | 0 | 0 (abrió por límite) | 0 | 0 | 0 | 1 | 0 | `LS1` corta subida; indicador abierta ON |
| 4. Pulsar abrir estando ya abierta | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | No activa motor (LS1 abierto bloquea) |
| 5. Pulsar cerrar desde abierta | 0 | 1 | 0→1 | 0 | 0 | 1 | 0 | 0 | Motor baja mientras se mantiene pulsado |
| 6. Puerta llega a totalmente cerrada | 0 | 1 | 1 | 1 (cerró por límite) | 0 | 0 | 0 | 1 | `LS2` cerrado corta bajada; indicador cerrada ON |
| 7. Pulsar cerrar estando ya cerrada | 0 | 1 | 1 | 1 | 0 | 0 | 0 | 1 | No activa motor (`XIO LS2` bloquea) |
| 8. Intento de pulsar ambos (falla/operador) | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | Interbloqueo cruzado impide ambos devanados |

### 6. Notas de errores comunes a evitar
- **No invertir `LS1`/`LS2` por su estado físico real:** `LS1` abre al estar completamente abierta (entrada `0` en posición abierta) y `LS2` cierra al estar completamente cerrada (entrada `1` en posición cerrada); confundir esto deja el motor habilitado contra el tope o apaga los indicadores al revés.
- **No omitir el interbloqueo cruzado entre `Motor Up` y `Motor Down`:** sin `XIO` cruzado, una falla eléctrica/lógica o pulsación simultánea podría energizar ambos devanados y dañar el motor o la maniobra.

---

## Anexo — Criterios de calidad aplicados
- Convención de rungs legible (condiciones a la izquierda, bobinas a la derecha), un objetivo lógico principal por rung.
- Sin doble bobina sobre la misma salida/marca en rungs distintos para la lógica principal.
- Enclavamientos clásicos (sello) y liberación explícita en secuencias.
- Interbloqueo cruzado en actuadores reversibles.
- Supuestos físicos (NO/NC) declarados antes de codificar.
- Casos borde probados en tabla por ejercicio (arranque, régimen, límite/falla, condición prohibida).