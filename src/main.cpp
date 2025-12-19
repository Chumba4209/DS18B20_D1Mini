#include <Arduino.h>

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -------- WiFi --------
const char* ssid = "Robotics Institute of Kenya";
const char* password = "RObOT1C&#357";

// -------- Flask Server --------
String serverURL = "http://192.168.1.56:5000/api/ds18b20";

// -------- OLED --------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// -------- DS18B20 --------
#define ONE_WIRE_PIN D7   // GPIO13 on D1 Mini
OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);

  // I2C for OLED
  Wire.begin(D2, D1); // SDA, SCL

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("OLED init failed!");
    while (1);
  }
  display.clearDisplay();
  display.display();

  // DS18B20
  sensors.begin();
}

void loop() {

  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);
  float tempF = sensors.toFahrenheit(tempC);

  // -------- Serial --------
  Serial.printf("TempC: %.2f | TempF: %.2f\n", tempC, tempF);

  // -------- OLED --------
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("DS18B20");

  display.setCursor(0, 20);
  display.printf("TempC: %.2f C", tempC);

  display.setCursor(0, 40);
  display.printf("TempF: %.2f F", tempF);

  display.display();

  // -------- Send to MongoDB --------
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    WiFiClient client;

    http.begin(client, serverURL);
    http.addHeader("Content-Type", "application/json");

    String jsonData = "{"
                      "\"tempC\":" + String(tempC) +
                      ",\"tempF\":" + String(tempF) +
                      "}";

    int httpResponseCode = http.POST(jsonData);

    Serial.print("Server response: ");
    Serial.println(httpResponseCode);

    if (httpResponseCode > 0) {
      Serial.println(http.getString());
    }

    http.end();
  }

  delay(3000);
}
