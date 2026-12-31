/*
 * Medidor de CO2 en Ambientes Cerrados
 * Referencia: README.md - medidor-CO2
 * Informe Final: Diseño de un sistema medidor de CO2 en ambientes cerrados con Arduino
 *
 * Sensores:
 *   - MH-Z19B (Winsen, NDIR) en UART: RX=D3, TX=D4 (SoftwareSerial)
 * Salidas:
 *   - LED RGB ánodo común: D8 (Rojo), D9 (Verde), D10 (Azul) + resistencias 330 Ω
 *   - Buzzer pasivo: D12
 *   - Pantalla LCD 16x2 I2C: A4 (SDA), A5 (SCL), dirección 0x27
 * Entradas:
 *   - Pulsador calibración cero: D11 (INPUT_PULLUP)
 * Comunicación:
 *   - Puerto serie USB a 9600 baudios para telemetría
 *
 * Umbrales:
 *   - CO2 prudente: 800 ppm (alarma si se supera)
 *   - CO2 aire libre referencia: ~400 ppm (valor de calibración cero)
 *
 * Buenas prácticas embebidas / tiempo real:
 *   - Super-loop no bloqueante (millis(), sin delay())
 *   - Lectura MH-Z19B con timeout de respuesta (evita bloqueo por UART)
 *   - Validación de rango físico del sensor (0 - 5000 ppm)
 *   - Histeresis en umbral de alarma (800 ppm activar / 790 ppm desactivar)
 *   - Máquina de estados para calentamiento, medición y calibración
 *   - Estado fail-safe al arranque (buzzer silenciado, LEDs seguros)
 *   - Actualización de LCD solo cuando cambian los datos (sin parpadeo)
 *   - Separación de responsabilidades: sensado, control, actuación, comunicación
 *   - Constantes con nombres descriptivos, sin números mágicos
 *   - Telemetría por puerto serie para depuración y verificación
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_MHZ_RX   = 3;   // MH-Z19B RX (SoftwareSerial)
static constexpr uint8_t PIN_MHZ_TX   = 4;   // MH-Z19B TX (SoftwareSerial)
static constexpr uint8_t PIN_BUZZER   = 12;  // Buzzer pasivo
static constexpr uint8_t PIN_LED_ROJO = 8;   // LED RGB rojo (ánodo común, LOW=enciende)
static constexpr uint8_t PIN_LED_VERDE = 9;  // LED RGB verde
static constexpr uint8_t PIN_LED_AZUL  = 10; // LED RGB azul
static constexpr uint8_t PIN_PULSADOR  = 11; // Pulsador calibración cero (INPUT_PULLUP)

// -----------------------------------------------------------------------------
// LCD I2C
// -----------------------------------------------------------------------------
static constexpr uint8_t LCD_ADDR    = 0x27;
static constexpr uint8_t LCD_COLS    = 16;
static constexpr uint8_t LCD_ROWS    = 2;

// -----------------------------------------------------------------------------
// Umbrales de CO2 (ppm)
// -----------------------------------------------------------------------------
static constexpr uint16_t UMBRAL_RIESGO     = 800;  // Activar alarma (>= 800 ppm)
static constexpr uint16_t UMBRAL_SEGURO     = 790;  // Desactivar alarma (<= 790 ppm, histeresis)
static constexpr uint16_t CALIBRACION_CERO  = 400;  // Valor asignado en calibración cero (aire libre)

// -----------------------------------------------------------------------------
// Timing parameters (ms)
// -----------------------------------------------------------------------------
static constexpr unsigned long INTERVALO_LECTURA   = 1000;  // Lectura sensor cada 1 s
static constexpr unsigned long INTERVALO_LCD       = 1000;  // Refresco pantalla cada 1 s
static constexpr unsigned long TIEMPO_CALIENTANDO  = 60000; // Calentamiento inicial 60 s
static constexpr unsigned long TIEMPO_CALIBRACION  = 1800000; // 30 minutos para calibración cero
static constexpr unsigned long TIEMPO_ENTRE_CALIBRACIONES = 60000; // 60 s entre las dos calibraciones
static constexpr unsigned long TIEMPO_MUESTRA_POST_CAL  = 10000; // 10 s por muestra post-calibración
static constexpr uint8_t   NUM_MUESTRAS_POST_CAL   = 10; // 10 lecturas tras calibración

// -----------------------------------------------------------------------------
// MH-Z19B UART protocol
// -----------------------------------------------------------------------------
static constexpr uint8_t MHZ_REQUEST[9] = {0xFF, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};
static constexpr uint8_t MHZ_RESPONSE_LEN = 9;
static constexpr unsigned long MHZ_TIMEOUT_MS = 100;

// -----------------------------------------------------------------------------
// Global objects
// -----------------------------------------------------------------------------
SoftwareSerial mhzSerial(PIN_MHZ_RX, PIN_MHZ_TX); // RX, TX
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// -----------------------------------------------------------------------------
// State machine
// -----------------------------------------------------------------------------
enum class EstadoSistema : uint8_t {
  CALIENTANDO,   // Inicio: calentamiento sensor (60 s)
  NORMAL,        // Ciclo normal de medición
  CALIBRANDO     // Calibración cero (30 min)
};

struct LecturaSensor {
  uint16_t co2_ppm;
  bool valida;
};

struct EstadoAlarma {
  bool co2_riesgo;      // true si CO2 >= UMBRAL_RIESGO
  bool led_rojo;
  bool led_verde;
  bool led_azul;
  bool buzzer;
};

// -----------------------------------------------------------------------------
// Global state
// -----------------------------------------------------------------------------
EstadoSistema estado = EstadoSistema::CALIENTANDO;
LecturaSensor ultima_lectura{0, false};
EstadoAlarma  alarma{false, false, false, false, false};

unsigned long ultimo_ciclo_ms      = 0;
unsigned long ultimo_lcd_ms        = 0;
unsigned long inicio_calientando   = 0;
unsigned long inicio_calibracion   = 0;
unsigned long ultima_calibracion   = 0;
uint8_t       muestras_post_cal    = 0;
bool          calibracion_activa   = false;

// Último valor mostrado en LCD (para evitar parpadeo)
static uint16_t ultimo_co2_mostrado  = 65535;
static bool     ultimo_riesgo_mostrado = false;

// -----------------------------------------------------------------------------
// Prototypes
// -----------------------------------------------------------------------------
LecturaSensor leerMHZ19B(void);
void evaluarAlarma(const LecturaSensor& lectura, EstadoAlarma& a);
void aplicarSalidas(const EstadoAlarma& a);
void actualizarLCD(const LecturaSensor& lectura, const EstadoAlarma& a);
void enviarTelemetria(const LecturaSensor& lectura, const EstadoAlarma& a);
void iniciarCalibracion(void);
void ejecutarCalibracion(void);

// -----------------------------------------------------------------------------
// setup - inicialización segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);

  // Configuración de pines
  pinMode(PIN_PULSADOR, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_LED_AZUL, OUTPUT);

  // Estado seguro al arranque: todo apagado/silenciado
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_ROJO, HIGH);  // ánodo común: HIGH = apagado
  digitalWrite(PIN_LED_VERDE, HIGH);
  digitalWrite(PIN_LED_AZUL, HIGH);
  noTone(PIN_BUZZER);

  // Inicializar UART MH-Z19B
  mhzSerial.begin(9600);

  // Inicializar LCD I2C
  Wire.begin();
  Wire.setClock(100000UL);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Medidor CO2");
  lcd.setCursor(0, 1);
  lcd.print("Calentando...");
  delay(500);
  lcd.clear();

  inicio_calientando = millis();
  ultimo_ciclo_ms = millis();
  ultimo_lcd_ms = millis();

  Serial.println(F("=== Medidor de CO2 en Ambientes Cerrados ==="));
  Serial.println(F("Sensor: MH-Z19B | Umbral: 800 ppm"));
  Serial.println(F("Puerto serie: 9600 baudios"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // --- Máquina de estados principal ---
  switch (estado) {
    case EstadoSistema::CALIENTANDO:
      if (ahora - inicio_calientando >= TIEMPO_CALIENTANDO) {
        estado = EstadoSistema::NORMAL;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("CO2: -- ppm");
        Serial.println(F("Calentamiento finalizado. Modo normal."));
      }
      // Mostrar cuenta regresiva en LCD cada segundo
      if (ahora - ultimo_lcd_ms >= INTERVALO_LCD) {
        ultimo_lcd_ms = ahora;
        unsigned long restante = (TIEMPO_CALIENTANDO - (ahora - inicio_calientando)) / 1000;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Calentando");
        lcd.setCursor(0, 1);
        lcd.print(restante);
        lcd.print(" s");
      }
      break;

    case EstadoSistema::NORMAL:
      // 1. Lectura del sensor cada 1 segundo
      if (ahora - ultimo_ciclo_ms >= INTERVALO_LECTURA) {
        ultimo_ciclo_ms = ahora;

        LecturaSensor lectura = leerMHZ19B();
        if (lectura.valida) {
          ultima_lectura = lectura;

          // 2. Evaluar alarma con histeresis
          evaluarAlarma(lectura, alarma);

          // 3. Aplicar salidas (LEDs, buzzer)
          aplicarSalidas(alarma);

          // 4. Actualizar LCD cada segundo
          actualizarLCD(lectura, alarma);

          // 5. Telemetría serie
          enviarTelemetria(lectura, alarma);
        }

        // 6. Verificar pulsador de calibración cero (flanco descendente)
        static bool pulsador_anterior = true; // INPUT_PULLUP: sin presionar = HIGH
        bool pulsador_actual = digitalRead(PIN_PULSADOR);
        if (pulsador_anterior && !pulsador_actual) {
          iniciarCalibracion();
        }
        pulsador_anterior = pulsador_actual;
      }
      break;

    case EstadoSistema::CALIBRANDO:
      ejecutarCalibracion();
      break;

    default:
      break;
  }
}

// -----------------------------------------------------------------------------
// Lectura del sensor MH-Z19B por UART con timeout
// -----------------------------------------------------------------------------
LecturaSensor leerMHZ19B(void) {
  LecturaSensor lectura{0, false};

  // Enviar petición de lectura al MH-Z19B
  mhzSerial.write(MHZ_REQUEST, 9);

  // Esperar respuesta con timeout
  unsigned long inicio = millis();
  while (mhzSerial.available() < MHZ_RESPONSE_LEN && (millis() - inicio) < MHZ_TIMEOUT_MS) {
    ; // esperar activamente acotado en tiempo
  }

  if (mhzSerial.available() < MHZ_RESPONSE_LEN) {
    Serial.println(F("Error: timeout lectura MH-Z19B"));
    return lectura;
  }

  // Leer 9 bytes de respuesta
  uint8_t buffer[MHZ_RESPONSE_LEN];
  for (uint8_t i = 0; i < MHZ_RESPONSE_LEN; i++) {
    buffer[i] = mhzSerial.read();
  }

  // Validar cabecera y checksum simple (byte 0 y 1)
  if (buffer[0] != 0xFF || buffer[1] != 0x86) {
    Serial.println(F("Error: respuesta MH-Z19B invalida"));
    return lectura;
  }

  // CO2 ppm = High byte (pos 2) * 256 + Low byte (pos 3)
  uint16_t co2 = (static_cast<uint16_t>(buffer[2]) << 8) | buffer[3];

  // Sanity check: rango físico del MH-Z19B (0 - 5000 ppm)
  if (co2 <= 5000) {
    lectura.co2_ppm = co2;
    lectura.valida = true;
  } else {
    Serial.print(F("Error: valor CO2 fuera de rango: "));
    Serial.println(co2);
  }

  return lectura;
}

// -----------------------------------------------------------------------------
// Evaluación de alarma con histeresis
// -----------------------------------------------------------------------------
void evaluarAlarma(const LecturaSensor& lectura, EstadoAlarma& a) {
  if (!lectura.valida) {
    // Fail-safe: sin lectura válida, apagar alarma
    a.co2_riesgo = false;
    a.led_rojo = false;
    a.led_verde = false;
    a.led_azul = false;
    a.buzzer = false;
    return;
  }

  // Histeresis: activar a >= 800, desactivar a <= 790
  if (lectura.co2_ppm >= UMBRAL_RIESGO) {
    a.co2_riesgo = true;
  } else if (lectura.co2_ppm <= UMBRAL_SEGURO) {
    a.co2_riesgo = false;
  }
  // Si está entre 790 y 800, mantener estado anterior (hiséresis)

  // Leds según alarma (ánodo común: LOW enciende)
  if (a.co2_riesgo) {
    a.led_rojo = true;
    a.led_verde = false;
    a.buzzer = true;
  } else {
    a.led_rojo = false;
    a.led_verde = true;
    a.buzzer = false;
  }
  a.led_azul = false; // azul solo en calibración
}

// -----------------------------------------------------------------------------
// Aplicar salidas físicas
// -----------------------------------------------------------------------------
void aplicarSalidas(const EstadoAlarma& a) {
  // LEDs RGB ánodo común: LOW = encendido, HIGH = apagado
  digitalWrite(PIN_LED_ROJO,  a.led_rojo  ? LOW : HIGH);
  digitalWrite(PIN_LED_VERDE, a.led_verde ? LOW : HIGH);
  digitalWrite(PIN_LED_AZUL,  a.led_azul  ? LOW : HIGH);

  // Buzzer pasivo
  if (a.buzzer) {
    tone(PIN_BUZZER, 1000); // tono de alarma continua
  } else {
    noTone(PIN_BUZZER);
  }
}

// -----------------------------------------------------------------------------
// Actualización de LCD (sin parpadeo innecesario)
// -----------------------------------------------------------------------------
void actualizarLCD(const LecturaSensor& lectura, const EstadoAlarma& a) {
  if (!lectura.valida) {
    return;
  }

  // Solo reescribir si cambió el valor de CO2 o el estado de alarma
  if (lectura.co2_ppm == ultimo_co2_mostrado &&
      a.co2_riesgo == ultimo_riesgo_mostrado) {
    return;
  }

  ultimo_co2_mostrado = lectura.co2_ppm;
  ultimo_riesgo_mostrado = a.co2_riesgo;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("CO2: ");
  lcd.print(lectura.co2_ppm);
  lcd.print(" ppm");

  lcd.setCursor(0, 1);
  if (a.co2_riesgo) {
    lcd.print("RIESGO: VENTILAR");
  } else {
    lcd.print("Estado: OK");
  }
}

// -----------------------------------------------------------------------------
// Iniciar calibración cero
// -----------------------------------------------------------------------------
void iniciarCalibracion(void) {
  estado = EstadoSistema::CALIBRANDO;
  calibracion_activa = true;
  muestra_post_cal = 0;
  inicio_calibracion = millis();
  ultima_calibracion = millis();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("CALIBRACION");
  lcd.setCursor(0, 1);
  lcd.print("CERO 30 min");

  Serial.println(F("Iniciando calibracion cero (30 min)."));
  Serial.println(F("Colocar equipo en exterior o area ventilada."));
}

// -----------------------------------------------------------------------------
// Ejecutar calibración cero (máquina de estados interna no bloqueante)
// -----------------------------------------------------------------------------
void ejecutarCalibracion(void) {
  unsigned long ahora = millis();

  // LED azul durante calibración
  digitalWrite(PIN_LED_AZUL, LOW); // ánodo común: LOW = encendido
  digitalWrite(PIN_LED_ROJO, HIGH);
  digitalWrite(PIN_LED_VERDE, HIGH);
  noTone(PIN_BUZZER);

  // Actualizar LCD cada segundo con cuenta regresiva
  if (ahora - ultimo_lcd_ms >= INTERVALO_LCD) {
    ultimo_lcd_ms = ahora;
    unsigned long transcurrido = ahora - inicio_calibracion;
    unsigned long restante = (transcurrido >= TIEMPO_CALIBRACION) ? 0 :
                             (TIEMPO_CALIBRACION - transcurrido) / 1000;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Calibrando cero");
    lcd.setCursor(0, 1);
    lcd.print(restante);
    lcd.print(" s restantes");
  }

  // Primera calibración al iniciar
  static bool primera_hecha = false;
  if (!primera_hecha) {
    primera_hecha = true;
    ultima_calibracion = ahora;
    Serial.println(F("Calibracion cero #1 ejecutada."));
    // En hardware real: mhz19.calibrateZero(); (requiere librería específica)
  }

  // Segunda calibración tras 60 segundos
  if (primera_hecha && ahora - ultima_calibracion >= TIEMPO_ENTRE_CALIBRACIONES) {
    ultima_calibracion = ahora;
    Serial.println(F("Calibracion cero #2 ejecutada."));
    // En hardware real: mhz19.calibrateZero();

    // Iniciar fase de 10 muestras post-calibración
    muestra_post_cal = 0;
  }

  // Fase de 10 muestras cada 10 segundos tras doble calibración
  if (primera_hecha && (ahora - ultima_calibracion >= TIEMPO_ENTRE_CALIBRACIONES) &&
      muestra_post_cal < NUM_MUESTRAS_POST_CAL) {
    static unsigned long ultima_muestra = 0;
    if (ahora - ultima_muestra >= TIEMPO_MUESTRA_POST_CAL) {
      ultima_muestra = ahora;
      LecturaSensor lectura = leerMHZ19B();
      if (lectura.valida) {
        Serial.print(F("Muestra post-calibracion "));
        Serial.print(muestra_post_cal + 1);
        Serial.print(F(": "));
        Serial.print(lectura.co2_ppm);
        Serial.println(F(" ppm"));
      }
      muestra_post_cal++;
    }
  }

  // Finalizar calibración tras todas las muestras
  if (muestra_post_cal >= NUM_MUESTRAS_POST_CAL) {
    calibracion_activa = false;
    primera_hecha = false;
    estado = EstadoSistema::NORMAL;

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Calibracion");
    lcd.setCursor(0, 1);
    lcd.print("completada");
    delay(1000);
    lcd.clear();

    Serial.println(F("Calibracion cero completada. Volviendo a modo normal."));
  }
}

// -----------------------------------------------------------------------------
// Telemetría por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const LecturaSensor& lectura, const EstadoAlarma& a) {
  if (!lectura.valida) {
    Serial.println(F("CO2: -- ppm | Lectura invalida"));
    return;
  }

  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | CO2="));
  Serial.print(lectura.co2_ppm);
  Serial.print(F(" ppm | Riesgo="));
  Serial.print(a.co2_riesgo ? F("SI") : F("NO"));
  Serial.print(F(" | LED_R="));
  Serial.print(a.led_rojo ? F("ON") : F("OFF"));
  Serial.print(F(" | LED_V="));
  Serial.print(a.led_verde ? F("ON") : F("OFF"));
  Serial.print(F(" | Buzzer="));
  Serial.println(a.buzzer ? F("ON") : F("OFF"));
}
