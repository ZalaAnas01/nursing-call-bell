# Nursing Call Bell — ESP32 Patient Alert System

An ESP32-based hospital bedside call bell and live web monitoring dashboard (`sketch_sep29a/sketch_sep29a.ino`).

## Features
- **Embedded Web Dashboard (`/`)**: Live status overview, active alerts, call duration timer, call history table, device logs, and browser audio alert toggle.
- **JSON & Log Endpoints**:
  - `GET /status` — Returns JSON with `call`, `bedNumber`, and `bedLocation`
  - `GET /logs` — Returns device timestamped call/reset log entries
- **Hardware Call & Reset Flow**:
  - Pressing the bedside call button activates the red LED, pulses the buzzer relay (`500 ms` interval), and logs `CALL ACTIVE`.
  - Pressing the reset button clears the alert, turns the buzzer relay off, and illuminates the green LED for `3000 ms`.

## ESP32 Pin Configuration
| Component | Pin (`#define`) | GPIO |
|---|---|---|
| Call Button | `CALL_BUTTON` | `4` |
| Reset Button | `RESET_BUTTON` | `19` |
| Red LED | `RED_LED` | `2` |
| Green LED | `GREEN_LED` | `18` |
| Buzzer Relay | `RELAY_PIN` | `5` |
