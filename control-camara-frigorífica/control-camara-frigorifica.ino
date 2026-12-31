#include <LiquidCrystal.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_TEMP    = A1;   // Sensor TMP36 (analogico)
static constexpr uint8_t PIN_PUERTA  = 7;    // Sensor PING))) trigger/echo alternado
static constexpr uint8_t PIN_LED     = 13;   // LED indicador rojo

// LCD 16x2 paralelo 4 bits
static constexpr uint8_t LCD_RS = 12;
static constexpr uint8_t LCD_EN = 11;
static constexpr uint8_t LCD_D4 = 5;
static constexpr uint8_t LCD_D5 = 4;
static constexpr uint8_t LCD_D6 = 3;
static constexpr uint8_t LCD_D7 = 2;

// -----------------------------------------------------------------------------
// Umbrales y rangos de control
// -----------------------------------------------------------------------------
static constexpr float TEMP_MIN_C   = -15.0f;  // Rango objetivo inferior
static constexpr float TEMP_MAX_C   =   3.0f;  // Rango objetivo superior
static constexpr float HISTERESIS_C =   0.5f;  // Histeresis para evitar rebote en bordes
static constexpr int   DIST_PUERTA_ABIERTA = 335; // Umbral distancia para puerta abierta

// Timing
static constexpr unsigned long CICLO_MS = 1000;  // Periodo de muestreo (1 segundo)
static constexpr unsigned long SENSOR_TIMEOUT_US = 30000; // Timeout lectura ultrasonido (30 ms)

// -----------------------------------------------------------------------------
// Estructuras de datos
// -----------------------------------------------------------------------------
struct LecturaSensores {
  float temperatura_c;   // Grados Celsius
  int   distancia_cm;    // Distancia estimada del sensor ultrasonido (unidades arbitrarias del informe)
  bool  valida;          // True si al menos una lectura es fisicamente valida
};

struct EstadoSistema {
  bool alarma_temperatura;  // Fuera de [-15, 3] °C
  bool alarma_puerta;       // Puerta abierta (distancia > 335)
  bool led_encendido;       // Estado final del LED D13
};

// -----------------------------------------------------------------------------
// Variables globales
// -----------------------------------------------------------------------------
LiquidCrystal lcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

LecturaSensores ultima_lectura{0.0f, 0, false};
EstadoSistema   estado{false, false, false};

unsigned long ultimo_ciclo_ms = 0;
int             ultima_distancia_valida = -1;
bool            lectura_valida_disponible = false;

// -----------------------------------------------------------------------------
// Prototipos de funciones
// -----------------------------------------------------------------------------
LecturaSensores leer_sensores(void);
void evaluar_estado(const LecturaSensores& lectura, EstadoSistema& est);
void aplicar_salidas(const EstadoSistema& est);
void actualizar_lcd(const LecturaSensores& lectura, const EstadoSistema& est);
void enviar_telemetria(const LecturaSensores& lectura, const EstadoSistema& est);

// -----------------------------------------------------------------------------
// setup - inicialización segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  // Configuración de pines
  pinMode(PIN_TEMP, INPUT);
  pinMode(PIN_LED,  OUTPUT);

  // Estado seguro al arranque: LED apagado
  digitalWrite(PIN_LED, LOW);
  estado.led_encendido = false;

  // Inicializar LCD 16x2
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("CAMARA FRIGORIFICA");
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(800);
  lcd.clear();

  ultimo_ciclo_ms = millis();

  Serial.println(F("=== Sistema Control Camara Frigorifica ==="));
  Serial.println(F("Ciclo: 1000 ms | Rango: -15 a 3 °C | Umbral puerta: 335"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante con ciclo fijo de 1 segundo
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // Ejecutar control cada CICLO_MS sin bloquear el sistema
  if (ahora - ultimo_ciclo_ms >= CICLO_MS) {
    ultimo_ciclo_ms = ahora;

    // 1. Sensado con validación
    LecturaSensores lectura = leer_sensores();
    ultima_lectura = lectura;

    // 2. Lógica de control (umbrales + histeresis)
    evaluar_estado(lectura, estado);

    // 3. Actuación (LED + LCD)
    aplicar_salidas(estado);
    actualizar_lcd(lectura, estado);

    // 4. Telemetría por puerto serie
    enviar_telemetria(lectura, estado);
  }
}

// -----------------------------------------------------------------------------
// Lectura de sensores con validación y timeout
// -----------------------------------------------------------------------------
LecturaSensores leer_sensores(void) {
  LecturaSensores lectura{0.0f, 0, false};

  // --- Temperatura: TMP36 en A1 ---
  // Voltaje = (ADC / 1023.0) * 5.0 V
  // tempC = (voltaje - 0.5) * 100.0
  int rawTemp = analogRead(PIN_TEMP);
  float voltaje = (rawTemp / 1023.0f) * 5.0f;
  lectura.temperatura_c = (voltaje - 0.5f) * 100.0f;

  // --- Puerta: PING))) en D7 (trigger/echo alternado) ---
  pinMode(PIN_PUERTA, OUTPUT);
  digitalWrite(PIN_PUERTA, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_PUERTA, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_PUERTA, LOW);
  pinMode(PIN_PUERTA, INPUT);

  unsigned long inicio_espera = micros();
  while (digitalRead(PIN_PUERTA) == LOW) {
    if (micros() - inicio_espera > SENSOR_TIMEOUT_US) {
      // Sin eco: usar último valor válido si existe
      if (lectura_valida_disponible) {
        lectura.distancia_cm = ultima_distancia_valida;
        lectura.valida = true;
      }
      return lectura;
    }
  }

  unsigned long inicio_pulso = micros();
  while (digitalRead(PIN_PUERTA) == HIGH) {
    if (micros() - inicio_pulso > SENSOR_TIMEOUT_US) {
      if (lectura_valida_disponible) {
        lectura.distancia_cm = ultima_distancia_valida;
        lectura.valida = true;
      }
      return lectura;
    }
  }
  unsigned long fin_pulso = micros();

  unsigned long duracion = fin_pulso - inicio_pulso;
  int distancia = static_cast<int>(duracion * 0.01723f);

  // Validar rango físico razonable (descartar 0 o valores absurdos)
  if (distancia <= 0 || distancia > 500) {
    if (lectura_valida_disponible) {
      lectura.distancia_cm = ultima_distancia_valida;
      lectura.valida = true;
    }
    return lectura;
  }

  ultima_distancia_valida = distancia;
  lectura.distancia_cm = distancia;
  lectura.valida = true;
  lectura_valida_disponible = true;

  return lectura;
}

// -----------------------------------------------------------------------------
// Evaluación de estado con histeresis en temperatura
// -----------------------------------------------------------------------------
void evaluar_estado(const LecturaSensores& lectura, EstadoSistema& est) {
  if (!lectura.valida) {
    // Fail-safe: si no hay lectura válida, apagar LED y marcar alarmas como false
    est.alarma_temperatura = false;
    est.alarma_puerta      = false;
    est.led_encendido      = false;
    return;
  }

  // Temperatura: alarma si fuera de [-15, 3] °C
  // Histeresis: una vez activada, se desactiva solo al volver al rango central
  if (lectura.temperatura_c < (TEMP_MIN_C - HISTERESIS_C)) {
    est.alarma_temperatura = true;
  } else if (lectura.temperatura_c > (TEMP_MAX_C + HISTERESIS_C)) {
    est.alarma_temperatura = true;
  } else if (lectura.temperatura_c >= TEMP_MIN_C && lectura.temperatura_c <= TEMP_MAX_C) {
    est.alarma_temperatura = false;
  }
  // Dentro de la banda de histeresis: mantener estado anterior

  // Puerta: alarma si distancia > 335 (puerta abierta)
  est.alarma_puerta = (lectura.distancia_cm > DIST_PUERTA_ABIERTA);

  // LED encendido si hay alguna alarma activa
  est.led_encendido = est.alarma_temperatura || est.alarma_puerta;
}

// -----------------------------------------------------------------------------
// Aplicación de salidas físicas
// -----------------------------------------------------------------------------
void aplicar_salidas(const EstadoSistema& est) {
  digitalWrite(PIN_LED, est.led_encendido ? HIGH : LOW);
}

// -----------------------------------------------------------------------------
// Actualización de pantalla LCD (sin parpadeo innecesario)
// -----------------------------------------------------------------------------
void actualizar_lcd(const LecturaSensores& lectura, const EstadoSistema& est) {
  static float ultima_temp_mostrada = -999.0f;
  static int   ultima_dist_mostrada = -1;
  static bool  ultimo_led_estado    = false;

  // Solo reescribir si algo cambió (ahorra ciclos de LCD y reduce parpadeo)
  bool temp_cambió   = (abs(lectura.temperatura_c - ultima_temp_mostrada) > 0.1f);
  bool dist_cambió   = (lectura.distancia_cm != ultima_dist_mostrada);
  bool led_cambió    = (est.led_encendido != ultimo_led_estado);
  bool alarma_cambió = (est.alarma_temperatura || est.alarma_puerta);

  if (!temp_cambió && !dist_cambió && !led_cambió && !alarma_cambió) {
    return;
  }

  ultima_temp_mostrada = lectura.temperatura_c;
  ultima_dist_mostrada = lectura.distancia_cm;
  ultimo_led_estado    = est.led_encendido;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(lectura.temperatura_c, 1);
  lcd.print(" C");

  lcd.setCursor(0, 1);
  lcd.print("Puerta: ");
  lcd.print(est.alarma_puerta ? F("ABIERTA") : F("CERRADA"));

  // Indicador visual de alarma en la esquina superior derecha
  lcd.setCursor(13, 0);
  lcd.print(est.led_encendido ? F("ALARMA") : F("OK   "));
}

// -----------------------------------------------------------------------------
// Telemetría por puerto serie
// -----------------------------------------------------------------------------
void enviar_telemetria(const LecturaSensores& lectura, const EstadoSistema& est) {
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | Temp="));
  Serial.print(lectura.temperatura_c, 1);
  Serial.print(F("C | Dist="));
  Serial.print(lectura.distancia_cm);
  Serial.print(F(" | Puerta="));
  Serial.print(est.alarma_puerta ? F("ABIERTA") : F("CERRADA"));
  Serial.print(F(" | AlarmaTemp="));
  Serial.print(est.alarma_temperatura ? F("SI") : F("NO"));
  Serial.print(F(" | LED="));
  Serial.println(est.led_encendido ? F("ON") : F("OFF"));
}
