#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==========================================
// CONFIGURATION & CONSTANTS
// ==========================================

// Wi-Fi and MQTT Settings
const char* WIFI_SSID         = "Wokwi-GUEST"; // Default Wokwi Wi-Fi
const char* WIFI_PASSWORD     = "";
const char* MQTT_SERVER       = "broker.hivemq.com"; // Public test broker
const int   MQTT_PORT         = 1883;
const char* MQTT_TOPIC_PUB    = "plant/monitor/data";
const char* MQTT_CLIENT_ID    = "ESP32_PlantMonitor_Client";

// Hardware Pins
#define DHT_PIN               15
#define MOISTURE_PIN          34
#define LED_PIN               2
#define BUZZER_PIN            4

// Sensor Types
#define DHT_TYPE              DHT22
#define SCREEN_WIDTH          128
#define SCREEN_HEIGHT         64
#define OLED_RESET            -1

// Thresholds
const int MOISTURE_WARNING_THRESHOLD  = 30; // Percentage (%)
const int MOISTURE_CRITICAL_THRESHOLD = 15; // Percentage (%)

// Non-blocking Timing Intervals (milliseconds)
const unsigned long DHT_INTERVAL      = 2000;
const unsigned long DISPLAY_INTERVAL  = 1000;
const unsigned long MQTT_INTERVAL     = 5000;
const unsigned long BUZZER_INTERVAL   = 250; 

// ==========================================
// GLOBAL INSTANCES & VARIABLES
// ==========================================

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Sensor Data Global Cache
float temperature = 0.0;
float humidity = 0.0;
int moisturePercent = 0;

// Timer Tracking Variables
unsigned long lastDhtRead     = 0;
unsigned long lastDisplayUpdate= 0;
unsigned long lastMqttPublish = 0;
unsigned long lastBuzzerToggle = 0;

// State Variables
bool buzzerState = false;

// ==========================================
// FUNCTION DECLARATIONS
// ==========================================

void setupSystem();
void connectWiFi();
void connectMQTT();
void readSensors();
void updateDisplay();
void handleAlarm();
void publishMQTT();

// ==========================================
// MAIN ARDUINO CORE FUNCTIONS
// ==========================================

void setup() {
  Serial.begin(115200);
  setupSystem();
  connectWiFi();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
}

void loop() {
  // Maintain network connections cleanly
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  if (!mqttClient.connected()) {
    connectMQTT();
  }
  mqttClient.loop();

  unsigned long currentMillis = millis();

  // Task 1: Read DHT22 Sensor (Every 2 seconds)
  if (currentMillis - lastDhtRead >= DHT_INTERVAL) {
    lastDhtRead = currentMillis;
    readSensors();
  }

  // Task 2: Handle Alarm & Actuators (Continuous evaluation, timed beeping)
  handleAlarm();

  // Task 3: Update OLED Display (Every 1 second)
  if (currentMillis - lastDisplayUpdate >= DISPLAY_INTERVAL) {
    lastDisplayUpdate = currentMillis;
    updateDisplay();
  }

  // Task 4: Publish JSON to MQTT (Every 5 seconds)
  if (currentMillis - lastMqttPublish >= MQTT_INTERVAL) {
    lastMqttPublish = currentMillis;
    publishMQTT();
  }
}

// ==========================================
// SYSTEM INITIALIZATION
// ==========================================

void setupSystem() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();

  // Initialize I2C OLED (Address 0x3C is standard for SSD1306)
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Halt execution if display is not found
  }
  
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("System Initializing...");
  display.display();
}

// ==========================================
// NETWORKING FUNCTIONS
// ==========================================

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500); // Acceptable block during initial startup boot phase
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (mqttClient.connect(MQTT_CLIENT_ID)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" trying again in 5 seconds");
      delay(5000); 
    }
  }
}

// ==========================================
// CORE SUBSYSTEM LOGIC
// ==========================================

void readSensors() {
  // Read DHT values
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  // Validate sensor readings
  if (!isnan(t) && !isnan(h)) {
    temperature = t;
    humidity = h;
  } else {
    Serial.println("Failed to read from DHT sensor!");
  }

  // Read analog moisture sensor value (ESP32 ADC is 12-bit: 0 - 4095)
  int rawMoisture = analogRead(MOISTURE_PIN);
  
  // Map value to percentage (0V/0 = 0% dry soil, 3.3V/4095 = 100% fully wet soil)
  moisturePercent = map(rawMoisture, 0, 4095, 0, 100);

  // Debug Serial Prints
  Serial.printf("Temp: %.1f°C | Hum: %.1f%% | Moisture: %d%%\n", temperature, humidity, moisturePercent);
}

void handleAlarm() {
  unsigned long currentMillis = millis();

  // Logic 1: Warning Level (LED alert)
  if (moisturePercent < MOISTURE_WARNING_THRESHOLD) {
    digitalWrite(LED_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
  }

  // Logic 2: Critical Level (Non-blocking Piezo Buzzer Beep)
  if (moisturePercent < MOISTURE_CRITICAL_THRESHOLD) {
    if (currentMillis - lastBuzzerToggle >= BUZZER_INTERVAL) {
      lastBuzzerToggle = currentMillis;
      buzzerState = !buzzerState;
      digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
    }
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerState = false;
  }
}

void updateDisplay() {
  display.clearDisplay();
  
  // Header Text
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("--- SMART PLANT ---");

  // Metrics Display
  display.setCursor(0, 16);
  display.printf("Temp:     %.1f C", temperature);
  
  display.setCursor(0, 28);
  display.printf("Humidity: %.1f %%", humidity);
  
  display.setCursor(0, 40);
  display.printf("Moisture: %d %%", moisturePercent);

  // Dynamic Status Bar
  display.setCursor(0, 56);
  if (moisturePercent < MOISTURE_CRITICAL_THRESHOLD) {
    display.print("STATUS: CRITICAL DRY");
  } else if (moisturePercent < MOISTURE_WARNING_THRESHOLD) {
    display.print("STATUS: NEED WATER");
  } else {
    display.print("STATUS: HEALTHY");
  }

  display.display();
}

void publishMQTT() {
  // Construct a standard JSON string payload
  char jsonBuffer[128];
  snprintf(jsonBuffer, sizeof(jsonBuffer), 
           "{\"temperature\":%.2f,\"humidity\":%.2f,\"moisture\":%d}", 
           temperature, humidity, moisturePercent);
  
  Serial.print("Publishing payload: ");
  Serial.println(jsonBuffer);
  
  mqttClient.publish(MQTT_TOPIC_PUB, jsonBuffer);
}