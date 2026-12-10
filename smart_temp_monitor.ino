/*
 * Project: Smart Temperature Monitoring & Threshold Alert System
 * Microcontroller: ESP32 DevKit V1
 * Protocols Used: I2C (OLED Display), UART (Serial Telemetry), Digital Single-Wire (DHT22)
 * Features: Non-blocking timing, Hysteresis alert logic, External GPIO Interrupt with debounce
 */

#include <Wire.h>               // Library for I2C communication protocol
#include <Adafruit_GFX.h>       // Core graphics library for OLED display
#include <Adafruit_SSD1306.h>   // Driver library for SSD1306 I2C OLED
#include <DHT.h>                // Driver library for DHT temperature sensor

// Pin Definitions
#define DHTPIN 4                // Digital pin connected to DHT22 data pin
#define DHTTYPE DHT22           // Define sensor model as DHT22
#define BUZZER_PIN 25           // GPIO pin connected to Active Buzzer
#define LED_PIN 26              // GPIO pin connected to Red Alert LED
#define BTN_PIN 14              // GPIO pin connected to Threshold Push Button

// OLED Display Dimensions (128x64 pixels)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Initialize OLED object on I2C bus (-1 indicates no dedicated reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Initialize DHT sensor object
DHT dht(DHTPIN, DHTTYPE);

// Global Variables (volatile used for variables modified inside ISR)
volatile float thresholdTemp = 35.0;        // Initial alert threshold in Celsius
volatile unsigned long lastInterruptTime = 0; // Timestamp for button debouncing
bool alertState = false;                    // Tracks current alarm state
unsigned long lastReadTime = 0;             // Timestamp for non-blocking sensor polling

// Interrupt Service Routine (ISR): Executes immediately when push button is pressed
void IRAM_ATTR adjustThreshold() {
  // 250ms software debounce check to ignore mechanical switch bounce
  if (millis() - lastInterruptTime > 250) {
    thresholdTemp += 2.0;                   // Increase threshold by 2.0 C
    if (thresholdTemp > 45.0) {
      thresholdTemp = 25.0;                 // Wrap around to 25.0 C if above 45.0 C
    }
    lastInterruptTime = millis();           // Update last valid press timestamp
  }
}

void setup() {
  // Initialize UART serial communication at 115200 baud rate for telemetry logs
  Serial.begin(115200);

  // Initialize I2C bus with SDA on GPIO 21 and SCL on GPIO 22
  Wire.begin(21, 22);

  // Configure alert output pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  // Configure push button with internal pull-up resistor and attach falling-edge interrupt
  pinMode(BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), adjustThreshold, FALLING);

  // Start DHT22 sensor
  dht.begin();

  // Initialize SSD1306 OLED display at I2C slave address 0x3C
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("ERROR: SSD1306 OLED I2C initialization failed!");
    while (1); // Halt execution if display hardware is not detected
  }

  // Clear display buffer and set default text color
  display.clearDisplay();
  display.setTextColor(WHITE);
  Serial.println("System Initialized: Smart Temperature Monitor Ready.");
}

void loop() {
  // Non-blocking 1000ms (1 second) sampling interval using millis()
  if (millis() - lastReadTime >= 1000) {
    lastReadTime = millis();

    // Read temperature in Celsius from sensor
    float currentTemp = dht.readTemperature();

    // Validate sensor reading to prevent NaN (Not-a-Number) errors
    if (isnan(currentTemp)) {
      Serial.println("WARNING: Failed to read from temperature sensor!");
      return;
    }

    // Hysteresis Control Logic:
    // Turns ON alert when temp >= threshold; turns OFF only when temp drops 1.5 C below threshold
    if (currentTemp >= thresholdTemp && !alertState) {
      alertState = true;
      digitalWrite(BUZZER_PIN, HIGH); // Activate audio alarm
      digitalWrite(LED_PIN, HIGH);    // Activate visual LED indicator
    } 
    else if (currentTemp <= (thresholdTemp - 1.5) && alertState) {
      alertState = false;
      digitalWrite(BUZZER_PIN, LOW);  // Deactivate audio alarm
      digitalWrite(LED_PIN, LOW);     // Deactivate visual LED indicator
    }

    // Update I2C OLED Display with real-time telemetry
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("SMART TEMP MONITOR");
    display.drawLine(0, 10, 128, 10, WHITE); // Header divider line

    // Display large temperature value
    display.setTextSize(2);
    display.setCursor(0, 18);
    display.print(currentTemp, 1);
    display.println(" C");

    // Display active threshold setting
    display.setTextSize(1);
    display.setCursor(0, 42);
    display.print("Threshold: ");
    display.print(thresholdTemp, 1);
    display.println(" C");

    // Display current system status
    display.setCursor(0, 54);
    display.print("Status: ");
    display.println(alertState ? "!! HIGH TEMP !!" : "NORMAL");
    display.display(); // Push buffer data over I2C to OLED screen

    // Transmit formatted telemetry log over UART Serial Monitor
    Serial.printf("Temp: %.1f C | Threshold: %.1f C | Status: %s\n",
                  currentTemp, thresholdTemp, alertState ? "ALERT TRIGGERED" : "NORMAL");
  }
}
