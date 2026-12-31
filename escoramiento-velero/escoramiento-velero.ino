/*
 * Correccion de Adrizado de Veleros - Sistema de Control de Escoramiento
 * Referencia: README.md - escoramiento-velero
 *
 * Sensores:
 *   - MPU6050 (A4 SDA, A5 SCL, INT D2): giroscopio + acelerometro, calcula angulo de escora (eje Y)
 * Salidas:
 *   - Servomotor 3001HB (D9): correccion de adrizado, posicion central 90°
 *   - LED Estribor (D7 + 330 Ω): encendido cuando roll > +20°
 *   - LED Babor (D4 + 330 Ω): encendido cuando roll < -20°
 * Comunicacion:
 *   - Puerto serie USB a 9600 baudios para telemetria
 *
 * Buenas practicas embebidas / tiempo real:
 *   - Super-loop no bloqueante (millis(), sin delay())
 *   - Lectura MPU6050 cada 10 ms sin bloquear el sistema
 *   - Validacion de lecturas I2C y sanity check del sensor
 *   - Histeresis en umbrales (+-20°) para evitar parpadeo en bordes
 *   - Estado fail-safe al arranque (servo en 90°, LEDs apagados)
 *   - Separacion de responsabilidades: sensado, logica, actuacion, comunicacion
 *   - Constantes con nombres descriptivos, sin numeros magicos
 *   - Telemetria por puerto serie para depuracion y verificacion
 */

#include <Arduino.h>
#include <Wire.h>
#include <Servo.h>
#include <MPU6050.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_MPU_SDA    = A4;   // MPU6050 SDA (I2C datos)
static constexpr uint8_t PIN_MPU_SCL    = A5;   // MPU6050 SCL (I2C reloj)
static constexpr uint8_t PIN_MPU_INT    = 2;    // MPU6050 interrupcion
static constexpr uint8_t PIN_SERVO      = 9;    // Servomotor 3001HB seńal
static constexpr uint8_t PIN_LED_ESTRIBOR = 7;  // LED estribor (escora > +20°)
static constexpr uint8_t PIN_LED_BABOR    = 4;  // LED babor (escora < -20°)

// -----------------------------------------------------------------------------
// Umbrales de inclinacion (grados)
// -----------------------------------------------------------------------------
static constexpr float UMBRAL_SUPERIOR = 20.0f;   // Límite activación (estribor/derecha)
static constexpr float UMBRAL_INFERIOR = -20.0f;  // Límite activación (babor/izquierda)
static constexpr float HISTERESIS      = 0.5f;    // Banda muerta para evitar chattering

// -----------------------------------------------------------------------------
// Timing parameters
// -----------------------------------------------------------------------------
static constexpr unsigned long CICLO_MS = 10;     // Lectura y control cada 10 ms

// -----------------------------------------------------------------------------
// Global objects
// -----------------------------------------------------------------------------
MPU6050 mpu;
Servo servoMolino;

// -----------------------------------------------------------------------------
// Structures
// -----------------------------------------------------------------------------
struct LecturaSensor {
  int16_t ax, ay, az, gx, gy, gz;
  float pitch;
  float roll;
  bool valida;
};

struct EstadoSistema {
  float roll;
  bool escoraDerecha;   // roll > +20°
  bool escoraIzquierda; // roll < -20°
  bool dentroUmbral;    // -20° <= roll <= +20°
  int posicionServo;    // 0-180°
  bool ledEstribor;
  bool ledBabor;
};

// -----------------------------------------------------------------------------
// Global state
// -----------------------------------------------------------------------------
LecturaSensor ultima_lectura{0, 0, 0, 0, 0, 0, 0.0f, 0.0f, false};
EstadoSistema estado{0.0f, false, false, false, 90, false, false};

unsigned long ultimo_ciclo_ms = 0;

// -----------------------------------------------------------------------------
// Prototypes
// -----------------------------------------------------------------------------
LecturaSensor leerMPU6050(void);
void evaluarControl(const LecturaSensor& lectura, EstadoSistema& est);
void aplicarSalidas(const EstadoSistema& est);
void enviarTelemetria(const LecturaSensor& lectura, const EstadoSistema& est);

// -----------------------------------------------------------------------------
// setup - inicializacion segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);

  // Configuracion de pines
  pinMode(PIN_LED_ESTRIBOR, OUTPUT);
  pinMode(PIN_LED_BABOR, OUTPUT);

  // Estado seguro al arranque: servo en posicion central, LEDs apagados
  servoMolino.attach(PIN_SERVO, 500, 2500);
  servoMolino.write(90);
  digitalWrite(PIN_LED_ESTRIBOR, LOW);
  digitalWrite(PIN_LED_BABOR, LOW);

  // Inicializar bus I2C y sensor MPU6050
  Wire.begin();
  Wire.setClock(400000UL); // I2C fast mode 400 kHz
  mpu.initialize();

  ultimo_ciclo_ms = millis();

  Serial.println(F("=== Correccion de Adrizado de Veleros Iniciado ==="));
  Serial.println(F("Ciclo: 10 ms | Umbrales: +-20° | Servo pin 9"));
  Serial.println(F("MPU6050: A4 SDA, A5 SCL, INT D2"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // Ejecutar control cada CICLO_MS sin bloquear el sistema
  if (ahora - ultimo_ciclo_ms >= CICLO_MS) {
    ultimo_ciclo_ms = ahora;

    // 1. Sensado MPU6050
    LecturaSensor lectura = leerMPU6050();
    ultima_lectura = lectura;

    // 2. Logica de control con umbrales e histeresis
    evaluarControl(lectura, estado);

    // 3. Actuacion (servo + LEDs)
    aplicarSalidas(estado);

    // 4. Telemetria por puerto serie
    enviarTelemetria(lectura, estado);
  }
}

// -----------------------------------------------------------------------------
// Lectura del sensor MPU6050 con validacion
// -----------------------------------------------------------------------------
LecturaSensor leerMPU6050(void) {
  LecturaSensor lectura{0, 0, 0, 0, 0, 0, 0.0f, 0.0f, false};

  // Leer datos crudos del MPU6050 (registros 0x3B-0x48)
  mpu.getMotion6(&lectura.ax, &lectura.ay, &lectura.az,
                 &lectura.gx, &lectura.gy, &lectura.gz);

  // Calcular angulos mediante atan2
  // pitch: rotación alrededor del eje X
  // roll: rotación alrededor del eje Y (angulo de escora)
  lectura.pitch = atan2(-lectura.ax, sqrt(lectura.ay * lectura.ay + lectura.az * lectura.az)) * 180.0 / M_PI;
  lectura.roll  = atan2(lectura.ay, lectura.az) * 180.0 / M_PI;

  // Sanity check: valores razonables del acelerometro
  // Si todos los ejes son cero, el sensor probablemente esta desconectado
  if (lectura.ax == 0 && lectura.ay == 0 && lectura.az == 0) {
    lectura.valida = false;
  } else {
    lectura.valida = true;
  }

  return lectura;
}

// -----------------------------------------------------------------------------
// Evaluacion de control con umbrales e histeresis
// -----------------------------------------------------------------------------
void evaluarControl(const LecturaSensor& lectura, EstadoSistema& est) {
  if (!lectura.valida) {
    // Fail-safe: mantener estado anterior, servo en centro, LEDs apagados
    est.escoraDerecha   = false;
    est.escoraIzquierda = false;
    est.dentroUmbral    = true;
    est.posicionServo   = 90;
    est.ledEstribor     = false;
    est.ledBabor        = false;
    est.roll            = 0.0f;
    return;
  }

  est.roll = lectura.roll;

  // Umbrales con histeresis para evitar oscilacion en los bordes exactos
  if (lectura.roll > (UMBRAL_SUPERIOR + HISTERESIS)) {
    // Escora a estribor (derecha): activar servo en sentido opuesto
    est.escoraDerecha   = true;
    est.escoraIzquierda = false;
    est.dentroUmbral    = false;
    est.posicionServo   = 90 + 1; // Incrementar posicion (sentido opuesto)
    est.ledEstribor     = true;
    est.ledBabor        = false;
  }
  else if (lectura.roll < (UMBRAL_INFERIOR - HISTERESIS)) {
    // Escora a babor (izquierda): activar servo en sentido opuesto
    est.escoraDerecha   = false;
    est.escoraIzquierda = true;
    est.dentroUmbral    = false;
    est.posicionServo   = 90 - 1; // Decrementar posicion (sentido opuesto)
    est.ledEstribor     = false;
    est.ledBabor        = true;
  }
  else {
    // Dentro del umbral admitido: detener servo en posicion central
    est.escoraDerecha   = false;
    est.escoraIzquierda = false;
    est.dentroUmbral    = true;
    est.posicionServo   = 90;
    est.ledEstribor     = false;
    est.ledBabor        = false;
  }

  // Limitar posicion del servo al rango valido 0-180
  if (est.posicionServo < 0)   est.posicionServo = 0;
  if (est.posicionServo > 180) est.posicionServo = 180;
}

// -----------------------------------------------------------------------------
// Aplicar salidas fisicas
// -----------------------------------------------------------------------------
void aplicarSalidas(const EstadoSistema& est) {
  // Servomotor: escribir posicion calculada
  servoMolino.write(est.posicionServo);

  // LEDs indicadores
  digitalWrite(PIN_LED_ESTRIBOR, est.ledEstribor ? HIGH : LOW);
  digitalWrite(PIN_LED_BABOR,    est.ledBabor    ? HIGH : LOW);
}

// -----------------------------------------------------------------------------
// Telemetria por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const LecturaSensor& lectura, const EstadoSistema& est) {
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | Roll="));
  Serial.print(est.roll, 1);
  Serial.print(F("° | Servo="));
  Serial.print(est.posicionServo);
  Serial.print(F("° | Estribor="));
  Serial.print(est.ledEstribor ? F("ON") : F("OFF"));
  Serial.print(F(" | Babor="));
  Serial.print(est.ledBabor ? F("ON") : F("OFF"));

  if (est.escoraDerecha) {
    Serial.print(F(" | Estado=ESCORA_DER"));
  } else if (est.escoraIzquierda) {
    Serial.print(F(" Estado=ESCORA_IZQ"));
  } else {
    Serial.print(F(" Estado=DENTRO_UMBRAL"));
  }

  Serial.println();
}
