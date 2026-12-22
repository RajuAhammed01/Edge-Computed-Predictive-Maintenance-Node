# Project Implementation Form: Physical Hardware Setup, System Defense & Demonstration Guide

**Project Title:** Edge-Computed Predictive Maintenance Node (Edge-PMN)  
**Academic / Practical Category:** Embedded Systems, IoT, Edge Computing & Industrial Automation  
**Platform:** ESP32 DevKit V1 (30-pin Dual-Core Xtensa LX6)  
**Maximum Budget Limit:** BDT 5,000  
**Actual Realized Budget:** BDT 3,150  
**Project Repository:** [E:/Edge-Computed Predictive Maintenance Node](file:///e:/Edge-Computed%20Predictive%20Maintenance%20Node)  
**Source Code:** [sketch.ino](file:///e:/Edge-Computed%20Predictive%20Maintenance%20Node/sketch.ino)  
**Full Report:** [PROJECT_REPORT.md](file:///e:/Edge-Computed%20Predictive%20Maintenance%20Node/PROJECT_REPORT.md)  
**Date:** November 2026  

---

## 1. Executive Concept & Project Defense: What We Explain & What We Solve

When presenting this project to instructors, evaluation committees, or industry mentors, you must clearly articulate **why standard protection devices fail** and **why appliance-specific edge computing is the true solution**.

### 1.1 The Real-World Problem We Are Solving
In residential buildings and industrial plants, conventional protection is limited to simple circuit breakers (MCBs) or basic thermal fuses. These devices suffer from three fatal flaws:
1. **They are purely reactive:** They only trip when a machine has already short-circuited or drawn catastrophic current. By then, the motor winding is burned or the machine has seized.
2. **They treat every appliance identically:** A smart circuit breaker that blindly cuts off power when detecting high heat will protect a television, but will **spoil thousands of dollars of food or medicine** if connected to a refrigerator!
3. **They have no predictive capability:** In rotating equipment (motors, pumps, compressors), bearings do not fail instantly. They undergo weeks of micro-vibrations, friction, and harmonic distortion before seizing. Traditional switches cannot quantify this degradation.

### 1.2 Our Core Solution: The 3-Tier Edge Computing Paradigm
The **Edge-Computed Predictive Maintenance Node** runs on an ESP32 microcontroller and solves these challenges locally at the edge (no cloud latency, no internet dependence, sub-5 millisecond response time):

| Appliance Profile | Real-World Risk | Protection Strategy | System Action |
|---|---|---|---|
| **1. Television (Electronics)** | SMPS overheating, PCB fire hazard | **Automatic Safety Cutoff** | If critical heat/vibration persists for 8s, relay trips and shuts off power to save electronics. |
| **2. Refrigerator (Cooling)** | Perishable food spoilage, compressor lock-rotor inrush | **Early Warning (Non-Trip)** | Sounds acoustic alarms and displays warnings, but **never shuts off power** to keep food fresh. |
| **3. Industrial Motor (Machinery)** | Bearing ball spalling, shaft unbalance, motor seizure | **Mechanical Health Index & Predictive Alarm** | Calculates a live **0–100% Health Index**. Triggers a **Predictive Wear Alarm** before breakdown occurs so maintenance can be scheduled! |

---

## 2. Hardware Bill of Materials (BOM) & Purchasing Guide (Under BDT 5,000)

All parts can be purchased in Bangladesh from local robotics stores (e.g., TechShopBD, Dhaka Robotics, Robomart BD, or Patuatuly electronic markets):

| Component | Specification | Vendor Source | Qty | Cost (BDT) |
|---|---|---|---|---:|
| **ESP32 DevKit V1** | 30-pin, CP2102 or CH340 USB Chip | TechShopBD / Local | 1 | 520.00 |
| **DS18B20 Temp Sensor** | Stainless steel waterproof probe (1m) | Dhaka Robotics | 1 | 180.00 |
| **MPU6050 6-DOF IMU** | 3-axis gyro + 3-axis accelerometer | TechShopBD | 1 | 360.00 |
| **SSD1306 0.96" OLED** | I2C Monochrome 128x64 display | Robomart BD | 1 | 280.00 |
| **5V 1-Channel Relay** | Optocoupler isolated, 10A/250VAC | Dhaka Robotics | 1 | 130.00 |
| **Active Piezo Buzzer** | 5V continuous/PWM capable | Local Store | 1 | 30.00 |
| **Tactile Pushbutton** | 12x12mm 4-pin momentary switch | Local Store | 1 | 15.00 |
| **Resistors & LEDs** | 4.7kΩ (1-Wire), 220Ω (LED), Red LED | Local Store | 1 set | 45.00 |
| **Solderless Breadboard** | 830 tie-point high quality board | TechShopBD | 1 | 260.00 |
| **Jumper Wires** | 40 pcs Male-to-Male, Male-to-Female | Local Store | 1 set | 120.00 |
| **5V 2A USB Adapter** | Micro-USB cable + standard 5V wall adapter | Local Store | 1 | 280.00 |
| **Baseplate / Enclosure**| Clear Acrylic board or 3D printed mount | Local Workshop | 1 | 350.00 |
| **Shipping & Contingency**| Sundarban courier + spare components | - | - | 580.00 |
| **TOTAL REALIZED COST** | | | | **BDT 3,150.00** |

*Budget Margin: BDT 1,850.00 under the BDT 5,000 ceiling (37% savings).*

---

## 3. Physical Hardware Wiring & Pinout Guide

Follow this step-by-step breadboard layout to assemble the real hardware:

```
                                 [ESP32 DEVKIT V1]
                            +-----------------------+
                            | 3V3               GND |--- Common Ground Rail (-)
       Common 3.3V Rail <---| 3V3               GPIO23
                            | EN                GPIO22|---> OLED & MPU6050 (SCL)
                            | GPIO36            GPIO1 |
                            | GPIO39            GPIO3 |
                            | GPIO34            GPIO21|---> OLED & MPU6050 (SDA)
                            | GPIO35            GPIO19|
                            | GPIO32            GPIO18|
                            | GPIO33            GPIO5 |
                            | GPIO25            TX    |
   Piezo Buzzer (+) <-------| GPIO25            RX    |
   Relay Signal (IN) <------| GPIO26            GPIO4 |
   Pushbutton (Pin 1) <-----| GPIO27            GPIO0 |
                            | GPIO14            GPIO2 |
   DS18B20 (DQ) <-----------| GPIO15            GPIO15|
                            | GND               5V(VIN)|---> Relay Module VCC (5V Rail)
                            +-----------------------+
```

### 3.1 Step-by-Step Wiring Sequence

1. **Power Rails:**
   - Connect ESP32 `3V3` pin to the Breadboard Red (+) rail.
   - Connect ESP32 `GND` pin to the Breadboard Blue/Black (-) rail.
   - Connect ESP32 `5V` (or `VIN`) pin to a secondary 5V rail (used exclusively for the Relay coil).

2. **I2C Bus (OLED + MPU6050):**
   - Connect OLED `VCC` $\rightarrow$ 3.3V rail, OLED `GND` $\rightarrow$ GND rail.
   - Connect MPU6050 `VCC` $\rightarrow$ 3.3V rail, MPU6050 `GND` $\rightarrow$ GND rail.
   - Connect OLED `SDA` and MPU6050 `SDA` together $\rightarrow$ ESP32 **GPIO 21**.
   - Connect OLED `SCL` and MPU6050 `SCL` together $\rightarrow$ ESP32 **GPIO 22**.

3. **DS18B20 Temperature Sensor:**
   - Red wire (`VCC`) $\rightarrow$ 3.3V rail.
   - Black wire (`GND`) $\rightarrow$ GND rail.
   - Yellow/White wire (`DQ Data`) $\rightarrow$ ESP32 **GPIO 15**.
   - **Crucial:** Insert the **4.7 kΩ pull-up resistor** directly between the Yellow wire (`GPIO 15`) and the Red wire (`3.3V`). Without this resistor, the sensor will output `-127.0°C (Disconnected)`.

4. **Piezo Buzzer:**
   - Long leg (+) $\rightarrow$ ESP32 **GPIO 25**.
   - Short leg (-) $\rightarrow$ GND rail.

5. **Mode Toggle Pushbutton:**
   - Terminal 1 $\rightarrow$ ESP32 **GPIO 27**.
   - Terminal 2 $\rightarrow$ GND rail.
   - *(Note: Internal software pullup is configured in code, so no external resistor is required!)*

6. **5V Relay Module & Demonstration Load:**
   - Relay `VCC` $\rightarrow$ ESP32 `5V` (VIN) rail.
   - Relay `GND` $\rightarrow$ GND rail.
   - Relay `IN` $\rightarrow$ ESP32 **GPIO 26**.
   - **Load Circuit (Normally-Closed Failsafe):**
     - Relay `COM` terminal $\rightarrow$ Connect to 3.3V rail.
     - Relay `NC` terminal $\rightarrow$ Connect to a 220Ω resistor $\rightarrow$ Anode (+) of Red LED.
     - Red LED Cathode (-) $\rightarrow$ GND rail.
     - *Why NC?* In normal operation, the relay is de-energized, so the LED is ON. When the ESP32 triggers a safety trip, it energizes the coil, opening NC and shutting off the LED.

---

## 4. Physical Sensor Mounting on Real Equipment

For real demonstration on a desk, fan, water pump, or domestic refrigerator:

1. **Mounting the MPU6050 (Vibration):**
   - **DO NOT leave the sensor hanging on wires.** Loose wires cause the sensor to swing and produce false vibration spikes.
   - Use high-bond double-sided acrylic foam tape (such as 3M VHB) to affix the MPU6050 flat against the chassis:
     - On a **Motor:** Mount directly over the front bearing housing.
     - On a **Refrigerator:** Mount directly onto the compressor housing or condenser tubing.
     - On a **TV / Appliance:** Mount onto the rear chassis near the cooling vents.
2. **Mounting the DS18B20 (Temperature):**
   - The stainless steel probe should touch the metal chassis or heatsink.
   - Secure it with a zip tie or thermal tape. A dab of thermal paste ensures fast, accurate thermal conduction.

---

## 5. Software Setup & Flashing to ESP32 Hardware

Follow these exact steps in the **Arduino IDE**:

1. **Install Arduino IDE:** Download and install version 2.3+ from [arduino.cc](https://www.arduino.cc/en/software).
2. **Add ESP32 Board Support:**
   - Open **File > Preferences**.
   - In "Additional boards manager URLs", paste:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Go to **Tools > Board > Boards Manager**, search for `esp32` by **Espressif Systems**, and click **Install**.
3. **Install Required Libraries:**
   Open **Sketch > Include Library > Manage Libraries...** and search & install:
   - `OneWire` (by Jim Studt, Tom Pollard)
   - `DallasTemperature` (by Miles Burton)
   - `Adafruit MPU6050` (by Adafruit)
   - `Adafruit Unified Sensor` (by Adafruit)
   - `Adafruit BusIO` (by Adafruit)
   - `Adafruit SSD1306` (by Adafruit)
   - `Adafruit GFX Library` (by Adafruit)
4. **Select Board & Port:**
   - Connect the ESP32 to your PC using a high-quality micro-USB data cable (ensure it is a data cable, not charge-only).
   - Under **Tools > Board**, choose **ESP32 Dev Module**.
   - Under **Tools > Port**, select the detected COM port (e.g., `COM3`, `COM4`).
5. **Upload Code:**
   - Open [`sketch.ino`](file:///e:/Edge-Computed%20Predictive%20Maintenance%20Node/sketch.ino).
   - Click the **Upload** arrow button.
   - If the console displays `Connecting........_____.....`, press and hold the **BOOT** button on the ESP32 until the flashing percentage begins.
6. **Open Serial Monitor:**
   - Set baud rate to **115200 baud**. You will see the calibration and real-time telemetry streams.

---

## 6. Real Demonstration Script & Instructor Defense (What to Say & Do)

When presenting to your instructor, follow this tested 3-stage presentation:

### Stage 1: The 60-Second Opening Hook (Say This)
> *"Respected Sir/Madam, most appliances today rely on dumb fuses that only trip after catastrophic failure has already destroyed the machine. Furthermore, traditional systems treat all appliances the same. If a smart plug shuts off power to a TV because of overheating, it prevents a fire. But if it does the same to a refrigerator, it ruins all the food and damages the compressor!*  
> *To solve this, we built this **Edge-Computed Predictive Maintenance Node**. For under 3,500 Taka, it performs real-time baseline removal, 3D vibration vector math, and multi-factor health calculations directly on this ESP32. It provides three tailored strategies: Auto-Cutoff for TVs, Early Warning for Refrigerators, and Predictive Wear Alarms for Industrial Motors."*

### Stage 2: The Live Demonstration Walkthrough (Do This)

#### Action 1: Demonstrate TV Mode (Auto-Cutoff Protection)
1. Point to the OLED display showing `[EDGE PMN] TV LOAD:ON`.
2. Point out that the red demonstration load LED is glowing.
3. Use a cup of warm water, warm finger, or lighter heat near the DS18B20 probe to push the temperature above **52°C**.
4. **Show the instructor:** The OLED starts counting down: `TRIP IN: 8 sec`, `7 sec`, `6 sec...` while the buzzer emits warning chirps.
5. Exactly at 8 seconds, the relay clicks! The red LED cuts off instantly!
6. **Explain to the instructor:** *"Notice that a momentary spike doesn't cause nuisance tripping. But because the thermal overload persisted for 8 seconds, the ESP32 automatically isolated the load to prevent a house fire."*

#### Action 2: Demonstrate Refrigerator Mode (Non-Trip Food-Safety Mode)
1. Press the pushbutton on **GPIO 27**.
2. Show that the OLED switches to `FRIDGE (ALERT)` and the load LED turns back **ON**.
3. Keep the temperature probe hot (or tap the sensor to simulate compressor vibration).
4. **Show the instructor:** The buzzer beeps and the OLED flashes `! COMPRESSOR ALERT !`, but **the load LED remains continuously ON!**
5. **Explain to the instructor:** *"In refrigerator mode, food safety is paramount. The system alerts the homeowner that the compressor is struggling, but it will NEVER arbitrarily cut power, preventing food spoilage and high inrush lock-rotor stall."*

#### Action 3: Demonstrate Motor Mode (Machine Health Index & Predictive Alarm)
1. Press the pushbutton again to switch to `MOTOR (HEALTH)`.
2. Show the live **Health: 100% [GOOD]** reading and the graphical progress bar on the OLED.
3. Start tapping or shaking the motor base to simulate bearing wear and vibration.
4. **Watch the live calculation:** As vibration increases to 3.2 m/s², the Health Index drops to **46% [WEAR]**.
5. The buzzer starts emitting a distinct **double-chirp alarm** (`beep-beep ... beep-beep`), and the screen flashes `PREDICTIVE ALARM!!`.
6. **Explain to the instructor:** *"This is the core of predictive maintenance: the motor has NOT failed yet! But our edge algorithm detected bearing race degradation and triggered an early predictive alarm. This allows plant technicians to schedule bearing lubrication before the machine breaks down and halts the factory."*

---

## 7. Examiner Q&A Defense Guide: Frequently Asked Questions

Prepare these exact answers for tough questions:

### Q1: "Why did you use Edge Computing instead of sending data to the Cloud?"
**Answer:**
> *"Cloud IoT has three critical drawbacks for maintenance: network latency, internet dependency, and recurring subscription costs. If the factory Wi-Fi drops, a cloud system is blind. Our ESP32 processes sensor baselines, Euclidean vectors, and health scores locally in under 5 milliseconds. It never stops protecting the machine, even during a total internet blackout, and costs zero monthly server fees."*

### Q2: "How does your formula calculate the Motor Health Score?"
**Answer:**
> *"We use a weighted multi-parameter penalty model. Vibration accounts for 60% of mechanical health because bearing spalling and shaft unbalance manifest primarily as vibration. Temperature accounts for 40% representing friction and winding overload. The formula is:*
> $$H = 100 - (P_{\text{vibration}} + P_{\text{thermal}})$$
> *When vibration exceeds nominal limits ($1.0\text{ m/s}^2$), it scales up to 60 penalty points. When temperature exceeds $35^\circ\text{C}$, it scales up to 40 penalty points. Between 35% and 59%, the system enters the Predictive Alarm zone."*

### Q3: "What is the difference between a simple threshold alert and your Predictive Alarm?"
**Answer:**
> *"A simple threshold alert triggers only when a fixed safety ceiling is breached—which usually happens when the motor is already smoking or seizing. Our system combines moving-average vibration trend with temperature rise to monitor continuous degradation. The predictive alarm triggers in the intermediate degradation zone (35–59% health) days before catastrophic failure, giving operators actionable time to service the machine."*

### Q4: "How will TinyML be implemented in the future?"
**Answer:**
> *"Because the ESP32 has dual 240 MHz cores, Core 0 handles sensor reading and display, while Core 1 can be dedicated to a 256-point Fast Fourier Transform (FFT) and an INT8-quantized Neural Network Autoencoder deployed via Edge Impulse or TensorFlow Lite for Microcontrollers. This will allow the node to detect specific bearing defect frequencies (BPFO/BPFI) autonomously without manual threshold calibration."*

### Q5: "How did you stay under the 5,000 BDT budget?"
**Answer:**
> *"By selecting the ESP32 DevKit V1 (BDT 520) which incorporates dual-core compute and hardware I2C/PWM, combined with standard industrial MEMS sensors (DS18B20 at BDT 180, MPU6050 at BDT 360, and SSD1306 at BDT 280). Our complete physical prototype cost only BDT 3,150, which is 37% below our BDT 5,000 budget cap."*

---

## 8. Hardware Troubleshooting Checklist

If any issue arises during bench testing, use this quick checklist:

1. **OLED is Blank:**
   - Verify I2C address. SSD1306 displays usually use `0x3C`.
   - Check wiring: SDA must go to **GPIO 21**, SCL to **GPIO 22**.
2. **DS18B20 Reads `-127.0°C`:**
   - This error code indicates a bus disconnection.
   - Ensure the **4.7 kΩ pull-up resistor** is securely placed between the DQ pin (GPIO 15) and 3.3V.
3. **ESP32 Resets When Relay Switches (Brownout Reset):**
   - The relay coil draws ~70mA when energized. Powering it from the ESP32's 3.3V pin causes voltage sag.
   - **Fix:** Connect the Relay `VCC` to the `5V` (or `VIN`) pin supplied directly by the USB adapter.
4. **Vibration Spikes When Machine is Not Moving:**
   - The baseline calibration requires stationary stability.
   - Press the ESP32 **EN / RESET** button while the equipment is completely stationary so the baseline offset ($a_{x0}, a_{y0}, a_{z0}$) calibrates cleanly during the first 2 seconds.

