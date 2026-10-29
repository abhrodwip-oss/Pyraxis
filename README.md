<h1 align="center">🏠 Pyraxis</h1>

<h3 align="center">An IoT-Based Intelligent Fire Detection and Automated Response System</h3>

<p align="center">
  A prototype that integrates multiple sensors,
  ESP32 controllers, automatic emergency response, UART/Wi-Fi communication,
  and dashboard-based monitoring.
</p>

---

## ✨ Features

- 🔥 **Multi-Sensor Fire Detection:** KY-026 flame sensor, MQ-7 carbon monoxide sensor, and DHT22 temperature and humidity sensor.
- 🏘️ **Two-House Monitoring:** Separate ESP32-based control nodes for House A and House B.
- 🧠 **Fire Verification:** Evaluates sensor conditions and fire confirmation logic.
- 🚰 **Automatic Pump Control:** Activates the water pump through a relay when fire is confirmed.
- ⚡ **Electrical Load Isolation:** Disconnects the simulated electrical load during a confirmed fire.
- 🚨 **Visual and Audible Alerts:** Red LED, green LED, and buzzer for emergency and normal states.
- 📡 **UART Communication:** Serial communication between relevant system components.
- 🌐 **Wi-Fi Connectivity:** Wireless communication for monitoring and data exchange.
- 📊 **Dashboard Monitoring:** Displays available sensor readings and house status.
- 🔄 **Manual Reset:** Restores the system to its normal operating state.
- 🧪 **Demonstration Mode:** Push buttons demonstrate individual conditions and fire confirmation.

## 🛠️ Built With

**Hardware:** ESP32 · KY-026 Flame Sensor · MQ-7 CO Sensor · DHT22 · Relay Modules · Water Pump · LEDs · Buzzer · Push Buttons

**Communication:** UART · Wi-Fi

**Software:** Arduino IDE · Embedded C/C++ · Dashboard-Based Monitoring

---

## ⚙️ System Architecture

The system uses two ESP32-based house nodes to monitor environmental conditions and coordinate emergency responses.

Each controller receives sensor inputs and processes the available readings. UART and Wi-Fi provide communication between the relevant components, while a dashboard displays the available readings and system status.

When fire is confirmed, the controller activates the water pump, isolates the simulated electrical load, turns on the red LED and buzzer, and turns off the green LED.

### System Workflow

Sensors → ESP32 Controller → Fire Verification → Relay-Based Response → UART/Wi-Fi Communication → Dashboard

---

## 🔩 Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Sensor processing, control logic, and communication |
| KY-026 Flame Sensor | Detects flame-related infrared radiation |
| MQ-7 CO Sensor | Provides an analog reading associated with carbon monoxide |
| DHT22 Sensor | Measures temperature and relative humidity |
| Relay Module 1 | Controls the water pump |
| Relay Module 2 | Controls the simulated electrical load |
| Red LED | Indicates a confirmed fire condition |
| Green LED | Indicates normal operation |
| Buzzer | Provides an audible warning |
| Push Buttons | Demonstration, fire confirmation, and reset |
| Dashboard | Displays available sensor readings and status |

---

## 🔄 Operating Modes

### 🟢 Normal Monitoring

- Reads available sensor values.
- Displays the current system status.
- Keeps the pump and buzzer off.
- Indicates normal operation using the green LED.

### 🟡 Warning / Individual Condition

- Demonstrates flame, CO, or temperature conditions.
- Allows individual conditions to be tested.
- Does not necessarily activate the full emergency response.

### 🔴 Fire Confirmed

When fire confirmation is activated:

1. The water pump turns ON.
2. The simulated electrical load is isolated.
3. The red warning LED turns ON.
4. The green LED turns OFF.
5. The buzzer turns ON.
6. The system status is made available for monitoring.

### 🔄 System Reset

The reset operation:

- Turns the pump OFF.
- Restores the simulated electrical load.
- Turns the buzzer OFF.
- Turns the red LED OFF.
- Turns the green LED ON.
- Returns the controller to normal monitoring.

---

## 🧠 Control Systems Perspective

The project demonstrates an embedded monitoring and control system.

- **Input:** Flame, CO, temperature, and humidity measurements.
- **Controller:** ESP32 microcontroller.
- **Decision Logic:** Sensor-condition evaluation and fire confirmation.
- **Actuators:** Water pump relay and electrical isolation relay.
- **Indicators:** LEDs and buzzer.
- **Communication:** UART and Wi-Fi.
- **Monitoring:** Dashboard-based visualization.

The controller converts sensor information and confirmation inputs into defined control actions. The project demonstrates sensing, threshold-based decision-making, state transitions, and actuator control.

---

## 📊 Dashboard and Monitoring

The dashboard provides a convenient interface for monitoring the system.

Depending on the information exposed by the implemented dashboard, it can display:

- House A and House B status.
- Flame detection status.
- CO sensor ADC readings.
- Temperature and humidity readings.
- Normal and fire-confirmed states.
- Emergency response status.

---
