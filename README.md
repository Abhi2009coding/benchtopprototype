# Continuous ETT Monitoring System (XIAO ESP32-C3)
Thermistor-based temperature monitoring with a Wi-Fi web dashboard, real-time charting, and 5-second buzzer/LED alerts for potential ETT displacement events.

## Overview
This firmware reads an NTC thermistor using the XIAO ESP32-C3 ADC (A0), converts ADC readings to temperature using a Beta/Steinhart-style equation, and serves a mobile-friendly dashboard over Wi-Fi. The dashboard shows:
- Current temperature in **°C (primary)** and **°F (secondary)**
- Real-time trend chart (Chart.js)
- Temperature change (Δ°C) relative to the previous reading
- Alert state + on-screen warning text

When the temperature changes by ≥ **±1.0°C** relative to the previous reading, the device triggers a **5-second** physical alarm (buzzer + LED). The webpage also displays an alert status and can flash/vibrate the phone (browser permitting).

## Hardware
### Required
- Seeed Studio **XIAO ESP32-C3**
- **NTC thermistor** (10k nominal recommended) + **10k resistor** (voltage divider)
- LED + **220Ω** series resistor
- Active buzzer (3.3V or 5V with driver)

### Pin Mapping (Firmware Defaults)
- Thermistor divider node → **A0**
- Buzzer control → **D1**
- LED control → **D3**
- Power: **3V3** and **GND** from XIAO (thermistor divider uses 3.3V reference)

### Thermistor Wiring (Voltage Divider)
**3.3V → Thermistor → A0 → 10k → GND**

### LED Wiring
**D3 → 220Ω → LED(+) → LED(−) → GND**

### Active Buzzer (5V Recommended with 2N2222 Driver)
- **D1 → 1kΩ → Base(2N2222)**
- **Emitter(2N2222) → GND**
- **Collector(2N2222) → Buzzer(−)**
- **Buzzer(+) → 5V**
- **Common Ground:** ESP32 GND ↔ 5V supply GND

> Note: If using a 3.3V active buzzer module, it may be driven directly (D1 → buzzer +, buzzer − → GND). Use the transistor driver for 5V buzzers or higher current devices.

## Software Features
- Wi-Fi web server on port **80**
- `/` serves the dashboard UI (HTML + Chart.js)
- `/data` returns JSON:
  - `tempC`, `tempF`, `change`, `alert`, `time`
- Non-blocking alarm logic:
  - Alarm runs for **5 seconds**
  - Buzzer/LED toggle rhythm controlled by a timer
  - Web server remains responsive during alarm

## Alert Logic
- Compute `ΔF = currentTempF − previousTempF`
- If `|ΔC| >= 1.0°C`, trigger alert
  - If `ΔC >= +1.0°C`: classify as **Tube Too Deep** (warming)
  - If `ΔC <= −2.0°C`: classify as **Tube Too Shallow** (cooling)
- Physical alarm (buzzer + LED) runs **5 seconds** per trigger

## Configuration (Edit in Code)
Update these values at the top of the sketch:
- Wi-Fi:
  - `ssid`, `password`
- Alert thresholds:
  - `TEMP_THRESHOLD_F` (default 2.0°F)
  - `ALARM_DURATION_MS` (default 5000 ms)
  - `ALARM_TOGGLE_MS` (default 120 ms)
- Thermistor calibration constants:
  - `SERIES_RESISTOR`, `THERMISTOR_NOMINAL`, `TEMPERATURE_NOMINAL`, `B_COEFFICIENT`, `ADC_MAX`

## Setup Instructions
1. Install Arduino IDE
2. Install ESP32 board support (Espressif)
3. Select board: **XIAO ESP32-C3**
4. Connect XIAO via USB
5. Verify your wiring (thermistor divider, LED, buzzer/driver)
6. Upload the sketch
7. Open Serial Monitor (115200 baud) to view the IP address
8. On your phone/computer connected to the same Wi-Fi, open:
   - `http://<device_ip>/`

## Troubleshooting
- **No IP / Wi-Fi won’t connect**
  - Double-check SSID/password
  - Ensure the board is in Wi-Fi range
  - Check Serial Monitor for connection status
- **Dashboard loads but graph missing**
  - Ensure the browser can reach the Chart.js CDN
  - Try a different network or allow external scripts
- **Temperature seems wrong**
  - Verify thermistor wiring orientation and resistor value
  - Confirm correct `B_COEFFICIENT` and nominal values
  - Ensure divider uses **3.3V**, not 5V
- **Buzzer doesn’t sound (5V driver)**
  - Confirm 2N2222 orientation (E/B/C)
  - Confirm common ground between 5V supply and ESP32
  - Verify buzzer is **active** (self-oscillating)

## Safety / Disclaimer
This is a student prototype intended for benchtop research and demonstration only. It is not a medical device and is not approved for clinical use.

## Credits
- Firmware and dashboard developed for an educational biomedical engineering prototype on continuous ETT monitoring.
