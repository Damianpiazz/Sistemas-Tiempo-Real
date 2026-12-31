#include <Arduino.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_TEMP   = A0;   // TMP temperature sensor (simulated)
static constexpr uint8_t PIN_HUM    = A1;   // Humidity potentiometer (simulated)
static constexpr uint8_t PIN_GAS    = A2;   // MQ2 gas sensor (simulated)
static constexpr uint8_t PIN_BUZZER = 7;    // Piezo buzzer
static constexpr uint8_t PIN_VALVE  = 8;    // Thermostatic valve / relay (digital)

// -----------------------------------------------------------------------------
// Control thresholds
// -----------------------------------------------------------------------------
static constexpr float TEMP_MIN_C   = 32.0f;  // Valve opens at/below this temp
static constexpr float TEMP_MAX_C   = 35.0f;  // Valve closes at/above this temp
static constexpr int    HUM_MIN_PCT = 75;     // Humidity alarm low
static constexpr int    HUM_MAX_PCT = 90;     // Humidity alarm high
static constexpr int    GAS_MAX_PCT = 20;     // Gas alarm threshold (scale 0-100)

// ADC mapping ranges for simulated sensors (Tinkercad)
static constexpr int GAS_ADC_MIN = 300;
static constexpr int GAS_ADC_MAX = 750;

// Timing
static constexpr unsigned long CYCLE_MS = 1000;  // 1-second control cycle

// Buzzer tones (Hz) and pulse duration (ms)
static constexpr unsigned int TONE_TEMP_HZ = 700;
static constexpr unsigned int TONE_HUM_HZ  = 350;
static constexpr unsigned int TONE_GAS_HZ  = 500;
static constexpr unsigned int TONE_MS      = 100;

// -----------------------------------------------------------------------------
// Data structures
// -----------------------------------------------------------------------------
struct SensorReading {
  float temperature_c;  // Degrees Celsius
  int   humidity_pct;   // Relative humidity percent
  int   gas_pct;        // Gas concentration percent (0-100)
  bool  valid;          // True when at least one sensor reads non-zero
};

struct ControlState {
  bool valve_open;      // Thermostatic valve state
  bool gas_alarm;       // Gas above threshold
  bool temp_alarm;      // Temperature outside [32, 35] C
  bool hum_alarm;       // Humidity outside [75, 90] %
  unsigned int active_tone_hz; // 0 = silent
};

// -----------------------------------------------------------------------------
// Global state
// -----------------------------------------------------------------------------
SensorReading latest_reading{0.0f, 0, 0, false};
ControlState  control{false, false, false, false, 0};

unsigned long last_cycle_ms = 0;

// -----------------------------------------------------------------------------
// Function prototypes
// -----------------------------------------------------------------------------
SensorReading read_sensors(void);
void evaluate_control(const SensorReading& r, ControlState& c);
void apply_outputs(const ControlState& c);
void select_buzzer_tone(const ControlState& c);
#ifdef ENABLE_MQTT
void publish_mqtt(const SensorReading& r, const ControlState& c);
void reconnect_network(void);
#endif

// -----------------------------------------------------------------------------
// Setup - fail-safe initialization
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(9600);
  while (!Serial) {
    ; // wait for serial port to connect (native USB boards)
  }

  // Pin initialization
  pinMode(PIN_TEMP, INPUT);
  pinMode(PIN_HUM,  INPUT);
  pinMode(PIN_GAS,  INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_VALVE,  OUTPUT);

  // Fail-safe defaults: valve closed, buzzer silent
  digitalWrite(PIN_VALVE,  LOW);
  digitalWrite(PIN_BUZZER, LOW);

  control.valve_open      = false;
  control.active_tone_hz  = 0;

#ifdef ENABLE_MQTT
  // reconnect_network(); // Initialize WiFi + MQTT when credentials are provided
#endif

  last_cycle_ms = millis();

  Serial.println(F("=== Fermentacion Ideal System Started ==="));
  Serial.println(F("Cycle: 1000 ms | Fail-safe: valve closed, buzzer silent"));
}

// -----------------------------------------------------------------------------
// Main loop - non-blocking cooperative scheduler
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();

  // Fixed 1-second control cycle
  if (now - last_cycle_ms >= CYCLE_MS) {
    last_cycle_ms = now;

    // 1. Sensing
    SensorReading r = read_sensors();
    latest_reading = r;

    // 2. Control evaluation
    evaluate_control(r, control);

    // 3. Actuation
    apply_outputs(control);

    // 4. Telemetry (serial always; MQTT optional)
    Serial.print(F("T="));
    Serial.print(r.temperature_c, 1);
    Serial.print(F("C | H="));
    Serial.print(r.humidity_pct);
    Serial.print(F("% | G="));
    Serial.print(r.gas_pct);
    Serial.print(F("% | Valve="));
    Serial.print(control.valve_open ? F("OPEN") : F("CLOSED"));
    Serial.print(F(" | Tone="));
    Serial.println(control.active_tone_hz);

#ifdef ENABLE_MQTT
    publish_mqtt(r, control);
#endif
  }

  // Background tasks between control cycles (network keep-alive, etc.)
#ifdef ENABLE_MQTT
  reconnect_network();
#endif
}

// -----------------------------------------------------------------------------
// Sensing with validation
// -----------------------------------------------------------------------------
SensorReading read_sensors(void) {
  SensorReading r{0.0f, 0, 0, false};

  // Temperature: TMP sensor on A0
  // voltage = (ADC / 1023) * 5000 mV; tempC = (voltage - 500) * 0.1
  int rawTemp = analogRead(PIN_TEMP);
  float voltage = (rawTemp / 1023.0f) * 5000.0f;
  r.temperature_c = (voltage - 500.0f) * 0.1f;

  // Humidity: potentiometer on A1 mapped 0-1023 -> 0-100 %
  int rawHum = analogRead(PIN_HUM);
  r.humidity_pct = map(rawHum, 0, 1023, 0, 100);
  if (r.humidity_pct < 0)  r.humidity_pct = 0;
  if (r.humidity_pct > 100) r.humidity_pct = 100;

  // Gas: MQ2 on A2 mapped 300-750 -> 0-100
  int rawGas = analogRead(PIN_GAS);
  r.gas_pct = map(rawGas, GAS_ADC_MIN, GAS_ADC_MAX, 0, 100);
  if (r.gas_pct < 0)  r.gas_pct = 0;
  if (r.gas_pct > 100) r.gas_pct = 100;

  // Sanity check: all zeros likely means disconnected sensor
  if (rawTemp == 0 && rawHum == 0 && rawGas == 0) {
    r.valid = false;
  } else {
    r.valid = true;
  }

  return r;
}

// -----------------------------------------------------------------------------
// Control logic with hysteresis and priority arbitration
// -----------------------------------------------------------------------------
void evaluate_control(const SensorReading& r, ControlState& c) {
  if (!r.valid) {
    // Fail-safe: close valve, silence buzzer on invalid sensor
    c.valve_open   = false;
    c.gas_alarm    = false;
    c.temp_alarm   = false;
    c.hum_alarm    = false;
    c.active_tone_hz = 0;
    return;
  }

  // Temperature valve control with deadband (hysteresis) at exact thresholds
  // Open valve at/below 32 C, close at/above 35 C
  if (r.temperature_c <= TEMP_MIN_C) {
    c.valve_open = true;
    c.temp_alarm = true;
  } else if (r.temperature_c >= TEMP_MAX_C) {
    c.valve_open = false;
    c.temp_alarm = true;
  }
  // Between 32 and 35 C: maintain previous valve state (hysteresis band)

  // Humidity alarm (informational; does not drive valve in this prototype)
  c.hum_alarm = (r.humidity_pct < HUM_MIN_PCT) || (r.humidity_pct > HUM_MAX_PCT);

  // Gas alarm (safety critical)
  c.gas_alarm = (r.gas_pct > GAS_MAX_PCT);

  // Priority arbitration for buzzer: gas > temperature > humidity
  if (c.gas_alarm) {
    c.active_tone_hz = TONE_GAS_HZ;
  } else if (c.temp_alarm) {
    c.active_tone_hz = TONE_TEMP_HZ;
  } else if (c.hum_alarm) {
    c.active_tone_hz = TONE_HUM_HZ;
  } else {
    c.active_tone_hz = 0;
  }
}

// -----------------------------------------------------------------------------
// Actuation
// -----------------------------------------------------------------------------
void apply_outputs(const ControlState& c) {
  // Valve: digital output representing thermostatic valve
  digitalWrite(PIN_VALVE, c.valve_open ? HIGH : LOW);

  // Buzzer: tone() is non-blocking in Arduino; select only the highest-priority tone
  if (c.active_tone_hz > 0) {
    tone(PIN_BUZZER, c.active_tone_hz, TONE_MS);
  } else {
    noTone(PIN_BUZZER);
  }
}

#ifdef ENABLE_MQTT
// -----------------------------------------------------------------------------
// Optional MQTT / WiFi integration stubs
// -----------------------------------------------------------------------------
void reconnect_network(void) {
  // Implement WiFi.reconnect() + MQTT client.loop() here.
  // Requires: SSID, password, broker address, port 1880.
}

void publish_mqtt(const SensorReading& r, const ControlState& c) {
  // Construct JSON payload and publish to Raspberry Pi / Ubidots:
  // {"temperature":24.5,"humidity":80,"gas":15,"valve":true,"boiler":false}
}
#endif
