# Smart Plant Monitor with ESP32 & MQTT

A production-ready, non-blocking embedded IoT system built on the Arduino framework that monitors soil health metrics and publishes telemetry streams via MQTT.

## 🔌 Circuit Wiring Matrix

### Hardware Connection Layout
![Smart Plant Monitor Wiring Diagram](docs/wiring_diagram.png)

## Features
* **Asynchronous Multi-Tasking:** Uses a custom `millis()` state machine rather than blocking `delay()` loops, maintaining strict timing execution.
* **Telemetry Data Pipeline:** Formats sensor data into structured JSON payloads and dispatches them over a public MQTT network broker.
* **Dual-Tier Visual Alerts:** Local OLED diagnostic runtime visualization paired with physical indicator LEDs and piezo warning buzzers.

## Hardware Architecture (Simulated)
* **Microcontroller:** ESP32 DevKit v1
* **Sensors:** DHT22 (Temp/Hum), Potentiometer (Simulated Soil Moisture via 12-bit ADC mapping)
* **Actuators:** SSD1306 OLED (I2C), Red Warning LED, Piezo Buzzer

## 🔌 Circuit Wiring Matrix
| Component Pin | ESP32 Pin | Protocol / Mode |
|:---|:---|:---|
| DHT22 DATA | GPIO 15 | Digital Input |
| OLED SDA / SCL | GPIO 21 / 22 | I2C Hardware Bus |
| Potentiometer (SIG) | GPIO 34 | Analog Input (ADC1_CH6) |
| Red LED Anode | GPIO 2 | Digital Output |
| Buzzer (+) | GPIO 4 | Digital Output |

## How to Run (Wokwi Simulation)
1. Copy the code from `firmware/sketch.ino`.
2. Install dependencies via Wokwi Library Manager: `PubSubClient`, `DHT sensor library`, `Adafruit SSD1306`, `Adafruit GFX`.
3. Hit **Start Simulation**.

### Contact
amiridouaa3@gmail.com
