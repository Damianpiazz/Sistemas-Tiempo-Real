/*
 * Invernadero Inteligente - Arduino ESCLAVO
 * Referencia: README.md - invernadero-inteligente
 *
 * Funcion:
 *   - Lectura de sensores: TMP36 (A0), humedad suelo (A1), fotorresistencia (A2)
 *   - Control de actuadores segun umbrales:
 *       * Temperatura >= 30: servo ventanas a 180° + ventilador ON (pin 12)
 *       * Temperatura < 30:  servo ventanas a 0° + ventilador OFF
 *       * Temperatura < 15:  calefaccion ON (pin 4)
 *       * Humedad <= 60:     riego ON (pin 8)
 *       * Luz <= 40:         tira LED NeoPixels violeta (pin 11)
 *       * Luz > 40:          tira LED apagada
 *   - Responde peticiones I2C del maestro enviando 3 enteros: temperatura, humedad, luz
 *   - Direccion I2C seleccionable (8 para esclavo 1, 7 para esclavo 2)
 *
 * Buenas practicas embebidas / tiempo real:
 *   - Ciclo de control no bloqueante con millis() (50 ms)
 *   - Lectura de sensores con validacion de rango fisico
 *   - Manejadores I2C requestEvent / receiveEvent (no bloqueantes)
 *   - Estado fail-safe al arranque (actuadores apagados, servo en 0°)
 *   - Separacion de responsabilidades: sensado, control, actuacion, comunicacion
 *   - Constantes con nombres descriptivos, sin numeros magicos
 *   - Telemetria por puerto serie para depuracion
 */

#include <Wire.h>
#include <Servo.h>
#include <Adafruit_LiquidCrystal.h>
#include <Adafruit_NeoPixel.h>

// -----------------------------------------------------------------------------
// Direccion I2C del esclavo (cambiar a 7 para el segundo invernadero)
// -----------------------------------------------------------------------------
static constexpr uint8_t SLAVE_ADDRESS = 8;  // Esclavo 1 = 8, Esclavo 2 = 7

// -----------------------------------------------------------------------------
// Pines de hardware
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_TEMP    = A0;   // Sensor TMP36 (analogico)
static constexpr uint8_t PIN_HUM     = A1;   // Sensor humedad suelo (analogico)
static constexpr uint8_t PIN_LUZ     = A2;   // Fotorresistencia (analogico)
static constexpr uint8_t PIN_SERVO   = 13;   // Servomotor ventanas
static constexpr uint8_t PIN_VENTILADOR = 12; // Ventilador
static constexpr uint8_t PIN_RIEGO   = 8;    // Motor riego
static constexpr uint8_t PIN_CALEFACCION = 4; // Lampara calefaccion
static constexpr uint8_t PIN_LED_TIRA = 11;  // Tira LED NeoPixels
static constexpr uint8_t NUM_PIXELS  = 8;    // Cantidad de pixeles NeoPixel

// -----------------------------------------------------------------------------
// Umbrales de control
// -----------------------------------------------------------------------------
static constexpr float TEMP_ALTA     = 30.0f;  // Umbral activacion ventana + ventilador
static constexpr float TEMP_BAJA     = 15.0f;  // Umbral activacion calefaccion
static constexpr int   HUMEDAD_BAJA  = 60;     // Umbral activacion riego
static constexpr int   LUZ_BAJA      = 40;     // Umbral encendido tira LED

// -----------------------------------------------------------------------------
// Parametros de conversion del sensor TMP36
// -----------------------------------------------------------------------------
static constexpr float TMP36_OFFSET_V = 0.5f;  // 0.5 V a 0 °C
static constexpr float TMP36_SCALE    = 100.0f;// 10 mV/°C -> 100 °C/V

// -----------------------------------------------------------------------------
// Timing
// -----------------------------------------------------------------------------
static constexpr unsigned long CICLO_MS = 50;  // Ciclo de lectura y control (50 ms)

// -----------------------------------------------------------------------------
// Objetos globales
// -----------------------------------------------------------------------------
Servo servoVentanas;
Adafruit_LiquidCrystal lcd_1(0);  // Pantalla LCD esclavo (opcional, segun codigo original)
Adafruit_NeoPixel pixels = Adafruit_NeoPixel(NUM_PIXELS, PIN_LED_TIRA, NEO_GRB + NEO_KHZ800);

// -----------------------------------------------------------------------------
// Estructuras de datos
// -----------------------------------------------------------------------------
struct LecturaSensores {
  float temperatura;   // grados Celsius
  int16_t humedad;     // porcentaje escalado (0-117 según mapeo original)
  int16_t luz;         // porcentaje escalado (0-152 según mapeo original)
  bool valida;
};

struct EstadoActuadores {
  bool ventanaAbierta;   // servo a 180°
  bool ventilador;       // pin 12
  bool riego;            // pin 8
  bool calefaccion;      // pin 4
  bool ledTira;          // tira LED violeta
};

// -----------------------------------------------------------------------------
// Estado global
// -----------------------------------------------------------------------------
LecturaSensores sensores{0.0f, 0, 0, false};
EstadoActuadores actuadores{false, false, false, false, false};

unsigned long ultimoCicloMs = 0;

// -----------------------------------------------------------------------------
// Prototipos
// -----------------------------------------------------------------------------
LecturaSensores leerSensores(void);
void evaluarControl(const LecturaSensores& s, EstadoActuadores& a);
void aplicarActuadores(const EstadoActuadores& a);
void manejarI2CRequest(void);
void manejarI2CReceive(int numBytes);
void enviarTelemetria(const LecturaSensores& s, const EstadoActuadores& a);

// -----------------------------------------------------------------------------
// setup - inicializacion segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);

  // Configurar pines de actuadores como salidas y apagar todo (fail-safe)
  pinMode(PIN_VENTILADOR, OUTPUT);
  pinMode(PIN_RIEGO, OUTPUT);
  pinMode(PIN_CALEFACCION, OUTPUT);
  digitalWrite(PIN_VENTILADOR, LOW);
  digitalWrite(PIN_RIEGO, LOW);
  digitalWrite(PIN_CALEFACCION, LOW);

  // Inicializar servomotor en posicion central (0° = cerrado)
  servoVentanas.attach(PIN_SERVO, 500, 2500);
  servoVentanas.write(0);

  // Inicializar tira LED NeoPixels y apagar
  pixels.begin();
  pixels.clear();
  pixels.show();

  // Inicializar LCD esclavo (opcional)
  lcd_1.begin(16, 2);
  lcd_1.setBacklight(1);
  lcd_1.clear();
  lcd_1.setCursor(0, 0);
  lcd_1.print("ESCLAVO");
  lcd_1.setCursor(0, 1);
  lcd_1.print("Dir I2C:");
  lcd_1.print(SLAVE_ADDRESS);
  delay(800);
  lcd_1.clear();

  // Inicializar bus I2C como esclavo
  Wire.begin(SLAVE_ADDRESS);
  Wire.onRequest(manejarI2CRequest);
  Wire.onReceive(manejarI2CReceive);

  ultimoCicloMs = millis();

  Serial.print(F("=== Invernadero ESCLAVO Iniciado ==="));
  Serial.print(F(" Direccion I2C: "));
  Serial.println(SLAVE_ADDRESS);
  Serial.println(F("Ciclo: 50 ms | Puerto serie: 9600 baudios"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // Ejecutar ciclo de control cada CICLO_MS
  if (ahora - ultimoCicloMs >= CICLO_MS) {
    ultimoCicloMs = ahora;

    // 1. Sensado
    LecturaSensores lectura = leerSensores();
    sensores = lectura;

    // 2. Logica de control (umbrales)
    EstadoActuadores nuevoEstado;
    evaluarControl(lectura, nuevoEstado);
    actuadores = nuevoEstado;

    // 3. Aplicar actuadores
    aplicarActuadores(actuadores);

    // 4. Telemetria periodica
    static unsigned long ultimaTelemetria = 0;
    if (ahora - ultimaTelemetria >= 1000) {
      ultimaTelemetria = ahora;
      enviarTelemetria(sensores, actuadores);
    }
  }
}

// -----------------------------------------------------------------------------
// Lectura de sensores con validacion
// -----------------------------------------------------------------------------
LecturaSensores leerSensores(void) {
  LecturaSensores s{0.0f, 0, 0, false};

  // --- Temperatura: TMP36 en A0 ---
  // Formula original: Temperatura = -40 + 0.488155 * (analogRead(A0) - 20)
  int rawTemp = analogRead(PIN_TEMP);
  float voltaje = (rawTemp / 1023.0f) * 5.0f;
  float tempC = (voltaje - TMP36_OFFSET_V) * TMP36_SCALE;

  // --- Humedad: sensor suelo en A1 ---
  // Mapeo original: map(analogRead(A1), 0, 1023, 0, 117)
  int rawHum = analogRead(PIN_HUM);
  int humedad = map(rawHum, 0, 1023, 0, 117);
  if (humedad < 0) humedad = 0;
  if (humedad > 117) humedad = 117;

  // --- Luz: fotorresistencia en A2 ---
  // Mapeo original: map(analogRead(A2), 0, 1023, 0, 152)
  int rawLuz = analogRead(PIN_LUZ);
  int luz = map(rawLuz, 0, 1023, 0, 152);
  if (luz < 0) luz = 0;
  if (luz > 152) luz = 152;

  // Sanity check: temperatura en rango fisico razonable (-40 a 60 °C)
  if (tempC >= -40.0f && tempC <= 60.0f) {
    s.temperatura = tempC;
    s.humedad = humedad;
    s.luz = luz;
    s.valida = true;
  }

  return s;
}

// -----------------------------------------------------------------------------
// Evaluacion de control segun umbrales
// -----------------------------------------------------------------------------
void evaluarControl(const LecturaSensores& s, EstadoActuadores& a) {
  if (!s.valida) {
    // Fail-safe: apagar todo si lecturas invalidas
    a.ventanaAbierta = false;
    a.ventilador = false;
    a.riego = false;
    a.calefaccion = false;
    a.ledTira = false;
    return;
  }

  // --- Temperatura: ventanas y ventilador ---
  if (s.temperatura >= TEMP_ALTA) {
    a.ventanaAbierta = true;   // servo a 180° (ventana abierta)
    a.ventilador = true;       // pin 12 HIGH
  } else {
    a.ventanaAbierta = false;  // servo a 0° (ventana cerrada)
    a.ventilador = false;      // pin 12 LOW
  }

  // --- Temperatura baja: calefaccion ---
  a.calefaccion = (s.temperatura < TEMP_BAJA);

  // --- Humedad: riego ---
  a.riego = (s.humedad <= HUMEDAD_BAJA);

  // --- Luz: tira LED NeoPixels ---
  a.ledTira = (s.luz <= LUZ_BAJA);
}

// -----------------------------------------------------------------------------
// Aplicar actuadores fisicos
// -----------------------------------------------------------------------------
void aplicarActuadores(const EstadoActuadores& a) {
  // Servomotor ventanas: 0° cerrado / 180° abierto
  servoVentanas.write(a.ventanaAbierta ? 180 : 0);

  // Ventilador (pin 12)
  digitalWrite(PIN_VENTILADOR, a.ventilador ? HIGH : LOW);

  // Riego (pin 8)
  digitalWrite(PIN_RIEGO, a.riego ? HIGH : LOW);

  // Calefaccion (pin 4)
  digitalWrite(PIN_CALEFACCION, a.calefaccion ? HIGH : LOW);

  // Tira LED NeoPixels (pin 11)
  if (a.ledTira) {
    uint32_t violeta = pixels.Color(128, 0, 128);
    for (int i = 0; i < pixels.numPixels(); i++) {
      pixels.setPixelColor(i, violeta);
    }
    pixels.show();
  } else {
    pixels.clear();
    pixels.show();
  }
}

// -----------------------------------------------------------------------------
// Manejador I2C: solicitud del maestro (envia datos de sensores)
// -----------------------------------------------------------------------------
void manejarI2CRequest(void) {
  if (!sensores.valida) {
    // Enviar ceros si no hay datos validos
    int16_t cero = 0;
    Wire.write((const uint8_t*)&cero, sizeof(cero));
    Wire.write((const uint8_t*)&cero, sizeof(cero));
    Wire.write((const uint8_t*)&cero, sizeof(cero));
    return;
  }

  // Enviar 3 enteros de 16 bits (little-endian)
  Wire.write((const uint8_t*)&sensores.temperatura, sizeof(sensores.temperatura));
  Wire.write((const uint8_t*)&sensores.humedad,    sizeof(sensores.humedad));
  Wire.write((const uint8_t*)&sensores.luz,        sizeof(sensores.luz));
}

// -----------------------------------------------------------------------------
// Manejador I2C: recepcion de datos del maestro (opcional)
// -----------------------------------------------------------------------------
void manejarI2CReceive(int numBytes) {
  // El protocolo original recibe enteros del maestro pero no los usa para control
  // Se mantiene por compatibilidad con la arquitectura maestro-esclavo
  while (Wire.available()) {
    Wire.read();  // Consumir bytes recibidos para no bloquear el bus
  }
}

// -----------------------------------------------------------------------------
// Telemetria por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const LecturaSensores& s, const EstadoActuadores& a) {
  if (!s.valida) {
    Serial.println(F("Error: lecturas de sensores invalidas"));
    return;
  }

  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | DirI2C="));
  Serial.print(SLAVE_ADDRESS);
  Serial.print(F(" | Temp="));
  Serial.print(s.temperatura, 1);
  Serial.print(F("C | Hum="));
  Serial.print(s.humedad);
  Serial.print(F(" | Luz="));
  Serial.print(s.luz);
  Serial.print(F(" | Ventana="));
  Serial.print(a.ventanaAbierta ? F("ABIERTA") : F("CERRADA"));
  Serial.print(F(" | Ventilador="));
  Serial.print(a.ventilador ? F("ON") : F("OFF"));
  Serial.print(F(" | Riego="));
  Serial.print(a.riego ? F("ON") : F("OFF"));
  Serial.print(F(" | Calefaccion="));
  Serial.print(a.calefaccion ? F("ON") : F("OFF"));
  Serial.print(F(" | LED="));
  Serial.println(a.ledTira ? F("ON") : F("OFF"));
}
