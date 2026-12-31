/*
 * Seleccion Automatizada de Productos (SAP) - Firmware Arduino Uno
 * Referencia: README.md - seleccion-automatizada-productos
 *
 * Entradas:
 *   - Modulo Bluetooth HC-05/HC-06: RX=D3, TX=D4, 9600 baudios (SoftwareSerial)
 *   - Sensor ultrasonico HC-SR04: deteccion de presencia (pin no especificado en README)
 * Salidas:
 *   - 7 Servomotores (D5-D11): BASE, HOMBRO1, HOMBRO2, CODO1, CODO2, MUNECA, GRIPPER
 * Comunicacion:
 *   - Puerto serie USB a 115200 bps para telemetria y depuracion
 *   - Bluetooth a 9600 bps para comandos desde app cliente
 *
 * Comandos Bluetooth:
 *   - s1-s7 + angulo (ej: "s1120"): mover servo a angulo (0-180)
 *   - SAVE: guardar posicion actual en secuencia (max 50 pasos)
 *   - RESET: borrar secuencia y indice
 *   - RUN: ejecutar secuencia guardada
 *   - PAUSE: pausar ejecucion de secuencia
 *   - ss + valor: ajustar velocidad global de ejecucion (ej: "ss50")
 *
 * Buenas practicas embebidas / tiempo real:
 *   - Super-loop no bloqueante (millis(), sin delay())
 *   - Movimiento de servos paso a paso sin bloquear (state machine por servo)
 *   - Lectura Bluetooth no bloqueante con buffer de caracteres
 *   - Validacion de rangos de angulo (0-180) y pulsos de servo
 *   - Hombros complementarios: s3 = 180 - s2
 *   - Estado fail-safe al arranque (servos en posiciones iniciales)
 *   - Separacion de responsabilidades: parsing, control, actuacion, comunicacion
 *   - Constantes con nombres descriptivos, sin numeros magicos
 *   - Telemetria por puerto serie para depuracion y verificacion
 */

#include <Arduino.h>
#include <Servo.h>
#include <SoftwareSerial.h>

// -----------------------------------------------------------------------------
// Pin definitions
// -----------------------------------------------------------------------------
static constexpr uint8_t PIN_BT_RX = 3;   // Bluetooth RX (SoftwareSerial)
static constexpr uint8_t PIN_BT_TX = 4;   // Bluetooth TX (SoftwareSerial)

// -----------------------------------------------------------------------------
// Servo configuration
// -----------------------------------------------------------------------------
struct ServoConfig {
  uint8_t  pin;          // Pin de senal PWM
  uint16_t minPulse;     // Pulso minimo en microsegundos
  uint16_t maxPulse;     // Pulso maximo en microsegundos
  int      initialPos;   // Posicion inicial en grados
  uint8_t  speedDelay;   // Retardo entre pasos en ms (menor = mas rapido)
};

// Indices de servos
static constexpr uint8_t IDX_BASE      = 0;  // D5
static constexpr uint8_t IDX_HOMBRO1   = 1;  // D11
static constexpr uint8_t IDX_HOMBRO2   = 2;  // D6 (complementario a HOMBRO1)
static constexpr uint8_t IDX_CODO1     = 3;  // D7
static constexpr uint8_t IDX_CODO2     = 4;  // D8
static constexpr uint8_t IDX_MUNECA    = 5;  // D9
static constexpr uint8_t IDX_GRIPPER   = 6;  // D10

static constexpr uint8_t NUM_SERVOS = 7;

// Configuracion de servos segun README
static constexpr ServoConfig SERVO_CFG[NUM_SERVOS] = {
  {5,  510, 1200,  90, 15},  // BASE
  {11, 650, 1400, 100, 25},  // HOMBRO1
  {6,  650, 1400,  80, 25},  // HOMBRO2 (complementario)
  {7,  650, 1400, 115, 20},  // CODO1
  {8,  650, 1400,  60, 20},  // CODO2
  {9,  800, 1290,  90, 15},  // MUNECA
  {10, 700, 1290,  60, 15}   // GRIPPER
};

// -----------------------------------------------------------------------------
// Sequence storage
// -----------------------------------------------------------------------------
static constexpr uint8_t MAX_SEQUENCE = 50;
static constexpr uint8_t SEQ_SERVOS_SAVED = 6;  // s1, s2, s4, s5, s6, s7 (s3 es complementario)

// -----------------------------------------------------------------------------
// Timing
// -----------------------------------------------------------------------------
static constexpr unsigned long BT_READ_TIMEOUT_MS = 100;  // Timeout lectura Bluetooth
static constexpr unsigned long TELEMETRY_INTERVAL_MS = 200; // Intervalo telemetria serie

// -----------------------------------------------------------------------------
// Global objects
// -----------------------------------------------------------------------------
SoftwareSerial btSerial(PIN_BT_RX, PIN_BT_TX);  // RX, TX
Servo servos[NUM_SERVOS];

// -----------------------------------------------------------------------------
// Global state
// -----------------------------------------------------------------------------
int currentPos[NUM_SERVOS];   // Posicion actual de cada servo
int targetPos[NUM_SERVOS];    // Posicion objetivo de cada servo
unsigned long lastStepTime[NUM_SERVOS]; // Ultimo tiempo de paso por servo

// Secuencias guardadas (matrices como en el codigo original)
int seqS1[MAX_SEQUENCE];
int seqS2[MAX_SEQUENCE];
int seqS4[MAX_SEQUENCE];
int seqS5[MAX_SEQUENCE];
int seqS6[MAX_SEQUENCE];
int seqS7[MAX_SEQUENCE];
uint8_t seqIndex = 0;

// Estado de ejecucion de secuencia
enum class ExecState : uint8_t {
  IDLE,
  RUNNING,
  PAUSED
};
ExecState execState = ExecState::IDLE;
uint8_t execStep = 0;
uint8_t execVel = 25;  // Velocidad global para RUN
unsigned long lastExecStepTime = 0;

// Buffer de recepcion Bluetooth
char btBuffer[64];
uint8_t btLen = 0;
unsigned long btLastCharTime = 0;

// Telemetria
unsigned long lastTelemetryTime = 0;

// -----------------------------------------------------------------------------
// Prototypes
// -----------------------------------------------------------------------------
void initServos(void);
void setTargetServo(uint8_t idx, int angle);
void updateServos(void);
void processBluetooth(void);
void executeCommand(const char* cmd);
void saveCurrentSequence(void);
void resetSequence(void);
void startSequence(void);
void pauseSequence(void);
void runSequenceStep(void);
void setGlobalSpeed(uint8_t speed);
void sendTelemetry(void);
void sendStatus(const char* msg);

// -----------------------------------------------------------------------------
// setup - inicializacion segura y fail-safe
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  btSerial.begin(9600);
  btSerial.setTimeout(10);

  // Inicializar servos con configuracion de pulso personalizada
  initServos();

  // Estado inicial de objetivos = posiciones actuales
  for (uint8_t i = 0; i < NUM_SERVOS; i++) {
    targetPos[i] = currentPos[i];
    lastStepTime[i] = 0;
  }

  // Inicializar secuencias
  resetSequence();

  btLen = 0;
  btBuffer[0] = '\0';
  btLastCharTime = millis();

  lastTelemetryTime = millis();

  Serial.println(F("=== Seleccion Automatizada de Productos (SAP) ==="));
  Serial.println(F("Bluetooth: 9600 bps | Serie: 115200 bps"));
  Serial.println(F("Comandos: s1-s7+angulo, SAVE, RESET, RUN, PAUSE, ss+vel"));
  Serial.println(F("Estado: IDLE | Listo para recibir comandos"));
}

// -----------------------------------------------------------------------------
// loop - super-loop no bloqueante
// -----------------------------------------------------------------------------
void loop() {
  unsigned long ahora = millis();

  // 1. Lectura Bluetooth no bloqueante
  processBluetooth();

  // 2. Actualizar posiciones de servos (movimiento paso a paso sin bloqueo)
  updateServos();

  // 3. Ejecutar paso de secuencia si corresponde
  if (execState == ExecState::RUNNING) {
    if (ahora - lastExecStepTime >= execVel) {
      lastExecStepTime = ahora;
      runSequenceStep();
    }
  }

  // 4. Telemetria periodica
  if (ahora - lastTelemetryTime >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryTime = ahora;
    sendTelemetry();
  }
}

// -----------------------------------------------------------------------------
// Inicializacion de servos
// -----------------------------------------------------------------------------
void initServos(void) {
  for (uint8_t i = 0; i < NUM_SERVOS; i++) {
    servos[i].attach(SERVO_CFG[i].pin, SERVO_CFG[i].minPulse, SERVO_CFG[i].maxPulse);
    currentPos[i] = SERVO_CFG[i].initialPos;
    servos[i].write(currentPos[i]);
  }

  // Hombros complementarios: HOMBRO2 = 180 - HOMBRO1
  // Ya estan en posiciones iniciales complementarias (100 y 80)
}

// -----------------------------------------------------------------------------
// Establecer posicion objetivo para un servo (con validacion de rango)
// -----------------------------------------------------------------------------
void setTargetServo(uint8_t idx, int angle) {
  if (angle < 0) angle = 0;
  if (angle > 180) angle = 180;
  targetPos[idx] = angle;
}

// -----------------------------------------------------------------------------
// Actualizar servos hacia sus objetivos (paso a paso, no bloqueante)
// -----------------------------------------------------------------------------
void updateServos(void) {
  unsigned long ahora = millis();

  for (uint8_t i = 0; i < NUM_SERVOS; i++) {
    if (currentPos[i] == targetPos[i]) {
      continue;  // Ya en posicion objetivo
    }

    // Verificar si ha pasado el tiempo de retardo para este servo
    if (ahora - lastStepTime[i] < SERVO_CFG[i].speedDelay) {
      continue;
    }

    // Mover un grado hacia el objetivo
    if (currentPos[i] < targetPos[i]) {
      currentPos[i]++;
    } else {
      currentPos[i]--;
    }

    servos[i].write(currentPos[i]);
    lastStepTime[i] = ahora;

    // Hombros complementarios: si se movio HOMBRO1 (idx 1), actualizar HOMBRO2 (idx 2)
    if (i == IDX_HOMBRO1) {
      int compTarget = 180 - currentPos[i];
      if (compTarget < 0) compTarget = 0;
      if (compTarget > 180) compTarget = 180;
      if (currentPos[IDX_HOMBRO2] != compTarget) {
        if (ahora - lastStepTime[IDX_HOMBRO2] >= SERVO_CFG[IDX_HOMBRO2].speedDelay) {
          if (currentPos[IDX_HOMBRO2] < compTarget) {
            currentPos[IDX_HOMBRO2]++;
          } else {
            currentPos[IDX_HOMBRO2]--;
          }
          servos[IDX_HOMBRO2].write(currentPos[IDX_HOMBRO2]);
          lastStepTime[IDX_HOMBRO2] = ahora;
        }
      }
      targetPos[IDX_HOMBRO2] = compTarget;
    }
  }
}

// -----------------------------------------------------------------------------
// Procesar recepcion Bluetooth (no bloqueante)
// -----------------------------------------------------------------------------
void processBluetooth(void) {
  while (btSerial.available()) {
    char c = btSerial.read();
    btLastCharTime = millis();

    if (c == '\n' || c == '\r') {
      // Fin de comando
      if (btLen > 0) {
        btBuffer[btLen] = '\0';
        executeCommand(btBuffer);
        btLen = 0;
        btBuffer[0] = '\0';
      }
    } else if (btLen < sizeof(btBuffer) - 1) {
      btBuffer[btLen++] = c;
      btBuffer[btLen] = '\0';
    } else {
      // Buffer lleno, resetear
      btLen = 0;
      btBuffer[0] = '\0';
      Serial.println(F("Error: buffer Bluetooth lleno"));
    }
  }

  // Timeout de comando incompleto
  if (btLen > 0 && (millis() - btLastCharTime > BT_READ_TIMEOUT_MS)) {
    btBuffer[btLen] = '\0';
    executeCommand(btBuffer);
    btLen = 0;
    btBuffer[0] = '\0';
  }
}

// -----------------------------------------------------------------------------
// Ejecutar comando recibido por Bluetooth
// -----------------------------------------------------------------------------
void executeCommand(const char* cmd) {
  // Comandos de longitud fija
  if (strcmp(cmd, "SAVE") == 0) {
    saveCurrentSequence();
    sendStatus(F("SAVE: secuencia guardada"));
    return;
  }
  if (strcmp(cmd, "RESET") == 0) {
    resetSequence();
    sendStatus(F("RESET: secuencia borrada"));
    return;
  }
  if (strcmp(cmd, "RUN") == 0) {
    startSequence();
    return;
  }
  if (strcmp(cmd, "PAUSE") == 0) {
    pauseSequence();
    return;
  }

  // Comando ss + velocidad (ej: "ss50")
  if (cmd[0] == 's' && cmd[1] == 's') {
    int vel = atoi(cmd + 2);
    if (vel >= 1 && vel <= 200) {
      setGlobalSpeed(static_cast<uint8_t>(vel));
      char msg[32];
      snprintf(msg, sizeof(msg), "ss: velocidad global = %d", vel);
      sendStatus(F(msg));
    } else {
      Serial.println(F("Error: velocidad fuera de rango (1-200)"));
    }
    return;
  }

  // Comando s1-s7 + angulo (ej: "s1120")
  if (cmd[0] == 's' && cmd[1] >= '1' && cmd[1] <= '7') {
    uint8_t servoIdx = cmd[1] - '1';  // '1' -> 0, '2' -> 1, etc.
    int angle = atoi(cmd + 2);

    if (servoIdx < NUM_SERVOS) {
      // Ejecutar parada de secuencia si estaba corriendo
      if (execState == ExecState::RUNNING) {
        execState = ExecState::IDLE;
        execStep = 0;
      }

      setTargetServo(servoIdx, angle);

      // Hombro complementario: si se mueve HOMBRO1 (idx 1), HOMBRO2 (idx 2) se ajusta
      if (servoIdx == IDX_HOMBRO1) {
        int compAngle = 180 - angle;
        if (compAngle < 0) compAngle = 0;
        if (compAngle > 180) compAngle = 180;
        targetPos[IDX_HOMBRO2] = compAngle;
      }

      char msg[48];
      snprintf(msg, sizeof(msg), "s%d: servo %d -> %d°", servoIdx + 1, servoIdx + 1, angle);
      sendStatus(F(msg));
    } else {
      Serial.println(F("Error: indice de servo invalido"));
    }
    return;
  }

  // Comando no reconocido
  Serial.print(F("Error: comando desconocido: "));
  Serial.println(cmd);
}

// -----------------------------------------------------------------------------
// Guardar posicion actual en secuencia
// -----------------------------------------------------------------------------
void saveCurrentSequence(void) {
  if (seqIndex >= MAX_SEQUENCE) {
    Serial.println(F("Error: secuencia llena (maximo 50 pasos)"));
    return;
  }

  seqS1[seqIndex] = currentPos[IDX_BASE];
  seqS2[seqIndex] = currentPos[IDX_HOMBRO1];
  seqS4[seqIndex] = currentPos[IDX_CODO1];
  seqS5[seqIndex] = currentPos[IDX_CODO2];
  seqS6[seqIndex] = currentPos[IDX_MUNECA];
  seqS7[seqIndex] = currentPos[IDX_GRIPPER];
  seqIndex++;

  char msg[32];
  snprintf(msg, sizeof(msg), "Paso %d guardado", seqIndex);
  sendStatus(F(msg));
}

// -----------------------------------------------------------------------------
// Resetear secuencia
// -----------------------------------------------------------------------------
void resetSequence(void) {
  seqIndex = 0;
  execState = ExecState::IDLE;
  execStep = 0;
}

// -----------------------------------------------------------------------------
// Iniciar ejecucion de secuencia
// -----------------------------------------------------------------------------
void startSequence(void) {
  if (seqIndex == 0) {
    Serial.println(F("Error: secuencia vacia, use SAVE primero"));
    return;
  }
  execState = ExecState::RUNNING;
  execStep = 0;
  lastExecStepTime = millis();
  sendStatus(F("RUN: ejecutando secuencia"));
}

// -----------------------------------------------------------------------------
// Pausar ejecucion de secuencia
// -----------------------------------------------------------------------------
void pauseSequence(void) {
  if (execState == ExecState::RUNNING) {
    execState = ExecState::PAUSED;
    sendStatus(F("PAUSE: secuencia pausada"));
  } else if (execState == ExecState::PAUSED) {
    execState = ExecState::RUNNING;
    lastExecStepTime = millis();
    sendStatus(F("RUN: reanudando secuencia"));
  }
}

// -----------------------------------------------------------------------------
// Ejecutar un paso de la secuencia guardada
// -----------------------------------------------------------------------------
void runSequenceStep(void) {
  if (execStep >= seqIndex) {
    // Secuencia terminada
    execState = ExecState::IDLE;
    execStep = 0;
    sendStatus(F("RUN: secuencia finalizada"));
    return;
  }

  // Establecer objetivos para todos los servos guardados
  setTargetServo(IDX_BASE,      seqS1[execStep]);
  setTargetServo(IDX_HOMBRO1,   seqS2[execStep]);
  // HOMBRO2 se actualiza automaticamente como complemento en updateServos()
  setTargetServo(IDX_CODO1,     seqS4[execStep]);
  setTargetServo(IDX_CODO2,     seqS5[execStep]);
  setTargetServo(IDX_MUNECA,    seqS6[execStep]);
  setTargetServo(IDX_GRIPPER,   seqS7[execStep]);

  execStep++;
}

// -----------------------------------------------------------------------------
// Ajustar velocidad global de ejecucion
// -----------------------------------------------------------------------------
void setGlobalSpeed(uint8_t speed) {
  execVel = speed;
}

// -----------------------------------------------------------------------------
// Enviar telemetria por puerto serie
// -----------------------------------------------------------------------------
void sendTelemetry(void) {
  Serial.print(F("t="));
  Serial.print(millis());
  Serial.print(F("ms | Estado="));
  Serial.print(execState == ExecState::RUNNING ? F("RUN") :
               execState == ExecState::PAUSED ? F("PAUSE") : F("IDLE"));
  Serial.print(F(" | Paso="));
  Serial.print(execStep);
  Serial.print(F(" | Index="));
  Serial.print(seqIndex);
  Serial.print(F(" | S1="));
  Serial.print(currentPos[IDX_BASE]);
  Serial.print(F(" S2="));
  Serial.print(currentPos[IDX_HOMBRO1]);
  Serial.print(F(" S3="));
  Serial.print(currentPos[IDX_HOMBRO2]);
  Serial.print(F(" S4="));
  Serial.print(currentPos[IDX_CODO1]);
  Serial.print(F(" S5="));
  Serial.print(currentPos[IDX_CODO2]);
  Serial.print(F(" S6="));
  Serial.print(currentPos[IDX_MUNECA]);
  Serial.print(F(" S7="));
  Serial.println(currentPos[IDX_GRIPPER]);
}

// -----------------------------------------------------------------------------
// Enviar mensaje de estado por serie
// -----------------------------------------------------------------------------
void sendStatus(const char* msg) {
  Serial.print(F("[SAP] "));
  Serial.println(msg);
}
