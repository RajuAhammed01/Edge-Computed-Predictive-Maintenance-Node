/*
 * ==============================================================================
 * Project: Edge-Computed Predictive Maintenance Node (Edge-PMN)
 * Platform: ESP32 DevKit V1
 * Description: Low-cost edge IoT node providing continuous temperature and
 *              vibration monitoring, statistical anomaly detection, and
 *              appliance-tailored protection modes:
 *              1) TV (Sensitive Electronics): Automatic Shutdown Mode
 *              2) Refrigerator (Compressor/Cooling): Early Warning Mode (Non-Trip)
 *              3) Motor (Machinery): Machine Health Index & Predictive Alarm
 * Author: Research & Development Team
 * Budget Constraint: Under BDT 5,000 (Actual Prototype: ~3,000 - 3,500 BDT)
 * ==============================================================================
 */

#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// --------------------------- Pin Definitions ---------------------------------
#define ONE_WIRE_BUS   15   // DS18B20 1-Wire Data line
#define BUZZER_PIN     25   // Piezo Buzzer pin
#define RELAY_PIN      26   // 5V Relay module control pin (Active HIGH to open NC)
#define BUTTON_PIN     27   // Mode toggle pushbutton (with INPUT_PULLUP)

// --------------------------- Display Config ----------------------------------
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define OLED_I2C_ADDR  0x3C

// --------------------------- Appliance Profiles ------------------------------
enum ApplianceMode {
  MODE_TV = 0,        // Consumer electronics: Automatic safety cutoff
  MODE_FRIDGE = 1,    // Compressor appliance: Early warning only (prevent food spoil)
  MODE_MOTOR = 2      // Machinery: Edge Health Index & Predictive wear alarm
};

const char* MODE_NAMES[]   = { "TV (AUTO-CUT)", "FRIDGE (ALERT)", "MOTOR (HEALTH)" };
const char* SHORT_NAMES[]  = { "TV", "FRIDGE", "MOTOR" };

// --------------------------- Operational Thresholds --------------------------
// Profile 1: TV (Electronics)
#define TV_WARN_TEMP          45.0f   // Warning threshold in °C
#define TV_CRIT_TEMP          52.0f   // Critical threshold in °C
#define TV_VIB_LIMIT          2.20f   // Vibration threshold in m/s^2
#define TV_SHUTDOWN_DELAY_MS  8000    // Sustained abnormal duration before trip (8s)

// Profile 2: Refrigerator (Compressor / Cold-chain)
#define FRIDGE_WARN_TEMP      48.0f   // High condenser/compressor warning
#define FRIDGE_CRIT_TEMP      55.0f   // Overheating warning
#define FRIDGE_VIB_LIMIT      3.00f   // Abnormal compressor rattle / unbalance

// Profile 3: Industrial Motor (Machinery Predictive Maintenance)
#define MOTOR_NOMINAL_TEMP    35.0f   // Normal baseline temperature
#define MOTOR_MAX_TEMP        60.0f   // High bearing friction / overload temp
#define MOTOR_NOMINAL_VIB     1.00f   // Normal running vibration
#define MOTOR_CRITICAL_VIB    5.00f   // Severe bearing fault / mechanical looseness

// --------------------------- Sensor & Peripherals ----------------------------
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);
Adafruit_MPU6050 mpu;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --------------------------- Global State Variables --------------------------
ApplianceMode currentMode = MODE_TV;

// Debouncing for mode button
bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_DELAY_MS = 50;

// Tripping & Timers
unsigned long criticalConditionStart = 0;
bool loadTripped = false;

// MPU6050 Baseline offsets
float baselineAx = 0.0f;
float baselineAy = 0.0f;
float baselineAz = 0.0f;

// Running measurements
float currentTemp = 0.0f;
bool tempSensorFault = false;
float instantVibration = 0.0f;
float smoothedVibration = 0.0f;

// Predictive Maintenance Metrics (Motor)
int motorHealthScore = 100; // 0% (Failure) to 100% (Optimal)
enum MachineHealthCondition {
  HEALTH_OPTIMAL,    // 80 - 100%
  HEALTH_ATTENTION,  // 60 - 79% (Minor wear)
  HEALTH_PREDICTIVE, // 35 - 59% (Predictive alarm: schedule repair before failure)
  HEALTH_CRITICAL    // 0 - 34% (Imminent breakdown)
};
MachineHealthCondition machineCondition = HEALTH_OPTIMAL;

// Non-blocking timer intervals
unsigned long lastSensorReadTime = 0;
const unsigned long SENSOR_INTERVAL_MS = 200;

unsigned long lastDisplayUpdateTime = 0;
const unsigned long DISPLAY_INTERVAL_MS = 250;

unsigned long lastSerialPrintTime = 0;
const unsigned long SERIAL_INTERVAL_MS = 600;

// Alarm buzzer states
enum AlarmSeverity {
  ALARM_NONE,
  ALARM_WARNING,
  ALARM_PREDICTIVE_ALARM,
  ALARM_SHUTDOWN_CRITICAL
};
AlarmSeverity currentAlarm = ALARM_NONE;
unsigned long lastBuzzerToggleTime = 0;
bool buzzerState = false;

// ==============================================================================
// Sensor Calibration
// ==============================================================================
void calibrateSensors() {
  const int SAMPLES = 30;
  float sumX = 0, sumY = 0, sumZ = 0;

  Serial.println("[CALIB] Calibrating MPU6050 accelerometer baseline...");
  Serial.println("[CALIB] Keep sensor mounted stationary on equipment.");

  for (int i = 0; i < SAMPLES; i++) {
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);
    sumX += a.acceleration.x;
    sumY += a.acceleration.y;
    sumZ += a.acceleration.z;
    delay(30);
  }

  baselineAx = sumX / SAMPLES;
  baselineAy = sumY / SAMPLES;
  baselineAz = sumZ / SAMPLES;

  Serial.printf("[CALIB] Done. Baselines -> X: %.2f, Y: %.2f, Z: %.2f m/s^2\n",
                baselineAx, baselineAy, baselineAz);
}

// ==============================================================================
// Mode Switching & Debouncing
// ==============================================================================
void handleButton() {
  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonReading) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY_MS) {
    if (reading != stableButtonState) {
      stableButtonState = reading;

      // On button press (Falling edge)
      if (stableButtonState == LOW) {
        // Cycle mode: TV -> FRIDGE -> MOTOR -> TV
        currentMode = (ApplianceMode)((currentMode + 1) % 3);

        // Reset trip state & safety timers on mode change
        loadTripped = false;
        criticalConditionStart = 0;
        digitalWrite(RELAY_PIN, LOW); // Re-energize load (Relay NC connected)

        Serial.println("=================================================");
        Serial.printf("[MODE SWITCH] Activated Profile: %s\n", MODE_NAMES[currentMode]);
        Serial.println("=================================================");

        // Brief buzzer confirmation chirp
        tone(BUZZER_PIN, 2400, 80);

        // Flash mode switch on OLED
        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(10, 16);
        display.println("SWITCHING PROFILE:");
        display.setCursor(10, 32);
        display.setTextSize(2);
        display.println(SHORT_NAMES[currentMode]);
        display.setTextSize(1);
        display.setCursor(10, 52);
        display.println(MODE_NAMES[currentMode]);
        display.display();
        delay(400); // Short visual hold for user feedback
      }
    }
  }

  lastButtonReading = reading;
}

// ==============================================================================
// Edge Computing & Analytics Engine
// ==============================================================================
void processEdgeAnalytics() {
  // 1. Read DS18B20 temperature
  tempSensor.requestTemperatures();
  float rawTemp = tempSensor.getTempCByIndex(0);

  if (rawTemp == DEVICE_DISCONNECTED_C || rawTemp < -50.0f || rawTemp > 125.0f) {
    tempSensorFault = true;
  } else {
    tempSensorFault = false;
    currentTemp = rawTemp;
  }

  // 2. Read MPU6050 Acceleration and compute deviation magnitude
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  float dx = a.acceleration.x - baselineAx;
  float dy = a.acceleration.y - baselineAy;
  float dz = a.acceleration.z - baselineAz;

  instantVibration = sqrt(dx * dx + dy * dy + dz * dz);

  // Exponential Moving Average (EMA) to suppress high-frequency transient spikes
  smoothedVibration = (0.75f * smoothedVibration) + (0.25f * instantVibration);

  unsigned long now = millis();

  // ==========================================================================
  // PROFILE-SPECIFIC DECISION LOGIC
  // ==========================================================================
  switch (currentMode) {

    // ------------------------------------------------------------------------
    // CASE 1: TV (Sensitive Electronics / Automatic Shutdown)
    // ------------------------------------------------------------------------
    case MODE_TV: {
      bool isCritTemp = (!tempSensorFault && currentTemp >= TV_CRIT_TEMP);
      bool isCritVib  = (smoothedVibration >= (TV_VIB_LIMIT * 1.5f));
      bool isCritical = isCritTemp || isCritVib || tempSensorFault;
      bool isWarning  = (!tempSensorFault && currentTemp >= TV_WARN_TEMP) ||
                        (smoothedVibration >= TV_VIB_LIMIT);

      if (loadTripped) {
        currentAlarm = ALARM_SHUTDOWN_CRITICAL;
        digitalWrite(RELAY_PIN, HIGH); // Load disconnected
      } else if (isCritical) {
        // Sustained critical condition timer
        if (criticalConditionStart == 0) {
          criticalConditionStart = now;
        }

        if (now - criticalConditionStart >= TV_SHUTDOWN_DELAY_MS) {
          // Trip relay!
          loadTripped = true;
          digitalWrite(RELAY_PIN, HIGH);
          currentAlarm = ALARM_SHUTDOWN_CRITICAL;
          Serial.println("[SAFETY TRIP] TV power disconnected automatically!");
        } else {
          currentAlarm = ALARM_WARNING;
        }
      } else {
        criticalConditionStart = 0;
        if (isWarning) {
          currentAlarm = ALARM_WARNING;
        } else {
          currentAlarm = ALARM_NONE;
        }
      }
      break;
    }

    // ------------------------------------------------------------------------
    // CASE 2: REFRIGERATOR (Compressor / Early Warning Non-Trip Mode)
    // ------------------------------------------------------------------------
    case MODE_FRIDGE: {
      // Refrigerator must NEVER disconnect power automatically to prevent food spoilage
      loadTripped = false;
      criticalConditionStart = 0;
      digitalWrite(RELAY_PIN, LOW); // Always keep load connected!

      bool isHighTemp = (!tempSensorFault && currentTemp >= FRIDGE_WARN_TEMP);
      bool isHighVib  = (smoothedVibration >= FRIDGE_VIB_LIMIT);

      if (isHighTemp || isHighVib || tempSensorFault) {
        currentAlarm = ALARM_WARNING;
      } else {
        currentAlarm = ALARM_NONE;
      }
      break;
    }

    // ------------------------------------------------------------------------
    // CASE 3: INDUSTRIAL MOTOR (Machine Health Index & Predictive Alarm)
    // ------------------------------------------------------------------------
    case MODE_MOTOR: {
      // Motor Health Index calculation (0% to 100%)
      // Vibration penalty: accounts for 60% of mechanical health
      float vibExcess = smoothedVibration - MOTOR_NOMINAL_VIB;
      float vibPenalty = 0.0f;
      if (vibExcess > 0.0f) {
        vibPenalty = (vibExcess / (MOTOR_CRITICAL_VIB - MOTOR_NOMINAL_VIB)) * 60.0f;
        if (vibPenalty > 60.0f) vibPenalty = 60.0f;
      }

      // Thermal penalty: accounts for 40% of mechanical health
      float tempExcess = currentTemp - MOTOR_NOMINAL_TEMP;
      float tempPenalty = 0.0f;
      if (!tempSensorFault && tempExcess > 0.0f) {
        tempPenalty = (tempExcess / (MOTOR_MAX_TEMP - MOTOR_NOMINAL_TEMP)) * 40.0f;
        if (tempPenalty > 40.0f) tempPenalty = 40.0f;
      }

      int rawScore = 100 - (int)(vibPenalty + tempPenalty);
      if (rawScore < 0) rawScore = 0;
      if (rawScore > 100) rawScore = 100;
      motorHealthScore = rawScore;

      // Classify mechanical condition
      if (motorHealthScore >= 80) {
        machineCondition = HEALTH_OPTIMAL;
        currentAlarm = ALARM_NONE;
        loadTripped = false;
        digitalWrite(RELAY_PIN, LOW);
      } else if (motorHealthScore >= 60) {
        machineCondition = HEALTH_ATTENTION;
        currentAlarm = ALARM_WARNING;
        loadTripped = false;
        digitalWrite(RELAY_PIN, LOW);
      } else if (motorHealthScore >= 35) {
        // PREDICTIVE ALARM: Bearing / shaft wear detected. Alert maintenance before breakdown!
        machineCondition = HEALTH_PREDICTIVE;
        currentAlarm = ALARM_PREDICTIVE_ALARM;
        loadTripped = false;
        digitalWrite(RELAY_PIN, LOW);
      } else {
        // Severe mechanical failure hazard
        machineCondition = HEALTH_CRITICAL;
        currentAlarm = ALARM_SHUTDOWN_CRITICAL;
        loadTripped = true;
        digitalWrite(RELAY_PIN, HIGH); // Emergency stop to prevent motor seizure
      }
      break;
    }
  }
}

// ==============================================================================
// Non-Blocking Auditory Alarm Manager
// ==============================================================================
void handleAuditoryAlerts() {
  unsigned long now = millis();

  switch (currentAlarm) {
    case ALARM_NONE:
      noTone(BUZZER_PIN);
      buzzerState = false;
      break;

    case ALARM_WARNING:
      // Intermittent alert beep: 1500 Hz, 150ms ON, 650ms OFF
      if (buzzerState) {
        if (now - lastBuzzerToggleTime >= 150) {
          noTone(BUZZER_PIN);
          buzzerState = false;
          lastBuzzerToggleTime = now;
        }
      } else {
        if (now - lastBuzzerToggleTime >= 650) {
          tone(BUZZER_PIN, 1500);
          buzzerState = true;
          lastBuzzerToggleTime = now;
        }
      }
      break;

    case ALARM_PREDICTIVE_ALARM:
      // Double chirp rhythm: 2000 Hz, distinctive predictive maintenance alert
      // Pattern: [80ms ON, 80ms OFF, 80ms ON, 560ms OFF] (period = 800ms)
      {
        unsigned long cycleTime = now % 800;
        if ((cycleTime < 80) || (cycleTime >= 160 && cycleTime < 240)) {
          tone(BUZZER_PIN, 2000);
        } else {
          noTone(BUZZER_PIN);
        }
      }
      break;

    case ALARM_SHUTDOWN_CRITICAL:
      // High-urgency warning: 2600 Hz continuous / fast pulsing
      if (buzzerState) {
        if (now - lastBuzzerToggleTime >= 120) {
          noTone(BUZZER_PIN);
          buzzerState = false;
          lastBuzzerToggleTime = now;
        }
      } else {
        if (now - lastBuzzerToggleTime >= 120) {
          tone(BUZZER_PIN, 2600);
          buzzerState = true;
          lastBuzzerToggleTime = now;
        }
      }
      break;
  }
}

// ==============================================================================
// OLED User Interface Renderer
// ==============================================================================
void updateDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Line 0: Header Banner
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("[EDGE PMN] ");
  display.print(SHORT_NAMES[currentMode]);
  display.setCursor(85, 0);
  display.print(loadTripped ? "LOAD:OFF" : "LOAD:ON ");

  // Horizontal divider
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  // Line 1: Temperature Reading
  display.setCursor(0, 12);
  if (tempSensorFault) {
    display.print("Temp: SENSOR ERR!");
  } else {
    display.printf("Temp: %.1f C", currentTemp);
  }

  // Line 2: Vibration Reading
  display.setCursor(0, 22);
  display.printf("Vib : %.2f m/s2", smoothedVibration);

  // Line 3 & 4: Mode-Specific Analytics
  if (currentMode == MODE_TV) {
    display.setCursor(0, 33);
    if (loadTripped) {
      display.print("SHUTDOWN: TRIPPED!");
    } else if (criticalConditionStart > 0) {
      unsigned long elapsed = millis() - criticalConditionStart;
      int secLeft = (TV_SHUTDOWN_DELAY_MS - elapsed) / 1000 + 1;
      display.printf("TRIP IN: %d sec", secLeft > 0 ? secLeft : 0);
    } else {
      display.print("Trip Delay: 8s idle");
    }

    display.setCursor(0, 44);
    display.print("Mode: AUTO-CUTOFF");

  } else if (currentMode == MODE_FRIDGE) {
    display.setCursor(0, 33);
    display.print("Safety: NON-TRIP");
    display.setCursor(0, 44);
    if (currentAlarm == ALARM_WARNING) {
      display.print("! COMPRESSOR ALERT !");
    } else {
      display.print("Compressor: NORMAL");
    }

  } else if (currentMode == MODE_MOTOR) {
    // Motor Health Score & Visual Bar
    display.setCursor(0, 33);
    display.printf("Health: %d%% ", motorHealthScore);

    switch (machineCondition) {
      case HEALTH_OPTIMAL:    display.print("[GOOD]"); break;
      case HEALTH_ATTENTION:  display.print("[WARN]"); break;
      case HEALTH_PREDICTIVE: display.print("[WEAR]"); break;
      case HEALTH_CRITICAL:   display.print("[CRIT]"); break;
    }

    // Graphical Health Meter Bar (x=0, y=43, w=127, h=6)
    display.drawRect(0, 43, 128, 6, SSD1306_WHITE);
    int barWidth = map(motorHealthScore, 0, 100, 0, 124);
    if (barWidth > 0) {
      display.fillRect(2, 45, barWidth, 2, SSD1306_WHITE);
    }
  }

  // Bottom Status Banner
  display.drawLine(0, 52, 127, 52, SSD1306_WHITE);
  display.setCursor(0, 55);

  if (loadTripped) {
    display.print("STATUS: LOAD CUT OFF");
  } else if (currentAlarm == ALARM_PREDICTIVE_ALARM) {
    display.print("PREDICTIVE ALARM!!");
  } else if (currentAlarm == ALARM_WARNING) {
    display.print("STATUS: WARNING ALERT");
  } else {
    display.print("STATUS: SYSTEM NORMAL");
  }

  display.display();
}

// ==============================================================================
// Serial Telemetry Output
// ==============================================================================
void logTelemetry() {
  Serial.printf("[%s] Temp: %.1f C | Vib: %.2f m/s2 | Relay: %s | Alarm: ",
                SHORT_NAMES[currentMode],
                currentTemp,
                smoothedVibration,
                loadTripped ? "OFF" : "ON");

  switch (currentAlarm) {
    case ALARM_NONE:               Serial.print("NORMAL"); break;
    case ALARM_WARNING:            Serial.print("WARNING"); break;
    case ALARM_PREDICTIVE_ALARM:   Serial.print("PREDICTIVE_WEAR"); break;
    case ALARM_SHUTDOWN_CRITICAL:  Serial.print("CRITICAL_SHUTDOWN"); break;
  }

  if (currentMode == MODE_MOTOR) {
    Serial.printf(" | MachineHealth: %d%% (%s)",
                  motorHealthScore,
                  machineCondition == HEALTH_OPTIMAL ? "OPTIMAL" :
                  machineCondition == HEALTH_ATTENTION ? "MINOR WEAR" :
                  machineCondition == HEALTH_PREDICTIVE ? "PREDICTIVE ALARM: SERVICE BEFORE FAILURE" :
                  "CRITICAL: SEIZURE IMMINENT");
  }

  Serial.println();
}

// ==============================================================================
// Arduino Setup & Initialization
// ==============================================================================
void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println();
  Serial.println("=========================================================");
  Serial.println("   EDGE-COMPUTED PREDICTIVE MAINTENANCE NODE (ESP32)     ");
  Serial.println("=========================================================");

  // Pin Configuration
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  digitalWrite(RELAY_PIN, LOW); // Relay NC closed -> Load is energized
  noTone(BUZZER_PIN);

  // I2C Bus setup (SDA: 21, SCL: 22)
  Wire.begin(21, 22);

  // Initialize DS18B20
  tempSensor.begin();

  // Initialize MPU6050
  if (!mpu.begin()) {
    Serial.println("[ERROR] MPU6050 Accelerometer not detected! Halting.");
    while (1) {
      delay(500);
    }
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // Initialize SSD1306 OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
    Serial.println("[ERROR] SSD1306 OLED not detected! Halting.");
    while (1) {
      delay(500);
    }
  }

  // Splash Screen
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(8, 8);
  display.println("EDGE PREDICTIVE");
  display.setCursor(8, 20);
  display.println("MAINTENANCE NODE");
  display.setCursor(8, 36);
  display.println("Init sensors & calib");
  display.setCursor(8, 48);
  display.println("ESP32 Edge-AI Ready");
  display.display();

  // Calibrate baseline acceleration
  calibrateSensors();

  display.clearDisplay();
  display.setCursor(8, 24);
  display.println("CALIBRATION COMPLETE");
  display.setCursor(8, 40);
  display.println("System Monitoring...");
  display.display();
  delay(600);

  Serial.println("[SYSTEM] Setup completed successfully. Entering main loop.");
}

// ==============================================================================
// Main Loop
// ==============================================================================
void loop() {
  unsigned long currentMillis = millis();

  // 1. Process mode change pushbutton
  handleButton();

  // 2. Perform sensor acquisition & Edge computing at configured interval
  if (currentMillis - lastSensorReadTime >= SENSOR_INTERVAL_MS) {
    lastSensorReadTime = currentMillis;
    processEdgeAnalytics();
  }

  // 3. Update OLED display
  if (currentMillis - lastDisplayUpdateTime >= DISPLAY_INTERVAL_MS) {
    lastDisplayUpdateTime = currentMillis;
    updateDisplay();
  }

  // 4. Manage non-blocking buzzer tones
  handleAuditoryAlerts();

  // 5. Output telemetry to Serial Monitor
  if (currentMillis - lastSerialPrintTime >= SERIAL_INTERVAL_MS) {
    lastSerialPrintTime = currentMillis;
    logTelemetry();
  }
}
