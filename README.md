# Edge-Computed Predictive Maintenance Node (Edge-PMN)

[![Platform: ESP32](https://img.shields.io/badge/Platform-ESP32%20DevKit%20V1-blue.svg)](https://www.espressif.com/)
[![Simulation: Wokwi](https://img.shields.io/badge/Simulated%20on-Wokwi-green.svg)](https://wokwi.com/)
[![Budget: < 5000 BDT](https://img.shields.io/badge/Budget-%3C%205000%20BDT%20(Actual%203150)-brightgreen.svg)]()
[![Status: Complete](https://img.shields.io/badge/Status-Complete%20%26%20Tested-success.svg)]()

A low-cost, intelligent embedded edge-computing node for real-time temperature surveillance, vibration monitoring, and predictive maintenance across diverse appliance types:
1. **TV Mode (Sensitive Consumer Electronics):** Automatic safety cutoff when critical temperature/vibration persists for 8 seconds.
2. **Refrigerator Mode (Compressor / Cold-Chain):** Non-tripping early warning alerts to protect food from spoilage while warning technicians.
3. **Motor Mode (Rotating Machinery / Pumps / Fans):** Dynamic **Mechanical Health Indexing (0–100%)** with an early **Predictive Wear Alarm** before catastrophic breakdown occurs.

---

## 📌 Key Features

- **Edge Computing (Sub-5ms Decisions):** Zero cloud dependency, fully autonomous operation during internet outages.
- **Dynamic Vibration Analytics:** 3D Euclidean acceleration vector magnitude with baseline gravity calibration and Exponential Moving Average (EMA) filtering.
- **Machine Health Scoring Engine:** Multi-factor algorithm computing a real-time health score ($0 - 100\%$) balancing vibration (60% weight) and thermal stress (40% weight).
- **Predictive Alarm Tier:** Distinctive double-chirp alarm alerting operators to bearing/shaft degradation *before* mechanical seizure occurs.
- **Appliance-Tailored Protection:** One-touch tactile button to toggle between TV (Auto-Shutdown), Fridge (Early Warning), and Motor (Predictive Maintenance).
- **Normally-Closed (NC) Relay Protection:** Failsafe electrical design keeping the load powered normally without constant coil energization.
- **128x64 SSD1306 OLED UI:** Live telemetry display with real-time readings, status flags, and a graphical health meter bar.
- **Budget-Friendly:** Built for only **BDT 3,150** (well under the BDT 5,000 maximum ceiling).

---

## 🔌 Hardware Circuit & Pinout

| ESP32 Pin | Connected Component | Pin / Terminal | Notes |
|---|---|---|---|
| **GPIO 15** | DS18B20 Temperature Sensor | DQ (Data) | Requires 4.7 kΩ pull-up resistor to 3.3V |
| **GPIO 21** | MPU6050 & SSD1306 OLED | SDA | Shared I2C Data bus |
| **GPIO 22** | MPU6050 & SSD1306 OLED | SCL | Shared I2C Clock bus |
| **GPIO 25** | Active Piezo Buzzer | Positive (+) | Multi-frequency acoustic annunciator |
| **GPIO 26** | 5V Relay Module | IN (Control) | Active-HIGH (energizes to open NC contact) |
| **GPIO 27** | Tactile Pushbutton | Terminal 1 | Internal `INPUT_PULLUP` enabled |
| **3V3** | Sensors & OLED, Relay COM | VCC / COM | Logic power & demonstration load power source |
| **5V (VIN)** | 5V Relay Module | VCC | Relay coil power (from USB 5V rail) |
| **GND** | All Peripherals & Relay | GND | Common ground reference |

### Relay Load Wiring (Normally-Closed Failsafe)
- **Relay COM:** Connected to **3.3V**
- **Relay NC (Normally-Closed):** Connected through a **220 Ω** resistor to the **Anode of Demonstration LED** (or TV/Appliance load)
- **LED Cathode:** Connected to **GND**
- *Result:* When relay input is `LOW` (normal), NC is connected to COM $\rightarrow$ Load is ON. When the ESP32 asserts `HIGH` (trip), the relay opens NC $\rightarrow$ Load turns OFF immediately!

---

## 🛠️ Software & Libraries Required

Install these libraries via the **Arduino IDE Library Manager** (or automatically provided in Wokwi):
1. `OneWire` by Jim Studt, Tom Pollard, et al.
2. `DallasTemperature` by Miles Burton
3. `Adafruit MPU6050` by Adafruit
4. `Adafruit Unified Sensor` by Adafruit
5. `Adafruit BusIO` by Adafruit
6. `Adafruit SSD1306` by Adafruit
7. `Adafruit GFX Library` by Adafruit

---

## 🚀 Running the Project

### Option A: Simulate in Wokwi (Zero Hardware Needed)
1. Open [Wokwi.com](https://wokwi.com) in your browser.
2. Upload or copy the contents of `sketch.ino`, `diagram.json`, and `libraries.txt`.
3. Click the green **Play** button.
4. Interact with the simulation:
   - Click the green pushbutton on **GPIO 27** to switch between **TV**, **FRIDGE**, and **MOTOR** modes.
   - Click the **DS18B20** sensor to adjust temperature in real-time.
   - Click the **MPU6050** to simulate physical vibration/tilt.

### Option B: Uploading to Physical ESP32 Hardware
1. Connect your ESP32 DevKit to your PC via a micro-USB cable.
2. Open `sketch.ino` in **Arduino IDE**.
3. Under **Tools > Board**, select **ESP32 Dev Module** (or your specific ESP32 board).
4. Select the corresponding **COM Port** under **Tools > Port**.
5. Set the upload speed to `115200` or `921600`.
6. Click **Upload**.
7. Open the **Serial Monitor** at **115200 baud** to view real-time diagnostics.

---

## 📊 Operational Profiles Summary

### 1. TV Profile (Auto-Shutdown Protection)
- **Use Case:** Sensitive home/office entertainment appliances.
- **Normal:** Temp < 45°C, Vib < 2.2 m/s² $\rightarrow$ Relay NC closed, Load ON.
- **Warning:** Temp $\ge$ 45°C $\rightarrow$ Intermittent warning chirp, OLED warning flag.
- **Critical & Auto-Trip:** Temp $\ge$ 52°C sustained continuously for **8 seconds** $\rightarrow$ Relay triggers `HIGH`, opens NC contact, cuts load power to prevent circuit fire!

### 2. Refrigerator Profile (Early Warning / Non-Trip)
- **Use Case:** Cold storage, freezers, refrigerators.
- **Behavior:** Never trips power! Power cuts ruin perishable food or vaccines.
- **Alarm:** If temperature $\ge$ 48°C or vibration $\ge$ 3.0 m/s², the system generates acoustic beeps and displays `! COMPRESSOR ALERT !`, notifying the user to service condenser coils or mounting bushings without cutting power.

### 3. Motor Profile (Machinery Health & Predictive Wear Alarm)
- **Use Case:** Electric induction motors, centrifugal water pumps, ventilation blowers.
- **Edge Analytics:** Continuously computes **Mechanical Health Index (0 - 100%)**:
  $$H = 100 - (P_{\text{vib}} + P_{\text{temp}})$$
- **Condition Tiers:**
  - **80% – 100% (Optimal):** Silent, nominal operation (`[GOOD]`).
  - **60% – 79% (Attention):** Minor mechanical wear detected (`[WARN]`).
  - **35% – 59% (PREDICTIVE ALARM):** Bearing spalling / shaft wear detected. Generates a distinct double-chirp alarm and displays `PREDICTIVE ALARM!!` on OLED. **Alerts maintenance staff before failure occurs!**
  - **< 35% (Critical Breakdown):** Imminent rotor-stator lockup hazard. Emergency trip activated to protect windings.

---

## 💰 Bill of Materials & Cost Breakdown

| Component | Quantity | Price (BDT) |
|---|---:|---:|
| ESP32 DevKit V1 | 1 | 520.00 |
| Dallas DS18B20 Temp Sensor | 1 | 180.00 |
| MPU6050 6-DOF IMU | 1 | 360.00 |
| 0.96-inch I2C OLED Display | 1 | 280.00 |
| 1-Channel 5V Relay Module | 1 | 130.00 |
| Piezo Buzzer & Pushbutton | 1 set | 45.00 |
| Breadboard, Resistors, LEDs, Jumpers | 1 set | 425.00 |
| Power Supply & Acrylic Enclosure | 1 set | 630.00 |
| Courier & Miscellaneous Allowance | - | 580.00 |
| **Total Realized Cost** | | **BDT 3,150.00** |

*Budget Ceiling: BDT 5,000.00 (Achieved 37% below ceiling!)*

---

## 📄 Full Engineering Documentation
For the complete 16-section engineering report with detailed mathematical derivations, state machines, and experimental test logs, see [`PROJECT_REPORT.md`](file:///e:/Edge-Computed%20Predictive%20Maintenance%20Node/PROJECT_REPORT.md).

