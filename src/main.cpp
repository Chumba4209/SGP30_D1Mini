#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_SGP30.h>

// WiFi 
const char* ssid = "Lukrasta";
const char* password = "Cycy12345";

// Flask Server 
String serverURL = "http://192.168.100.4:5000/api/sgp30";

// OLED 
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// SGP30 
Adafruit_SGP30 sgp30;

void setup() {
  Serial.begin(115200);

  // I2C for D1 Mini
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

  // SGP30
  if (!sgp30.begin()) {
    Serial.println("SGP30 not found!");
    while (1);
  }

  Serial.print("SGP30 serial #: ");
  Serial.print(sgp30.serialnumber[0], HEX);
  Serial.print(sgp30.serialnumber[1], HEX);
  Serial.println(sgp30.serialnumber[2], HEX);
}

void loop() {

  if (sgp30.IAQmeasure()) {

    uint16_t eCO2 = sgp30.eCO2;
    uint16_t TVOC = sgp30.TVOC;

    // -------- Serial --------
    Serial.printf("eCO2: %d ppm | TVOC: %d ppb\n", eCO2, TVOC);

    // -------- OLED --------
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("SGP30");

    display.setCursor(0, 20);
    display.printf("eCO2: %d ppm", eCO2);

    display.setCursor(0, 40);
    display.printf("TVOC: %d ppb", TVOC);

    display.display();

    // Send to MongoDB 
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      WiFiClient client;

      http.begin(client, serverURL);
      http.addHeader("Content-Type", "application/json");

      String jsonData = "{"
                        "\"eCO2\":" + String(eCO2) +
                        ",\"TVOC\":" + String(TVOC) +
                        "}";

      int httpResponseCode = http.POST(jsonData);

      Serial.print("Server response: ");
      Serial.println(httpResponseCode);

      if (httpResponseCode > 0) {
        Serial.println(http.getString());
      }

      http.end();
    }
  } else {
    Serial.println("SGP30 measurement failed");
  }

  delay(3000);
}
