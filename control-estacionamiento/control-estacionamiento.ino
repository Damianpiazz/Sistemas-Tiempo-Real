#include <Arduino.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_TRIGGER   = 7;   // HC-SR04 Trigger
static constexpr uint8_t PIN_ECHO      = 6;   // HC-SR04 Echo
static constexpr uint8_t PIN_BUZZER    = 8;   // Buzzer pasivo
static constexpr uint8_t PIN_LED_VERDE = 12;  // LED RGB verde
static constexpr uint8_t PIN_LED_ROJO  = 13;  // LED RGB rojo

// -----------------------------------------------------------------------------
// Umbrales de distancia (cm)
// -----------------------------------------------------------------------------
static constexpr float DIST_DISPONIBLE_MAX = 50.0f;   // > 50 cm: lugar disponible
static constexpr float DIST_BUZZER_1_MIN   = 20.0f;   // 20-30 cm: 350 Hz
static constexpr float DIST_BUZZER_1_MAX   = 30.0f;
static constexpr float DIST_BUZZER_2_MIN   = 10.0f;   // 10-20 cm: 550 Hz
static constexpr float DIST_BUZZER_2_MAX   = 20.0f;
static constexpr float DIST_BUZZER_3_MAX   = 10.0f;   // <= 10 cm: 700 Hz

// Histeresis para evitar parpadeo en bordes (cm)
static constexpr float HISTERESIS = 2.0f;

// Timing
static constexpr unsigned long CICLO_MS             = 50;     // Lectura cada 50 ms
static constexpr unsigned long SENSOR_TIMEOUT_US    = 30000;  // 30 ms timeout para echo
static constexpr unsigned long BUZZER_INTERMITENTE_MS = 200;  // Patrón intermitente <= 10 cm

// Frecuencias del buzzer (Hz)
static constexpr unsigned int FREQ_BUZZER_1 = 350;
static constexpr unsigned int FREQ_BUZZER_2 = 550;
static constexpr unsigned int FREQ_BUZZER_3 = 700;

// -----------------------------------------------------------------------------
// Estructuras de datos
// -----------------------------------------------------------------------------
enum class ZonaDistancia : uint8_t {
  DISPONIBLE,      // > 50 cm
  OCUPADO_SILENTE, // 30-50 cm: ocupado, sin buzzer
  OCUPADO_1,       // 20-30 cm: buzzer 350 Hz
  OCUPADO_2,       // 10-20 cm: buzzer 550 Hz
  OCUPADO_3        // <= 10 cm: buzzer 700 Hz intermitente
};

struct LecturaSensor {
  float distancia_cm;
  bool valida;
};

struct EstadoSistema {
  ZonaDistancia zona;
  bool led_verde;
  bool led_rojo;
  unsigned int frecuencia_buzzer;
  bool buzzer_activo;
};

// -----------------------------------------------------------------------------
// Variables globales
// -----------------------------------------------------------------------------
LecturaSensor ultima_lectura{0.0f, false};
EstadoSistema estado{
  ZonaDistancia::DISPONIBLE,
  true,  // led_verde
  false, // led_rojo
  0,     // frecuencia_buzzer
  false  // buzzer_activo
};

unsigned long ultimo_ciclo_ms        = 0;
unsigned long ultimo_cambio_buzzer_ms = 0;
bool            buzzer_estado_parpadeo = false;

// -----------------------------------------------------------------------------
// Prototipos
// -----------------------------------------------------------------------------
LecturaSensor leerSensorUltrasonico(void);
ZonaDistancia evaluarZona(float distancia, ZonaDistancia zona_anterior);
void aplicarSalidas(const EstadoSistema& est);
void manejarBuzzerIntermitente(void);
void enviarTelemetria(const LecturaSensor& lectura, const EstadoSistema& est);

// -----------------------------------------------------------------------------
// setup - inicialización segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(PIN_TRIGGER, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);

  // Estado seguro al arranque: lugar disponible, buzzer silenciado
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_VERDE, HIGH);
  digitalWrite(PIN_LED_ROJO, LOW);
  noTone(PIN_BUZZER);

  ultimo_ciclo_ms = millis();

  Serial.println(F("=== Sistema Control Estacionamiento ==="));
  Serial.println(F("Ciclo: 50 ms | Umbral disponible: >50 cm"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // Ejecutar control cada CICLO_MS sin bloquear el sistema
  if (ahora - ultimo_ciclo_ms >= CICLO_MS) {
    ultimo_ciclo_ms = ahora;

    // 1. Sensado
    LecturaSensor lectura = leerSensorUltrasonico();
    ultima_lectura = lectura;

    // 2. Logica de control con histeresis
    ZonaDistancia nueva_zona = evaluarZona(
      lectura.valida ? lectura.distancia_cm : 0.0f,
      estado.zona
    );

    // 3. Determinar actuadores según zona
    EstadoSistema nuevo_estado;
    nuevo_estado.zona = nueva_zona;

    switch (nueva_zona) {
      case ZonaDistancia::DISPONIBLE:
        nuevo_estado.led_verde     = true;
        nuevo_estado.led_rojo      = false;
        nuevo_estado.frecuencia_buzzer = 0;
        nuevo_estado.buzzer_activo   = false;
        break;

      case ZonaDistancia::OCUPADO_SILENTE:
        nuevo_estado.led_verde     = false;
        nuevo_estado.led_rojo      = true;
        nuevo_estado.frecuencia_buzzer = 0;
        nuevo_estado.buzzer_activo   = false;
        break;

      case ZonaDistancia::OCUPADO_1: // 20-30 cm
        nuevo_estado.led_verde     = false;
        nuevo_estado.led_rojo      = true;
        nuevo_estado.frecuencia_buzzer = FREQ_BUZZER_1;
        nuevo_estado.buzzer_activo   = true; // continuo
        break;

      case ZonaDistancia::OCUPADO_2: // 10-20 cm
        nuevo_estado.led_verde     = false;
        nuevo_estado.led_rojo      = true;
        nuevo_estado.frecuencia_buzzer = FREQ_BUZZER_2;
        nuevo_estado.buzzer_activo   = true; // continuo
        break;

      case ZonaDistancia::OCUPADO_3: // <= 10 cm
        nuevo_estado.led_verde     = false;
        nuevo_estado.led_rojo      = true;
        nuevo_estado.frecuencia_buzzer = FREQ_BUZZER_3;
        nuevo_estado.buzzer_activo   = true; // intermitente
        break;
    }

    estado = nuevo_estado;

    // 4. Actuacion
    aplicarSalidas(estado);

    // 5. Telemetria
    enviarTelemetria(lectura, estado);
  }

  // 6. Manejo intermitente del buzzer (fuera del ciclo principal, no bloqueante)
  manejarBuzzerIntermitente();
}

// -----------------------------------------------------------------------------
// Lectura HC-SR04 con timeout (no se bloquea si no hay eco)
// -----------------------------------------------------------------------------
LecturaSensor leerSensorUltrasonico(void) {
  LecturaSensor lectura{0.0f, false};

  // Generar pulso trigger
  digitalWrite(PIN_TRIGGER, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIGGER, LOW);

  // Medir flanco ascendente del echo con timeout
  pinMode(PIN_ECHO, INPUT);
  unsigned long inicio = micros();
  while (digitalRead(PIN_ECHO) == LOW) {
    if (micros() - inicio > SENSOR_TIMEOUT_US) {
      return lectura; // invalida por timeout
    }
  }

  // Medir duracion del pulso alto con timeout
  unsigned long startPulso = micros();
  while (digitalRead(PIN_ECHO) == HIGH) {
    if (micros() - startPulso > SENSOR_TIMEOUT_US) {
      return lectura; // invalida por timeout
    }
  }
  unsigned long finPulso = micros();

  unsigned long duracion = finPulso - startPulso;
  float distancia = duracion * 0.01723f; // cm

  // Sanity check: rango fisico del HC-SR04 (2 cm a 400 cm)
  if (distancia >= 2.0f && distancia <= 400.0f) {
    lectura.distancia_cm = distancia;
    lectura.valida = true;
  }

  return lectura;
}

// -----------------------------------------------------------------------------
// Evaluacion de zona con histeresis (evita oscilacion en bordes)
// -----------------------------------------------------------------------------
ZonaDistancia evaluarZona(float distancia, ZonaDistancia zona_anterior) {
  if (distancia <= 0.0f) {
    return zona_anterior; // lectura invalida: mantener estado anterior
  }

  float d = distancia;

  if (d > DIST_DISPONIBLE_MAX + HISTERESIS) {
    return ZonaDistancia::DISPONIBLE;
  }

  if (d <= DIST_DISPONIBLE_MAX - HISTERESIS) {
    if (d > DIST_BUZZER_1_MAX + HISTERESIS) {
      // 30-50 cm: ocupado sin buzzer
      return ZonaDistancia::OCUPADO_SILENTE;
    }
    if (d > DIST_BUZZER_2_MAX - HISTERESIS && d <= DIST_BUZZER_1_MAX + HISTERESIS) {
      return ZonaDistancia::OCUPADO_1;
    }
    if (d > DIST_BUZZER_3_MAX - HISTERESIS && d <= DIST_BUZZER_2_MAX + HISTERESIS) {
      return ZonaDistancia::OCUPADO_2;
    }
    if (d <= DIST_BUZZER_3_MAX + HISTERESIS) {
      return ZonaDistancia::OCUPADO_3;
    }
  }

  return zona_anterior;
}

// -----------------------------------------------------------------------------
// Aplicar salidas digitales
// -----------------------------------------------------------------------------
void aplicarSalidas(const EstadoSistema& est) {
  // LEDs RGB
  digitalWrite(PIN_LED_VERDE, est.led_verde ? HIGH : LOW);
  digitalWrite(PIN_LED_ROJO,  est.led_rojo  ? HIGH : LOW);

  // Buzzer continuo (zonas 1 y 2)
  if (est.buzzer_activo && est.frecuencia_buzzer > 0 &&
      est.zona != ZonaDistancia::OCUPADO_3) {
    tone(PIN_BUZZER, est.frecuencia_buzzer);
  }
}

// -----------------------------------------------------------------------------
// Manejo intermitente del buzzer para <= 10 cm (no bloqueante)
// -----------------------------------------------------------------------------
void manejarBuzzerIntermitente(void) {
  if (estado.zona != ZonaDistancia::OCUPADO_3 || !estado.buzzer_activo) {
    noTone(PIN_BUZZER);
    buzzer_estado_parpadeo = false;
    return;
  }

  unsigned long ahora = millis();
  if (ahora - ultimo_cambio_buzzer_ms >= BUZZER_INTERMITENTE_MS) {
    ultimo_cambio_buzzer_ms = ahora;
    buzzer_estado_parpadeo = !buzzer_estado_parpadeo;

    if (buzzer_estado_parpadeo) {
      tone(PIN_BUZZER, FREQ_BUZZER_3);
    } else {
      noTone(PIN_BUZZER);
    }
  }
}

// -----------------------------------------------------------------------------
// Telemetria por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const LecturaSensor& lectura, const EstadoSistema& est) {
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | Dist="));
  Serial.print(lectura.valida ? lectura.distancia_cm : -1.0, 1);
  Serial.print(F("cm | Zona="));

  switch (est.zona) {
    case ZonaDistancia::DISPONIBLE:     Serial.print(F("DISPONIBLE")); break;
    case ZonaDistancia::OCUPADO_SILENTE: Serial.print(F("OCUPADO_SILENTE")); break;
    case ZonaDistancia::OCUPADO_1:      Serial.print(F("OCUPADO_1")); break;
    case ZonaDistancia::OCUPADO_2:      Serial.print(F("OCUPADO_2")); break;
    case ZonaDistancia::OCUPADO_3:      Serial.print(F("OCUPADO_3")); break;
  }

  Serial.print(F(" | LED_Verde="));
  Serial.print(est.led_verde ? F("ON") : F("OFF"));
  Serial.print(F(" | LED_Rojo="));
  Serial.print(est.led_rojo ? F("ON") : F("OFF"));
  Serial.print(F(" | Buzzer="));
  Serial.print(est.buzzer_activo ? F("ON") : F("OFF"));
  Serial.print(F(" | Freq="));
  Serial.print(est.frecuencia_buzzer);
  Serial.println(F(" Hz"));
}
