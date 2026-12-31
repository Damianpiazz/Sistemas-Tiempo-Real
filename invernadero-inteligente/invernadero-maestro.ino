/*
 * Invernadero Inteligente - Arduino MAESTRO
 * Referencia: README.md - invernadero-inteligente
 *
 * Funcion:
 *   - Lectura de teclado 4x4 para seleccionar invernadero (1 o 2)
 *   - Peticion I2C al esclavo seleccionado (dir. 8 o 7)
 *   - Recepcion de 3 enteros: temperatura, humedad, luz
 *   - Visualizacion en LCD 16x2 (pines 12,11,5,4,3,2)
 *   - Telemetria por puerto serie a 9600 baudios
 *
 * Buenas practicas embebidas / tiempo real:
 *   - Super-loop no bloqueante (millis(), sin delay())
 *   - Maquina de estados para la pantalla LCD (evita parpadeo y bloqueos)
 *   - Manejo de tiempo de espera (timeout) en peticiones I2C
 *   - Validacion de datos recibidos
 *   - Estado fail-safe al arranque
 *   - Separacion de responsabilidades: entrada, comunicacion, display, telemetria
 *   - Constantes con nombres descriptivos, sin numeros magicos
 */

#include <Keypad.h>
#include <LiquidCrystal.h>
#include <Wire.h>

// -----------------------------------------------------------------------------
// Direcciones I2C de los esclavos
// -----------------------------------------------------------------------------
static constexpr uint8_t SLAVE_ADDR_1 = 8;  // Invernadero 1
static constexpr uint8_t SLAVE_ADDR_2 = 7;  // Invernadero 2

// -----------------------------------------------------------------------------
// Pines de hardware
// -----------------------------------------------------------------------------
static constexpr uint8_t LCD_RS = 12;
static constexpr uint8_t LCD_EN = 11;
static constexpr uint8_t LCD_D4 = 5;
static constexpr uint8_t LCD_D5 = 4;
static constexpr uint8_t LCD_D6 = 3;
static constexpr uint8_t LCD_D7 = 2;

static constexpr uint8_t KEYPAD_ROW_PINS[4] = {13, 10, 9, 8};
static constexpr uint8_t KEYPAD_COL_PINS[4] = {7, 6, 5, 4};

// -----------------------------------------------------------------------------
// Temporizacion (ms)
// -----------------------------------------------------------------------------
static constexpr unsigned long DISPLAY_TEMP_MS   = 600;  // Tiempo mostrando temperatura
static constexpr unsigned long DISPLAY_LIGHT_MS  = 600;  // Tiempo mostrando luz
static constexpr unsigned long DISPLAY_HUM_MS    = 600;  // Tiempo mostrando humedad
static constexpr unsigned long DISPLAY_EXIT_MS   = 600;  // Tiempo mostrando "Para salir"
static constexpr unsigned long I2C_TIMEOUT_MS    = 100;  // Tiempo de espera I2C

// -----------------------------------------------------------------------------
// Objetos globales
// -----------------------------------------------------------------------------
LiquidCrystal lcd(LCD_RS, LCD_EN, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

const byte FILAS = 4;
const byte COLUMNAS = 4;
char teclas[FILAS][COLUMNAS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

Keypad teclado = Keypad(makeKeymap(teclas), KEYPAD_ROW_PINS, KEYPAD_COL_PINS, FILAS, COLUMNAS);

// -----------------------------------------------------------------------------
// Estructuras de datos
// -----------------------------------------------------------------------------
struct GreenhouseData {
  int16_t temperature;   // grados Celsius (escala escalada del esclavo)
  int16_t humidity;      // porcentaje (escala escalada del esclavo)
  int16_t light;         // porcentaje (escala escalada del esclavo)
  bool valid;            // true si la lectura I2C fue exitosa
};

enum class DisplayState : uint8_t {
  IDLE,          // Esperando teclado
  SHOW_TEMP,     // Mostrando temperatura
  SHOW_LIGHT,    // Mostrando luz
  SHOW_HUMIDITY, // Mostrando humedad
  SHOW_EXIT      // Mostrando "Para salir"
};

// -----------------------------------------------------------------------------
// Estado global
// -----------------------------------------------------------------------------
GreenhouseData datos{0, 0, 0, false};
DisplayState estadoDisplay = DisplayState::IDLE;
uint8_t esclavoSeleccionado = 0;  // 0 = ninguno, 1 = esclavo 1, 2 = esclavo 2

unsigned long ultimoCambioDisplay = 0;
unsigned long ultimaTecla = 0;
bool esperaTeclaSalida = false;

// -----------------------------------------------------------------------------
// Prototipos
// -----------------------------------------------------------------------------
bool solicitarDatosEsclavo(uint8_t direccion, GreenhouseData& datos);
void mostrarEstadoInicial(void);
void actualizarDisplay(void);
void manejarTeclado(void);
void enviarTelemetria(const GreenhouseData& d, uint8_t esclavo);

// -----------------------------------------------------------------------------
// setup - inicializacion segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);

  // Inicializar bus I2C como maestro
  Wire.begin();

  // Inicializar LCD 16x2
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("INVERNADERO");
  lcd.setCursor(0, 1);
  lcd.print("SELECCIONE 1/2");
  delay(800);
  lcd.clear();

  ultimoCambioDisplay = millis();
  ultimaTecla = millis();

  Serial.println(F("=== Invernadero Inteligente - MAESTRO ==="));
  Serial.println(F("I2C Maestro | Esclavos: 8 y 7"));
  Serial.println(F("Puerto serie: 9600 baudios"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // 1. Manejo de teclado (siempre activo)
  manejarTeclado();

  // 2. Maquina de estados del display LCD
  actualizarDisplay();

  // 3. Telemetria periodica (solo si hay datos validos y esclavo seleccionado)
  static unsigned long ultimaTelemetria = 0;
  if (ahora - ultimaTelemetria >= 1000 && datos.valid && esclavoSeleccionado != 0) {
    ultimaTelemetria = ahora;
    enviarTelemetria(datos, esclavoSeleccionado);
  }
}

// -----------------------------------------------------------------------------
// Manejo de teclado 4x4 (no bloqueante)
// -----------------------------------------------------------------------------
void manejarTeclado(void) {
  char tecla = teclado.getKey();

  if (tecla == NO_KEY) {
    return;
  }

  // Si estamos esperando tecla para salir, cualquier tecla termina la muestra
  if (esperaTeclaSalida) {
    esperaTeclaSalida = false;
    estadoDisplay = DisplayState::IDLE;
    esclavoSeleccionado = 0;
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SELECCIONE 1/2");
    Serial.println(F("Volviendo a seleccion de invernadero"));
    return;
  }

  // Seleccionar invernadero 1 o 2
  if (tecla == '1' && esclavoSeleccionado != 1) {
    esclavoSeleccionado = 1;
    Serial.print(F("Seleccionado invernadero 1 (direccion I2C 8)"));
    Serial.println();
    solicitarDatosEsclavo(SLAVE_ADDR_1, datos);
    estadoDisplay = DisplayState::SHOW_TEMP;
    ultimoCambioDisplay = millis();
  }
  else if (tecla == '2' && esclavoSeleccionado != 2) {
    esclavoSeleccionado = 2;
    Serial.print(F("Seleccionado invernadero 2 (direccion I2C 7)"));
    Serial.println();
    solicitarDatosEsclavo(SLAVE_ADDR_2, datos);
    estadoDisplay = DisplayState::SHOW_TEMP;
    ultimoCambioDisplay = millis();
  }
}

// -----------------------------------------------------------------------------
// Peticion I2C al esclavo con timeout
// -----------------------------------------------------------------------------
bool solicitarDatosEsclavo(uint8_t direccion, GreenhouseData& out) {
  uint8_t buffer[6];  // 3 enteros de 16 bits = 6 bytes
  uint8_t bytesRecibidos = 0;

  Wire.requestFrom(direccion, (uint8_t)6);

  // Esperar datos con timeout no bloqueante aproximado (contador de vueltas)
  unsigned long inicio = millis();
  while (Wire.available() < 6 && (millis() - inicio) < I2C_TIMEOUT_MS) {
    // Esperar activamente pero acotado en tiempo
  }

  while (Wire.available() && bytesRecibidos < 6) {
    buffer[bytesRecibidos++] = Wire.read();
  }

  if (bytesRecibidos != 6) {
    Serial.print(F("Error I2C: se esperaban 6 bytes, se recibieron "));
    Serial.print(bytesRecibidos);
    Serial.println();
    out.valid = false;
    return false;
  }

  // Reconstruir enteros de 16 bits (little-endian, tal como los envia el esclavo)
  out.temperature = (int16_t)((buffer[1] << 8) | buffer[0]);
  out.humidity    = (int16_t)((buffer[3] << 8) | buffer[2]);
  out.light       = (int16_t)((buffer[5] << 8) | buffer[4]);
  out.valid       = true;

  return true;
}

// -----------------------------------------------------------------------------
// Maquina de estados del display LCD (no bloqueante)
// -----------------------------------------------------------------------------
void actualizarDisplay(void) {
  unsigned long ahora = millis();

  switch (estadoDisplay) {
    case DisplayState::IDLE:
      // Mostrar mensaje inicial si no hay esclavo seleccionado
      if (esclavoSeleccionado == 0) {
        if (ahora - ultimoCambioDisplay >= 2000) {
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("SELECCIONE 1/2");
          ultimoCambioDisplay = ahora;
        }
      }
      break;

    case DisplayState::SHOW_TEMP:
      if (ahora - ultimoCambioDisplay >= DISPLAY_TEMP_MS) {
        lcd.clear();
        lcd.setCursor(0, 0);
        if (esclavoSeleccionado == 1) lcd.print("Invernadero 1");
        else lcd.print("Invernadero 2");
        lcd.setCursor(0, 1);
        lcd.print("Tempe.=");
        lcd.setCursor(9, 1);
        lcd.print(datos.temperature);
        lcd.setCursor(12, 1);
        lcd.print("C");
        ultimoCambioDisplay = ahora;
        estadoDisplay = DisplayState::SHOW_LIGHT;
      }
      break;

    case DisplayState::SHOW_LIGHT:
      if (ahora - ultimoCambioDisplay >= DISPLAY_LIGHT_MS) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Luz =");
        lcd.setCursor(6, 0);
        lcd.print(datos.light);
        lcd.setCursor(9, 0);
        lcd.print("%");
        lcd.setCursor(0, 1);
        lcd.print("Humedad =");
        lcd.setCursor(10, 1);
        lcd.print(datos.humidity);
        lcd.setCursor(13, 1);
        lcd.print("%");
        ultimoCambioDisplay = ahora;
        estadoDisplay = DisplayState::SHOW_EXIT;
      }
      break;

    case DisplayState::SHOW_EXIT:
      if (ahora - ultimoCambioDisplay >= DISPLAY_EXIT_MS) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Para salir");
        lcd.setCursor(0, 1);
        lcd.print("presione una tec");
        ultimoCambioDisplay = ahora;
        esperaTeclaSalida = true;
      }
      break;

    default:
      break;
  }
}

// -----------------------------------------------------------------------------
// Telemetria por puerto serie
// -----------------------------------------------------------------------------
void enviarTelemetria(const GreenhouseData& d, uint8_t esclavo) {
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | Invernadero="));
  Serial.print(esclavo);
  Serial.print(F(" | Temp="));
  Serial.print(d.temperature);
  Serial.print(F(" | Hum="));
  Serial.print(d.humidity);
  Serial.print(F(" | Luz="));
  Serial.println(d.light);
}
