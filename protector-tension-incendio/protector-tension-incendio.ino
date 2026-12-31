/*
 * Protector de Tension y Detector de Incendio
 * Mejorado segun la especificacion del Disyuntor Inteligente (STR 2026)
 *
 * Maquina de 5 estados con prioridades estrictas, histéresis de rearme,
 * enclavamiento termico y senalizacion visual/sonora.
 *
 * Estados:
 *   ESPERA_REARME (inicial) - rele cortado, led rojo fijo
 *   NORMAL                - rele habilitado, led verde fijo
 *   SUBTENSION            - rele cortado, led rojo fijo, buzzer continuo
 *   SOBRETENSION          - rele cortado, led rojo fijo, buzzer continuo
 *   INCENDIO (enclavado)    - rele cortado, led azul fijo, led rojo + buzzer
 *                            intermitentes cada 300 ms; solo se sale con RESET
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =====================================================
// PINES
// =====================================================

#define PIN_SENSOR      A0   // LM35 (opcional, sensor real)
#define PIN_POT_TEMP    A1   // potenciometro temperatura (simulado)
#define PIN_POT_TENSION A2   // potenciometro tension (simulado)

#define PIN_RELE        8
#define PIN_BUZZER      9

#define PIN_LED_NORMAL  6    // verde
#define PIN_LED_FALLA   7    // rojo
#define PIN_EXTINCION   10   // azul

#define LCD_ADDR        0x27
#define LCD_COLS        16
#define LCD_ROWS         2

// =====================================================
// UMbrales de proteccion
// =====================================================

const float TEMP_ALARMA    = 70.0;   // °C  umbral de incendio
const float V_MIN          = 180.0;  // V   subtension (corte)
const float V_MAX          = 242.0;  // V   sobretension (corte)
const float V_REARME_MIN   = 185.0;  // V   banda estrecha rearme (bajo)
const float V_REARME_MAX   = 237.0;  // V   banda estrecha rearme (alto)
const float TENSION_REF    = 5.0;    // V   referencia ADC

// true: potenciometro para simular temperatura
// false: LM35 conectado a A0
const bool USAR_POT_TEMPERATURA = true;

// =====================================================
// TIEMPOS (no bloqueante, millis / micros)
// =====================================================

const unsigned long INTERVALO_LECTURA  = 100;   // ms  muestreo y evaluacion
const unsigned long INTERVALO_PARPADEO = 300;   // ms  alarma intermitente incendio
const unsigned long INTERVALO_LCD      = 500;   // ms  refresco LCD
const unsigned long INTERVALO_REPORTE  = 1000;  // ms  telemetría UART
const unsigned long TIEMPO_REARME      = 3000;  // ms  ventana estable para rearme

const unsigned long BAUD = 115200;

// =====================================================
// ESTADOS (maquina de 5 estados, 1-seguro)
// =====================================================

enum Estado : uint8_t {
  EST_ESPERA_REARME = 0,
  EST_NORMAL        = 1,
  EST_SUBTENSION    = 2,
  EST_SOBRETENSION  = 3,
  EST_INCENDIO      = 4
};

const char* NOMBRE_ESTADO[] = {
  "ESPERA_REARME",
  "NORMAL",
  "SUBTENSION",
  "SOBRETENSION",
  "INCENDIO"
};

Estado estado = EST_ESPERA_REARME;
Estado estadoAnterior = EST_ESPERA_REARME;
bool cambioEstado = false;

// =====================================================
// VARIABLES DE TEMPORIZACION
// =====================================================

unsigned long tiempoUltimaLectura   = 0;
unsigned long tiempoUltimoParpadeo  = 0;
unsigned long tiempoUltimoLCD       = 0;
unsigned long tiempoUltimoReporte   = 0;
unsigned long desdeTensionEstable   = 0;
bool esperandoTensionEstable        = false;

bool estadoAlarma   = false;   // parpadeo led rojo / buzzer incendio
bool buzzerActivo   = false;   // evita retrigger de tone() en cada ciclo

// Metricas temporales (dt_ult, dt_max, control)
unsigned long dtUlt      = 0;
unsigned long dtMax      = 0;
unsigned long tiempoUltimaMuestra = 0;

// Lecturas compartidas (usadas por LCD y telemetria)
float gTension = 0.0;
float gTemperatura = 0.0;

// =====================================================
// LCD
// =====================================================

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);
bool lcdListo = false;

// =====================================================
// LECTURA DE SENSORES
// =====================================================

float leerTemperatura()
{
  int adc;

  if (USAR_POT_TEMPERATURA)
  {
    adc = analogRead(PIN_POT_TEMP);
    // Simulacion 0 a 100 °C
    return (adc / 1023.0) * 100.0;
  }

  adc = analogRead(PIN_SENSOR);
  float tension = adc * (TENSION_REF / 1023.0);
  return tension * 100.0; // LM35: 10 mV/°C
}

float leerTension()
{
  int adc = analogRead(PIN_POT_TENSION);
  // Simula 0 a 300 V
  return (adc / 1023.0) * 300.0;
}

// =====================================================
// MAQUINA DE ESTADOS (evaluarEstado)
// =====================================================

void evaluarEstado(unsigned long ahoraMs, float temperatura, float tension)
{
  // Prioridad absoluta: enclavamiento termico.
  // Ningun rearme automatico sale de INCENDIO.
  if (estado == EST_INCENDIO)
    return;

  if (temperatura >= TEMP_ALARMA)
  {
    estado = EST_INCENDIO;
    esperandoTensionEstable = false;
    estadoAlarma = true;
    tiempoUltimoParpadeo = ahoraMs;
    return;
  }

  // Falla de tension: corte inmediato (primer muestreo fuera de rango).
  if (tension < V_MIN)
  {
    estado = EST_SUBTENSION;
    esperandoTensionEstable = false;
    return;
  }

  if (tension > V_MAX)
  {
    estado = EST_SOBRETENSION;
    esperandoTensionEstable = false;
    return;
  }

  // Si ya estamos en NORMAL, histéresis: seguimos habilitados dentro de 180-242 V.
  if (estado == EST_NORMAL)
    return;

  // Arranque o despues de una falla: exigir banda estrecha 185-237 V durante 3000 ms continuos.
  bool tensionApta = (tension >= V_REARME_MIN && tension <= V_REARME_MAX);

  if (!tensionApta)
  {
    esperandoTensionEstable = false;
    estado = EST_ESPERA_REARME;
    return;
  }

  if (!esperandoTensionEstable)
  {
    esperandoTensionEstable = true;
    desdeTensionEstable = ahoraMs;
    estado = EST_ESPERA_REARME;
    return;
  }

  if (ahoraMs - desdeTensionEstable >= TIEMPO_REARME)
  {
    estado = EST_NORMAL;
    esperandoTensionEstable = false;
  }
  else
  {
    estado = EST_ESPERA_REARME;
  }
}

// =====================================================
// SALIDAS (aplicarSalidas)
// =====================================================

void setBuzzer(bool activo)
{
  if (activo == buzzerActivo)
    return;
  buzzerActivo = activo;
  if (activo)
    tone(PIN_BUZZER, 1000);
  else
    noTone(PIN_BUZZER);
}

void aplicarSalidas(unsigned long ahoraMs, Estado est)
{
  bool fallaTension = (est == EST_SUBTENSION || est == EST_SOBRETENSION);
  bool incendio     = (est == EST_INCENDIO);

  // Rele: HIGH habilita carga solo en NORMAL; cualquier otro estado corta.
  digitalWrite(PIN_RELE, (est == EST_NORMAL) ? HIGH : LOW);

  // Leds por estado.
  if (incendio)
  {
    digitalWrite(PIN_LED_NORMAL, LOW);
    digitalWrite(PIN_EXTINCION, HIGH);

    if (ahoraMs - tiempoUltimoParpadeo >= INTERVALO_PARPADEO)
    {
      tiempoUltimoParpadeo = ahoraMs;
      estadoAlarma = !estadoAlarma;
    }

    digitalWrite(PIN_LED_FALLA, estadoAlarma ? HIGH : LOW);
    setBuzzer(estadoAlarma);
  }
  else if (fallaTension)
  {
    digitalWrite(PIN_LED_NORMAL, LOW);
    digitalWrite(PIN_LED_FALLA, HIGH);
    digitalWrite(PIN_EXTINCION, LOW);
    setBuzzer(true);
    estadoAlarma = false;
  }
  else if (est == EST_NORMAL)
  {
    digitalWrite(PIN_LED_NORMAL, HIGH);
    digitalWrite(PIN_LED_FALLA, LOW);
    digitalWrite(PIN_EXTINCION, LOW);
    setBuzzer(false);
    estadoAlarma = false;
  }
  else // ESPERA_REARME
  {
    digitalWrite(PIN_LED_NORMAL, LOW);
    digitalWrite(PIN_LED_FALLA, HIGH);
    digitalWrite(PIN_EXTINCION, LOW);
    setBuzzer(false);
    estadoAlarma = false;
  }
}

// =====================================================
// LCD (refresco cada 500 ms o al cambiar de estado)
// =====================================================

void actualizarLCD(unsigned long ahoraMs)
{
  if (!lcdListo)
    return;

  bool refrescar = cambioEstado || (ahoraMs - tiempoUltimoLCD >= INTERVALO_LCD);
  if (!refrescar)
    return;

  tiempoUltimoLCD = ahoraMs;

  lcd.clear();
  lcd.setCursor(0, 0);

  // Linea 1: mediciones (max 16 caracteres: "V:300.0 T:100.0C")
  lcd.print("V:");
  lcd.print(gTension, 1);
  lcd.print(" T:");
  lcd.print(gTemperatura, 1);
  lcd.print("C");

  // Linea 2: estado o cuenta regresiva de rearme.
  lcd.setCursor(0, 1);
  switch (estado)
  {
    case EST_ESPERA_REARME:
      if (esperandoTensionEstable)
      {
        unsigned long restante = TIEMPO_REARME - (ahoraMs - desdeTensionEstable);
        lcd.print("CONECTA EN ");
        lcd.print((restante + 999UL) / 1000UL);
        lcd.print("s");
      }
      else
      {
        lcd.print("ESPERA TENSION");
      }
      break;
    case EST_NORMAL:
      lcd.print("ENERGIA NORMAL");
      break;
    case EST_SUBTENSION:
      lcd.print("TENSION MUY BAJA");
      break;
    case EST_SOBRETENSION:
      lcd.print("TENSION MUY ALTA");
      break;
    case EST_INCENDIO:
      lcd.print("INCENDIO - RESET");
      break;
  }
}

// =====================================================
// TELEMETRIA POR UART
// =====================================================

void reporteSerie(unsigned long ahoraMs, float temperatura, float tension,
                  unsigned long controlUs)
{
  static unsigned long ultimoReporte = 0;
  if (ahoraMs - ultimoReporte < INTERVALO_REPORTE)
    return;
  ultimoReporte = ahoraMs;

  Serial.print("t=");
  Serial.print(ahoraMs);
  Serial.print("ms | V=");
  Serial.print(tension, 1);
  Serial.print("V | T=");
  Serial.print(temperatura, 1);
  Serial.print("C | Estado=");
  Serial.print(NOMBRE_ESTADO[estado]);
  Serial.print(" | Carga=");
  Serial.print((estado == EST_NORMAL) ? "ON" : "OFF");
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

  // Estado seguro al arranque: fijar niveles antes de configurar salidas.
  digitalWrite(PIN_RELE, LOW);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_NORMAL, LOW);
  digitalWrite(PIN_LED_FALLA, HIGH);   // rojo fijo: espera de rearme
  digitalWrite(PIN_EXTINCION, LOW);

  pinMode(PIN_SENSOR, INPUT);
  pinMode(PIN_POT_TEMP, INPUT);
  pinMode(PIN_POT_TENSION, INPUT);

  pinMode(PIN_RELE, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_NORMAL, OUTPUT);
  pinMode(PIN_LED_FALLA, OUTPUT);
  pinMode(PIN_EXTINCION, OUTPUT);

  buzzerActivo = false;

  // LCD I2C.
  Wire.begin();
  Wire.setClock(100000UL);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("PROTECTOR");
  lcd.setCursor(0, 1);
  lcd.print("TENSION-INCENDIO");
  delay(800);
  lcd.clear();
  lcdListo = true;

  Serial.println("======================================");
  Serial.println(" PROTECTOR DE TENSION Y DETECTOR DE INCENDIO");
  Serial.println(" Maquina de 5 estados - STR 2026");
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

    float temperatura = leerTemperatura();
    float tension     = leerTension();
    gTemperatura = temperatura;
    gTension     = tension;

    Estado estadoAntes = estado;
    evaluarEstado(ahora, temperatura, tension);
    cambioEstado = (estado != estadoAntes);
    estadoAnterior = estadoAntes;

    aplicarSalidas(ahora, estado);

    unsigned long finControl = micros();
    unsigned long controlUs = finControl - inicioControl;

    // Telemetria y LCD (despues de actualizar salidas, para no retrasar el rele).
    if (cambioEstado)
      reporteEvento(ahora);
    reporteSerie(ahora, temperatura, tension, controlUs);
    actualizarLCD(ahora);
  }

  // El parpadeo de alarma en INCENDIO se gestiona dentro de aplicarSalidas
  // con su propio temporizador (300 ms), independiente del muestreo de 100 ms.
}
