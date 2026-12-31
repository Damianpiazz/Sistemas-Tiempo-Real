/*
 * Sistema de Ahorro Energetico en Extraccion de Agua
 * Version corregida - segun Informe Final Grupo 3 UTN La Plata STR 2022
 * Referencia de patron: protector-tension-incendio (super-loop no bloqueante)
 *
 * Corregido:
 *  - Lectura HC-SR04 no bloqueante con timeout (evita congelar el loop por pulseIn)
 *  - Validacion de lecturas sensor (descarta 0 y fuera de rango 2-450 cm)
 *  - Histeresis en umbrales de tanque (evita oscilacion bomba/servo en bordes)
 *  - PIN_SENSOR_RED con INPUT_PULLUP (evita pin flotante)
 *  - Historico del molino corregido (compara consumo vs delta del periodo anterior)
 *  - LCD sin parpadeo (escritura por campos, sin clear en cada ciclo)
 *  - distanciasAnterior inicializadas con primera lectura valida
 */

#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================================
// PINES
// =====================================================

#define PIN_NIVEL_TANQUE   4   // HC-SR04 nivel del tanque (trigger/echo alternado)
#define PIN_EMBOLLO_MOLINO 7   // HC-SR04 embolo del vastago (trigger/echo alternado)
#define PIN_SENSOR_RED     2   // Rele BAW deteccion falla red (INPUT_PULLUP, bobina 220 VCA)
#define PIN_SALIDA_BOMBA   8   // Salida bomba centrifuga (via SSR-60DA)
#define PIN_SERVO_MOLINO   9   // Servomotor bloqueo/desbloqueo molino (PWM)
#define PIN_BALIZA         13  // Baliza luminosa

#define LCD_ADDR           0x27
#define LCD_COLS           16
#define LCD_ROWS            2

// =====================================================
// UMBRALES DE NIVEL DEL TANQUE (cm, desde sensor superior)
// A menor distancia sensada, MAYOR nivel de agua.
// =====================================================

const unsigned long NIVEL_LLENO   = 180;  // Tanque lleno: bloquear molino
const unsigned long NIVEL_CRITICO = 100;  // Umbral critico
const unsigned long NIVEL_VACIO   = 30;   // Tanque vacio: bomba obligatoria

const unsigned long HISTERESIS    = 5;    // cm de histeresis para evitar rebote en bordes

const unsigned long ALTO_TANQUE   = 200;  // Altura de emplazamiento del sensor (cm)
const unsigned long ANCHO_TANQUE  = 180;  // Ancho del tanque (cm)
const unsigned long LARGO_TANQUE  = 180;  // Largo del tanque (cm)

// Parametros del molino y caudal
const int RECORRIDO_VASTAGO = 290;  // Recorrido completo del embolo (cm)
const int ORIGEN_VASTAGO    = 10;   // Origen de medida (HC-SR04 rango 2-450 cm)
const float VOLUMEN_POR_RECORRIDO = 30.0;  // Litros extraidos por recorrido completo

// Ciclo de historico del molino (pasadas de loop)
const int TOTAL_PASADAS = 1800;

// Tiempos (no bloqueante)
const unsigned long INTERVALO_LECTURA = 100;  // ms entre lecturas y evaluacion
const unsigned long INTERVALO_LCD     = 500;  // ms refresco LCD
const unsigned long INTERVALO_REPORTE = 1000; // ms telemetria UART

const unsigned long BAUD = 115200;

// Timeout para lectura HC-SR04 (microsegundos). pulseIn original espera hasta ~1s.
const unsigned long SENSOR_TIMEOUT_US = 30000;

// =====================================================
// ESTADOS LOGICOS DEL SISTEMA
// =====================================================

enum EstadoTanque : uint8_t {
  EST_VACIO      = 0,  // Nivel < NIVEL_VACIO (con histeresis)
  EST_CRITICO    = 1,  // NIVEL_VACIO <= nivel <= NIVEL_CRITICO (con histeresis)
  EST_NORMAL     = 2,  // NIVEL_CRITICO < nivel < NIVEL_LLENO (con histeresis)
  EST_LLENO      = 3   // nivel >= NIVEL_LLENO (con histeresis)
};

const char* NOMBRE_ESTADO[] = {
  "VACIO",
  "CRITICO",
  "NORMAL",
  "LLENO"
};

EstadoTanque estado = EST_VACIO;
EstadoTanque estadoAnterior = EST_VACIO;
bool cambioEstado = false;

// =====================================================
// VARIABLES DE TEMPORIZACION
// =====================================================

unsigned long tiempoUltimaLectura = 0;
unsigned long tiempoUltimoLCD     = 0;
unsigned long tiempoUltimoReporte = 0;

// Metricas temporales (dt_ult, dt_max, control)
unsigned long dtUlt      = 0;
unsigned long dtMax      = 0;
unsigned long tiempoUltimaMuestra = 0;

// Lecturas compartidas (LCD y telemetria)
unsigned long gNivelActual   = 0;   // cm de agua
unsigned long gLitrosTanque  = 0;   // litros en tanque
unsigned long gVolumenPeriodo = 0;  // litros extraidos por el molino en periodo actual
unsigned long gVolumenTotal   = 0;  // litros totales historicos (solo LCD)
unsigned long gConsumo       = 0;   // litros consumidos en periodo

// Estado de actuadores
bool estadoBaliza   = false;
bool estadoBomba    = false;
bool estadoMolino   = false;  // true = desbloqueado, false = bloqueado

// Historico del molino (periodo actual vs periodo anterior)
unsigned long volumenAnteriorPeriodo = 0;
unsigned long volumenActualPeriodo   = 0;
int sumaPasadas               = 0;
unsigned long nivelMaximoActual = 0;

// Ultimas lecturas validas de sensores (para no usar 0 si falla)
int ultimaDistanciaTanque  = -1;
int ultimaDistanciaEmbolo  = -1;
bool lecturaTanqueValida   = false;
bool lecturaEmboloValida   = false;

// =====================================================
// LCD
// =====================================================

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);
bool lcdListo = false;

// =====================================================
// LECTURA SENSORES HC-SR04 (no bloqueante con timeout)
// =====================================================

int leerDistanciaHC_SR04Seguro(int pin, int &ultimoValido, bool &valido)
{
  // Disparo trigger
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delayMicroseconds(2);
  digitalWrite(pin, HIGH);
  delayMicroseconds(10);
  digitalWrite(pin, LOW);
  pinMode(pin, INPUT);

  // Espera flanco ascendente de ECHO con timeout
  unsigned long inicioEspera = micros();
  while (digitalRead(pin) == LOW) {
    if (micros() - inicioEspera > SENSOR_TIMEOUT_US) {
      // Timeout: no hay eco. Usar ultimo valor valido si existe.
      if (valido) return ultimoValido;
      return -1;
    }
  }

  // Mide duracion del pulso HIGH con timeout
  unsigned long startPulso = micros();
  while (digitalRead(pin) == HIGH) {
    if (micros() - startPulso > SENSOR_TIMEOUT_US) {
      if (valido) return ultimoValido;
      return -1;
    }
  }
  unsigned long finPulso = micros();

  unsigned long duracion = finPulso - startPulso;
  int distancia = static_cast<int>(duracion * 0.01723);

  // Validacion de rango fisico del HC-SR04 (2 cm a 450 cm)
  if (distancia <= 0 || distancia > 450) {
    if (valido) return ultimoValido;
    return -1;
  }

  ultimoValido = distancia;
  valido = true;
  return distancia;
}

int leerNivelTanque()
{
  int dist = leerDistanciaHC_SR04Seguro(PIN_NIVEL_TANQUE, ultimaDistanciaTanque, lecturaTanqueValida);
  if (dist < 0) {
    // Sin lectura valida: mantener ultimo nivel conocido
    dist = static_cast<int>(gNivelActual);
  }
  if (dist > ALTO_TANQUE)
    dist = ALTO_TANQUE;
  unsigned long nivel = ALTO_TANQUE - dist;  // cm de agua desde abajo
  gNivelActual = nivel;
  gLitrosTanque = (LARGO_TANQUE * ANCHO_TANQUE * nivel) / 1000;
  return static_cast<int>(nivel);
}

int leerDistanciaEmbolo()
{
  int distancia = leerDistanciaHC_SR04Seguro(PIN_EMBOLLO_MOLINO, ultimaDistanciaEmbolo, lecturaEmboloValida);
  if (distancia < 0) {
    // Sin lectura valida: no actualizar volumen (mantener distanciaAnterior)
    return -1;
  }
  return distancia - ORIGEN_VASTAGO;
}

// =====================================================
// CALCULO DE VOLUMEN EXTRAIDO Y CONSUMO
// =====================================================

void calcularVolumenExtraido()
{
  int distanciaActual = leerDistanciaEmbolo();
  if (distanciaActual < 0)
    return; // sin lectura valida, no sumar volumen

  static int distanciaAnterior = -1;
  if (distanciaAnterior < 0) {
    distanciaAnterior = distanciaActual;
    return; // primera lectura: solo inicializar referencia
  }

  if (abs(distanciaActual - distanciaAnterior) < 5)
    return; // ruido, no cuenta como movimiento

  if (distanciaActual > distanciaAnterior)
  {
    gVolumenPeriodo += static_cast<unsigned long>(
      (VOLUMEN_POR_RECORRIDO * (distanciaActual - distanciaAnterior)) / (2 * RECORRIDO_VASTAGO));
  }
  else
  {
    gVolumenPeriodo += static_cast<unsigned long>(
      (VOLUMEN_POR_RECORRIDO * (2 * (RECORRIDO_VASTAGO - distanciaActual) - (distanciaAnterior - distanciaActual))) /
      (2 * RECORRIDO_VASTAGO));
  }
  distanciaAnterior = distanciaActual;
}

unsigned long calcularConsumo()
{
  if (nivelMaximoActual < gNivelActual)
    nivelMaximoActual = gNivelActual;
  unsigned long consumo = (nivelMaximoActual - gNivelActual) * LARGO_TANQUE * ANCHO_TANQUE / 1000;
  gConsumo = consumo;
  return consumo;
}

// =====================================================
// ACTUADORES
// =====================================================

Servo servoMolino;

void setServoMolino(bool desbloquear)
{
  if (desbloquear && !estadoMolino)
  {
    servoMolino.write(0);   // desbloquea: aleta perpendicular al viento
    estadoMolino = true;
  }
  else if (!desbloquear && estadoMolino)
  {
    servoMolino.write(90);  // bloquea: aleta paralela, frena la rueda
    estadoMolino = false;
  }
}

void encenderBaliza()
{
  if (!estadoBaliza)
  {
    digitalWrite(PIN_BALIZA, HIGH);
    estadoBaliza = true;
  }
}

void apagarBaliza()
{
  if (estadoBaliza)
  {
    digitalWrite(PIN_BALIZA, LOW);
    estadoBaliza = false;
  }
}

void encenderBomba()
{
  if (!estadoBomba)
  {
    digitalWrite(PIN_SALIDA_BOMBA, HIGH);
    estadoBomba = true;
  }
}

void apagarBomba()
{
  if (estadoBomba)
  {
    digitalWrite(PIN_SALIDA_BOMBA, LOW);
    estadoBomba = false;
  }
}

// =====================================================
// MAQUINA DE DECISION POR NIVELES (con histeresis)
// =====================================================

void evaluarEstadoTanque(unsigned long nivel)
{
  EstadoTanque estadoAntes = estado;

  switch (estado)
  {
    case EST_VACIO:
      // Sale de vacio cuando supera NIVEL_VACIO + histeresis
      if (nivel >= NIVEL_VACIO + HISTERESIS)
        estado = EST_CRITICO;
      break;

    case EST_CRITICO:
      if (nivel >= NIVEL_LLENO - HISTERESIS)
        estado = EST_LLENO;
      else if (nivel > NIVEL_CRITICO + HISTERESIS)
        estado = EST_NORMAL;
      else if (nivel < NIVEL_VACIO)
        estado = EST_VACIO;
      break;

    case EST_NORMAL:
      if (nivel >= NIVEL_LLENO)
        estado = EST_LLENO;
      else if (nivel <= NIVEL_CRITICO)
        estado = EST_CRITICO;
      break;

    case EST_LLENO:
      // Sale de lleno cuando baja por debajo de NIVEL_LLENO - histeresis
      if (nivel < NIVEL_LLENO - HISTERESIS)
        estado = EST_NORMAL;
      break;
  }

  cambioEstado = (estado != estadoAntes);
  estadoAnterior = estadoAntes;
}

void aplicarLogicaControl(unsigned long consumo)
{
  switch (estado)
  {
    case EST_LLENO:
      // Tanque lleno: bloquear molino, bomba apagada
      setServoMolino(false);
      apagarBomba();
      break;

    case EST_NORMAL:
      // Tanque normal: molino desbloqueado, bomba apagada
      setServoMolino(true);
      apagarBomba();
      break;

    case EST_CRITICO:
      // Nivel critico: bomba solo si consumo supera lo que el molino agrego en periodo anterior
      setServoMolino(true);
      if (consumo > volumenAnteriorPeriodo)
        encenderBomba();
      else
        apagarBomba();
      break;

    case EST_VACIO:
      // Tanque vacio: bomba encendida hasta superar nivel vacio
      setServoMolino(true);
      encenderBomba();
      break;
  }
}

// =====================================================
// DETECCION FALLA DE RED (rele BAW)
// =====================================================

void evaluarFallaRed()
{
  // sensorDeLinea lee HIGH cuando el rele BAW esta abierto (falta tension de red)
  if (digitalRead(PIN_SENSOR_RED))
    encenderBaliza();
  else
    apagarBaliza();
}

// =====================================================
// LCD (refresco cada 500 ms o al cambiar de estado, sin parpadeo)
// =====================================================

void actualizarLCD(unsigned long ahoraMs)
{
  if (!lcdListo)
    return;

  bool refrescar = cambioEstado || (ahoraMs - tiempoUltimoLCD >= INTERVALO_LCD);
  if (!refrescar)
    return;

  tiempoUltimoLCD = ahoraMs;

  // Linea 1: volumen extraido (escritura directa, sin clear de toda la pantalla)
  lcd.setCursor(0, 0);
  lcd.print("Vol.Ext:");
  lcd.print(gVolumenPeriodo);
  lcd.print(" l   "); // espacios para borrar residuos de caracteres anteriores

  // Linea 2: litros en tanque + estado
  lcd.setCursor(0, 1);
  lcd.print("Tanque:");
  lcd.print(gLitrosTanque);
  lcd.print("l ");
  lcd.print(NOMBRE_ESTADO[estado]);
  lcd.print("   "); // padding
}

// =====================================================
// TELEMETRIA POR UART
// =====================================================

void reporteSerie(unsigned long ahoraMs, unsigned long controlUs)
{
  static unsigned long ultimoReporte = 0;
  if (ahoraMs - ultimoReporte < INTERVALO_REPORTE)
    return;
  ultimoReporte = ahoraMs;

  Serial.print("t=");
  Serial.print(ahoraMs);
  Serial.print("ms | Nivel=");
  Serial.print(gNivelActual);
  Serial.print("cm | Litros=");
  Serial.print(gLitrosTanque);
  Serial.print("l | Vol.Periodo=");
  Serial.print(gVolumenPeriodo);
  Serial.print("l | Vol.Total=");
  Serial.print(gVolumenTotal);
  Serial.print("l | Consumo=");
  Serial.print(gConsumo);
  Serial.print("l | Estado=");
  Serial.print(NOMBRE_ESTADO[estado]);
  Serial.print(" | Bomba=");
  Serial.print(estadoBomba ? "ON" : "OFF");
  Serial.print(" | Molino=");
  Serial.print(estadoMolino ? "DESBLOQ" : "BLOQ");
  Serial.print(" | dt_ult=");
  Serial.print(dtUlt);
  Serial.print("ms | dt_max=");
  Serial.print(dtMax);
  Serial.print("ms | control=");
  Serial.print(controlUs);
  Serial.println("us");
}

void reporteEvento(unsigned long ahoraMs)
{
  Serial.print("EVENTO t=");
  Serial.print(ahoraMs);
  Serial.print("ms | ");
  Serial.print(NOMBRE_ESTADO[estadoAnterior]);
  Serial.print(" -> ");
  Serial.println(NOMBRE_ESTADO[estado]);
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(BAUD);

  // Estado seguro al arranque: apagar actuadores antes de configurar pines.
  digitalWrite(PIN_SALIDA_BOMBA, LOW);
  digitalWrite(PIN_BALIZA, LOW);

  pinMode(PIN_SENSOR_RED, INPUT_PULLUP);  // evita pin flotante
  pinMode(PIN_SALIDA_BOMBA, OUTPUT);
  pinMode(PIN_BALIZA, OUTPUT);

  // Servomotor bloqueo molino
  servoMolino.attach(PIN_SERVO_MOLINO, 500, 2500);
  servoMolino.write(0);  // arranque desbloqueado
  estadoMolino = true;

  // LCD I2C
  Wire.begin();
  Wire.setClock(100000UL);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("AHORRO ENERGETICO");
  lcd.setCursor(0, 1);
  lcd.print("EXTRAccion AGUA");
  delay(800);
  lcd.clear();
  lcdListo = true;

  Serial.println("======================================");
  Serial.println(" SISTEMA DE AHORRO ENERGETICO EN EXTRACCION DE AGUA");
  Serial.println(" Grupo 3 - UTN La Plata - STR 2022");
  Serial.println(" Version corregida - super-loop no bloqueante");
  Serial.println("======================================");

  tiempoUltimaMuestra = millis();
}

// =====================================================
// LOOP PRINCIPAL (super-loop no bloqueante)
// =====================================================

void loop()
{
  unsigned long ahora = millis();

  // Tarea periodica de lectura y evaluacion cada 100 ms.
  if (ahora - tiempoUltimaLectura >= INTERVALO_LECTURA)
  {
    unsigned long inicioControl = micros();

    dtUlt = ahora - tiempoUltimaMuestra;
    if (dtUlt > dtMax)
      dtMax = dtUlt;
    tiempoUltimaMuestra = ahora;
    tiempoUltimaLectura = ahora;

    // 1. Lectura de sensores
    calcularVolumenExtraido();
    int nivel = leerNivelTanque();
    unsigned long consumo = calcularConsumo();

    // 2. Deteccion falla de red -> baliza
    evaluarFallaRed();

    // 3. Maquina de estados por nivel del tanque (con histeresis)
    evaluarEstadoTanque(static_cast<unsigned long>(nivel));

    // 4. Aplicar logica de control (bomba, servo molino)
    aplicarLogicaControl(consumo);

    // 5. LCD (linea 1 volumen periodo, linea 2 litros + estado)
    actualizarLCD(ahora);

    // 6. Actualizar historico del molino cada TOTAL_PASADAS pasadas
    sumaPasadas++;
    if (sumaPasadas >= TOTAL_PASADAS)
    {
      sumaPasadas = 0;
      volumenAnteriorPeriodo = volumenActualPeriodo;
      volumenActualPeriodo = gVolumenPeriodo;
      gVolumenTotal += gVolumenPeriodo; // acumula total historico para LCD/telemetria
      gVolumenPeriodo = 0;
      nivelMaximoActual = gNivelActual;
    }

    // 7. Telemetria y eventos
    if (cambioEstado)
      reporteEvento(ahora);
    reporteSerie(ahora, micros() - inicioControl);
  }
}
