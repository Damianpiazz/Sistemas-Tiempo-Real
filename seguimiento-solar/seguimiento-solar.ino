#include <Arduino.h>
#include <Servo.h>
#include <LiquidCrystal.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_LDR_ARRIBA_DERECHA = A0;  // LDR superior derecho
static constexpr uint8_t PIN_LDR_ARRIBA_IZQUIERDA = A1; // LDR superior izquierdo
static constexpr uint8_t PIN_LDR_ABAJO_DERECHA  = A2;  // LDR inferior derecho
static constexpr uint8_t PIN_LDR_ABAJO_IZQUIERDA = A3; // LDR inferior izquierdo
static constexpr uint8_t PIN_SWITCH_MODO        = 12;  // Selector Manual/Automatico
static constexpr uint8_t PIN_SWITCH_EJE         = 11;  // Selector Horizontal/Vertical
static constexpr uint8_t PIN_POTENCIOMETRO      = A4;  // Control manual 0-1023
static constexpr uint8_t PIN_SERVO_VERTICAL     = 5;   // PWM servo vertical
static constexpr uint8_t PIN_SERVO_HORIZONTAL   = 6;   // PWM servo horizontal

// LCD 16x2 pines: RS=13, EN=10, D4=3, D5=4, D6=2, D7=7
static constexpr uint8_t LCD_RS = 13;
static constexpr uint8_t LCD_EN = 10;
static constexpr uint8_t LCD_D4 = 3;
static constexpr uint8_t LCD_D5 = 4;
static constexpr uint8_t LCD_D6 = 2;
static constexpr uint8_t LCD_D7 = 7;

// -----------------------------------------------------------------------------
// Umbrales y limites
// -----------------------------------------------------------------------------
static constexpr int SERVO_LIMITE_BAJO   = 0;   // ° minimo
static constexpr int SERVO_LIMITE_ALTO   = 180; // ° maximo
static constexpr int PASO_AJUSTE         = 1;   // ° por ciclo automatico
static constexpr int HISTERESIS_LDR      = 5;   // umbral ADC para evitar reajuste continuo

// -----------------------------------------------------------------------------
// Timing parameters (ms)
// -----------------------------------------------------------------------------
static constexpr unsigned long CICLO_AUTOMATICO_MS = 50;   // ciclo control automatico
static constexpr unsigned long DEBOUNCE_MODO_MS    = 50;   // antirrebote switch modo
static constexpr unsigned long DEBOUNCE_EJE_MS     = 50;   // antirrebote switch eje
static constexpr unsigned long INTERVALO_LCD_MS    = 200;  // refresco LCD

// -----------------------------------------------------------------------------
// Estados del sistema
// -----------------------------------------------------------------------------
enum class ModoOperacion : uint8_t {
  AUTOMATICO,
  MANUAL
};

enum class EjeActivo : uint8_t {
  HORIZONTAL,
  VERTICAL
};

struct LecturaSensores {
  int arriba_derecha;
  int arriba_izquierda;
  int abajo_derecha;
  int abajo_izquierda;
  int potenciometro;
  bool switch_modo;
  bool switch_eje;
};

struct EstadoControl {
  ModoOperacion modo;
  EjeActivo eje;
  int servo_vertical;
  int servo_horizontal;
  bool lcd_actualizar;
};

// -----------------------------------------------------------------------------
// Objetos globales
// -----------------------------------------------------------------------------
Servo servo_vertical;
Servo servo_horizontal;
LiquidCrystal lcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

// -----------------------------------------------------------------------------
// Estado global
// -----------------------------------------------------------------------------
LecturaSensores sensores{0, 0, 0, 0, 0, false, false};
EstadoControl control{
  ModoOperacion::AUTOMATICO,
  EjeActivo::HORIZONTAL,
  90,  // servo_vertical inicial
  90,  // servo_horizontal inicial
  true // lcd_actualizar
};

unsigned long ultimo_ciclo_ms      = 0;
unsigned long ultimo_cambio_modo_ms = 0;
unsigned long ultimo_cambio_eje_ms  = 0;
unsigned long ultimo_lcd_ms        = 0;

// Valores previos para deteccion de flanco y debounce
bool switch_modo_anterior = false;
bool switch_eje_anterior  = false;

// Últimos valores mostrados en LCD (evitar parpadeo)
static int ultimo_sv_mostrado = -1;
static int ultimo_sh_mostrado = -1;
static ModoOperacion ultimo_modo_mostrado = ModoOperacion::AUTOMATICO;

// -----------------------------------------------------------------------------
// Prototipos
// -----------------------------------------------------------------------------
LecturaSensores leerSensores(void);
void evaluarControl(const LecturaSensores& s, EstadoControl& c);
void aplicarSalidas(const EstadoControl& c);
void actualizarLCD(const EstadoControl& c);
void enviarTelemetria(const LecturaSensores& s, const EstadoControl& c);
bool leerSwitchConDebounce(uint8_t pin, bool& estado_anterior, unsigned long& ultimo_tiempo, unsigned long debounce_ms);

// -----------------------------------------------------------------------------
// setup - inicializacion segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);

  // Configuracion de pines de entrada
  pinMode(PIN_SWITCH_MODO, INPUT);
  pinMode(PIN_SWITCH_EJE, INPUT);
  pinMode(PIN_POTENCIOMETRO, INPUT);

  // Estado seguro al arranque: servos en posicion central (90°)
  servo_vertical.attach(PIN_SERVO_VERTICAL, 500, 2500);
  servo_horizontal.attach(PIN_SERVO_HORIZONTAL, 500, 2500);
  servo_vertical.write(90);
  servo_horizontal.write(90);

  // Inicializar LCD 16x2
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Seguidor.Solar2X");
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(800);
  lcd.clear();

  // Lectura inicial de switches para establecer estado previo
  switch_modo_anterior = digitalRead(PIN_SWITCH_MODO) == HIGH;
  switch_eje_anterior  = digitalRead(PIN_SWITCH_EJE) == HIGH;

  // Modo inicial segun switch
  control.modo = (switch_modo_anterior) ? ModoOperacion::AUTOMATICO : ModoOperacion::MANUAL;
  control.eje  = (switch_eje_anterior)  ? EjeActivo::VERTICAL   : EjeActivo::HORIZONTAL;

  ultimo_ciclo_ms = millis();
  ultimo_lcd_ms = millis();

  Serial.println(F("=== Sistema Seguimiento Solar 2X ==="));
  Serial.println(F("Ciclo: 50 ms | Limites: 0-180°"));
  Serial.println(F("Pines: LDR A0-A3 | Modo D12 | Eje D11 | Pot A4"));
  Serial.println(F("Servos: V=D5 | H=D6 | LCD: D13,D10,D3,D4,D2,D7"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // Ejecutar control cada CICLO_AUTOMATICO_MS
  if (ahora - ultimo_ciclo_ms >= CICLO_AUTOMATICO_MS) {
    ultimo_ciclo_ms = ahora;

    // 1. Sensado
    LecturaSensores lectura = leerSensores();
    sensores = lectura;

    // 2. Logica de control (modo automatico o manual)
    evaluarControl(lectura, control);

    // 3. Aplicar salidas (servos)
    aplicarSalidas(control);

    // 4. Actualizar LCD si es necesario
    actualizarLCD(control);

    // 5. Telemetria serie
    enviarTelemetria(lectura, control);
  }
}

// -----------------------------------------------------------------------------
// Lectura de todos los sensores y switches con debounce
// -----------------------------------------------------------------------------
LecturaSensores leerSensores(void) {
  LecturaSensores s;

  s.arriba_derecha   = analogRead(PIN_LDR_ARRIBA_DERECHA);
  s.arriba_izquierda = analogRead(PIN_LDR_ARRIBA_IZQUIERDA);
  s.abajo_derecha    = analogRead(PIN_LDR_ABAJO_DERECHA);
  s.abajo_izquierda  = analogRead(PIN_LDR_ABAJO_IZQUIERDA);
  s.potenciometro    = analogRead(PIN_POTENCIOMETRO);

  // Lectura de switches con debounce por flanco
  bool modo_actual   = digitalRead(PIN_SWITCH_MODO) == HIGH;
  bool eje_actual    = digitalRead(PIN_SWITCH_EJE) == HIGH;

  s.switch_modo = leerSwitchConDebounce(PIN_SWITCH_MODO, switch_modo_anterior, ultimo_cambio_modo_ms, DEBOUNCE_MODO_MS);
  s.switch_eje  = leerSwitchConDebounce(PIN_SWITCH_EJE,  switch_eje_anterior,  ultimo_cambio_eje_ms,  DEBOUNCE_EJE_MS);

  return s;
}

// -----------------------------------------------------------------------------
// Lectura de switch con debounce por flanco (no bloqueante)
// -----------------------------------------------------------------------------
bool leerSwitchConDebounce(uint8_t pin, bool& estado_anterior, unsigned long& ultimo_tiempo, unsigned long debounce_ms) {
  bool actual = digitalRead(pin) == HIGH;
  unsigned long ahora = millis();

  if (actual != estado_anterior && (ahora - ultimo_tiempo) >= debounce_ms) {
    estado_anterior = actual;
    ultimo_tiempo = ahora;
    return actual;  // retorno el nuevo estado estable despues de debounce
  }

  return estado_anterior;  // si no hay cambio estable, devolver ultimo estado conocido
}

// -----------------------------------------------------------------------------
// Logica de control principal
// -----------------------------------------------------------------------------
void evaluarControl(const LecturaSensores& s, EstadoControl& c) {
  // Detectar cambio de modo (flanco estable tras debounce)
  if (s.switch_modo != (c.modo == ModoOperacion::AUTOMATICO)) {
    c.modo = (s.switch_modo) ? ModoOperacion::AUTOMATICO : ModoOperacion::MANUAL;
    c.lcd_actualizar = true;
  }

  // Detectar cambio de eje (solo en modo manual)
  if (c.modo == ModoOperacion::MANUAL && s.switch_eje != (c.eje == EjeActivo::VERTICAL)) {
    c.eje = (s.switch_eje) ? EjeActivo::VERTICAL : EjeActivo::HORIZONTAL;
    c.lcd_actualizar = true;
  }

  if (c.modo == ModoOperacion::AUTOMATICO) {
    // --- MODO AUTOMATICO: seguimiento solar ---
    int promedio_arriba   = (s.arriba_izquierda + s.arriba_derecha) / 2;
    int promedio_abajo    = (s.abajo_izquierda + s.abajo_derecha) / 2;
    int promedio_izquierda = (s.arriba_izquierda + s.abajo_izquierda) / 2;
    int promedio_derecha  = (s.arriba_derecha + s.abajo_derecha) / 2;

    // Ajuste servo vertical (arriba/abajo)
    if (promedio_arriba > promedio_abajo + HISTERESIS_LDR) {
      // Mas luz arriba: subir servo (mayor angulo)
      c.servo_vertical = (c.servo_vertical < SERVO_LIMITE_ALTO) ? c.servo_vertical + PASO_AJUSTE : SERVO_LIMITE_ALTO;
      c.lcd_actualizar = true;
    } else if (promedio_abajo > promedio_arriba + HISTERESIS_LDR) {
      // Mas luz abajo: bajar servo (menor angulo)
      c.servo_vertical = (c.servo_vertical > SERVO_LIMITE_BAJO) ? c.servo_vertical - PASO_AJUSTE : SERVO_LIMITE_BAJO;
      c.lcd_actualizar = true;
    }

    // Ajuste servo horizontal (izquierda/derecha)
    if (promedio_izquierda > promedio_derecha + HISTERESIS_LDR) {
      // Mas luz izquierda: mover servo hacia izquierda
      c.servo_horizontal = (c.servo_horizontal < SERVO_LIMITE_ALTO) ? c.servo_horizontal + PASO_AJUSTE : SERVO_LIMITE_ALTO;
      c.lcd_actualizar = true;
    } else if (promedio_derecha > promedio_izquierda + HISTERESIS_LDR) {
      // Mas luz derecha: mover servo hacia derecha
      c.servo_horizontal = (c.servo_horizontal > SERVO_LIMITE_BAJO) ? c.servo_horizontal - PASO_AJUSTE : SERVO_LIMITE_BAJO;
      c.lcd_actualizar = true;
    }
  }
  else {
    // --- MODO MANUAL: control directo por potenciometro ---
    int angulo = map(s.potenciometro, 0, 1023, SERVO_LIMITE_BAJO, SERVO_LIMITE_ALTO);

    if (c.eje == EjeActivo::VERTICAL) {
      if (c.servo_vertical != angulo) {
        c.servo_vertical = angulo;
        c.lcd_actualizar = true;
      }
    } else { // HORIZONTAL
      if (c.servo_horizontal != angulo) {
        c.servo_horizontal = angulo;
        c.lcd_actualizar = true;
      }
    }
  }
}

// -----------------------------------------------------------------------------
// Aplicar salidas a los servomotores
// -----------------------------------------------------------------------------
void aplicarSalidas(const EstadoControl& c) {
  servo_vertical.write(c.servo_vertical);
  servo_horizontal.write(c.servo_horizontal);
}

// -----------------------------------------------------------------------------
// Actualizar LCD solo cuando hay cambios (evitar parpadeo)
// -----------------------------------------------------------------------------
void actualizarLCD(const EstadoControl& c) {
  if (!c.lcd_actualizar) {
    // Tampoco actualizar si pasaron 2 segundos sin cambios (refresco periodico opcional)
    if (millis() - ultimo_lcd_ms < INTERVALO_LCD_MS) {
      return;
    }
  }

  ultimo_lcd_ms = millis();
  c.lcd_actualizar = false;  // consumir bandera

  // Linea 1: Modo de operacion
  lcd.setCursor(0, 0);
  lcd.print(F("Modo: "));
  if (c.modo == ModoOperacion::AUTOMATICO) {
    lcd.print(F("Automatico"));
  } else {
    lcd.print(F("Manual   "));
  }

  // Linea 2: Posiciones de servos
  lcd.setCursor(0, 1);
  lcd.print(F("V:"));
  lcd.print(c.servo_vertical);
  lcd.print(F(" H:"));
  lcd.print(c.servo_horizontal);
  lcd.print(F("   "));  // padding para borrar caracteres residuales

  // Guardar valores mostrados
  ultimo_sv_mostrado = c.servo_vertical;
  ultimo_sh_mostrado = c.servo_horizontal;
  ultimo_modo_mostrado = c.modo;
}

// -----------------------------------------------------------------------------
// Telemetria por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const LecturaSensores& s, const EstadoControl& c) {
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | Modo="));
  Serial.print(c.modo == ModoOperacion::AUTOMATICO ? F("AUTO") : F("MAN"));
  Serial.print(F(" | Eje="));
  Serial.print(c.eje == EjeActivo::VERTICAL ? F("VERT") : F("HORZ"));
  Serial.print(F(" | LDR(AD,AI,AD,AI)="));
  Serial.print(s.arriba_derecha);
  Serial.print(F(","));
  Serial.print(s.arriba_izquierda);
  Serial.print(F(","));
  Serial.print(s.abajo_derecha);
  Serial.print(F(","));
  Serial.print(s.abajo_izquierda);
  Serial.print(F(" | Pot="));
  Serial.print(s.potenciometro);
  Serial.print(F(" | SV="));
  Serial.print(c.servo_vertical);
  Serial.print(F(" SH="));
  Serial.print(c.servo_horizontal);
  Serial.println();
}
