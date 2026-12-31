#include <Arduino.h>

// DHT11 library - se requiere instalar "DHT sensor library" de Adafruit
#include <DHT.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_DHT11    = 8;   // Sensor DHT11 (protocolo 1-wire)
static constexpr uint8_t PIN_PIR      = 2;   // Sensor PIR HC-SR501 (movimiento)
static constexpr uint8_t PIN_LED      = 13;  // LED indicador (simulacion)

// -----------------------------------------------------------------------------
// DHT11 configuration
// -----------------------------------------------------------------------------
static constexpr uint8_t DHT_TYPE = DHT11;

// -----------------------------------------------------------------------------
// Timing parameters
// -----------------------------------------------------------------------------
static constexpr unsigned long DHT_INTERVAL_MS = 4000;  // Lectura DHT11 cada 4 s
static constexpr unsigned long PIR_INTERVAL_MS = 100;   // Lectura PIR cada 100 ms

// -----------------------------------------------------------------------------
// Global objects
// -----------------------------------------------------------------------------
DHT dht(PIN_DHT11, DHT_TYPE);

// -----------------------------------------------------------------------------
// Structures
// -----------------------------------------------------------------------------
struct LecturaAmbiente {
  float humedad;
  float temperatura;
  bool  valida;
};

struct EstadoSistema {
  bool movimiento;
  bool movimiento_anterior;
  bool led_encendido;
};

// -----------------------------------------------------------------------------
// Global state
// -----------------------------------------------------------------------------
LecturaAmbiente ultima_lectura{0.0f, 0.0f, false};
EstadoSistema   estado{false, false, false};

unsigned long ultimo_dht_ms    = 0;
unsigned long ultimo_pir_ms    = 0;

// -----------------------------------------------------------------------------
// Prototypes
// -----------------------------------------------------------------------------
LecturaAmbiente leerDHT11(void);
bool            leerPIR(void);
void            actualizarLED(bool movimiento);
void            enviarTelemetria(const LecturaAmbiente& env, bool movimiento);

// -----------------------------------------------------------------------------
// setup - inicializacion segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);

  // Configuracion de pines
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED, OUTPUT);

  // Estado seguro al arranque
  digitalWrite(PIN_LED, LOW);
  estado.led_encendido = false;
  estado.movimiento = false;
  estado.movimiento_anterior = false;

  // Inicializar sensor DHT11
  dht.begin();

  ultimo_dht_ms = millis();
  ultimo_pir_ms = millis();

  Serial.println(F("=== Control Temperatura y Luz Iniciado ==="));
  Serial.println(F("Puerto serie: 9600 baudios"));
  Serial.println(F("DHT11 pin 8 | PIR pin 2 | LED pin 13"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // --- Lectura PIR cada 100 ms (respuesta rapida a movimiento) ---
  if (ahora - ultimo_pir_ms >= PIR_INTERVAL_MS) {
    ultimo_pir_ms = ahora;

    bool movimiento_actual = leerPIR();
    estado.movimiento = movimiento_actual;

    // Deteccion de flanco para evitar mensajes duplicados y parpadeo innecesario
    if (movimiento_actual != estado.movimiento_anterior) {
      actualizarLED(movimiento_actual);
      estado.movimiento_anterior = movimiento_actual;
      estado.led_encendido = movimiento_actual;

      // Enviar evento de movimiento por serial
      if (movimiento_actual) {
        Serial.println(F("Sensor activado"));
      } else {
        Serial.println(F("Sensor parado"));
      }
    }
  }

  // --- Lectura DHT11 cada 4000 ms (sin bloquear el sistema) ---
  if (ahora - ultimo_dht_ms >= DHT_INTERVAL_MS) {
    ultimo_dht_ms = ahora;

    LecturaAmbiente lectura = leerDHT11();
    ultima_lectura = lectura;

    // Enviar telemetria por serial
    enviarTelemetria(lectura, estado.movimiento);
  }
}

// -----------------------------------------------------------------------------
// Lectura del sensor DHT11 con validacion
// -----------------------------------------------------------------------------
LecturaAmbiente leerDHT11(void) {
  LecturaAmbiente lectura{0.0f, 0.0f, false};

  float humedad = dht.readHumidity();
  float temperatura = dht.readTemperature();

  // Validar que las lecturas no sean NaN y esten en rango fisico razonable
  // DHT11: humedad 20-90%, temperatura 0-50 °C
  if (!isnan(humedad) && !isnan(temperatura) &&
      humedad >= 0.0f && humedad <= 100.0f &&
      temperatura >= 0.0f && temperatura <= 50.0f) {
    lectura.humedad = humedad;
    lectura.temperatura = temperatura;
    lectura.valida = true;
  }

  return lectura;
}

// -----------------------------------------------------------------------------
// Lectura del sensor PIR
// -----------------------------------------------------------------------------
bool leerPIR(void) {
  // PIR HC-SR501 entrega HIGH cuando detecta movimiento
  return digitalRead(PIN_PIR) == HIGH;
}

// -----------------------------------------------------------------------------
// Actualizacion del LED indicador
// -----------------------------------------------------------------------------
void actualizarLED(bool encender) {
  digitalWrite(PIN_LED, encender ? HIGH : LOW);
}

// -----------------------------------------------------------------------------
// Telemetria por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const LecturaAmbiente& env, bool movimiento) {
  if (!env.valida) {
    // Lectura invalida: no enviar datos corruptos
    Serial.println(F("Error: lectura DHT11 invalida"));
    return;
  }

  // Formato especificado: humedad:XX,temperatura:XX
  Serial.print(F("humedad:"));
  Serial.print(env.humedad, 2);
  Serial.print(F(",temperatura:"));
  Serial.print(env.temperatura, 2);
  Serial.println();
}
