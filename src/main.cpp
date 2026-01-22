#include <Arduino.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Ping.h>

// DHT11 sensor
#define DHTPIN 4      // Digital pin connected to DHT11 sensor
#define DHTTYPE DHT22 // Define sensor type in DHT library
DHT_Unified dht(DHTPIN, DHTTYPE);
uint32_t delayMS;

// Soil sensor
#define sensorPin 36
int soil_sensor, output_value;
int soilMoistureValue = 0;
int soilmoisturepercent = 0;
const int AirValue = 2500;   // Replace with your calibrated value
const int WaterValue = 800;  // Replace with your calibrated value
float output_value_pct;

// WiFi info
#define WIFI_NETWORK "" // SSID
#define WIFI_PASSWORD ""
#define WIFI_TIMEOUT_MS 20000 // 20 ms
#define PING_INTERVAL_MS 30000 // Ping every 30 seconds
#define GATEWAY_IP "" // Replace with your gateway IP

// IFTTT setup
String key = "some_password"; // key
String event_name = "some_name_in_external_db";

void connectToWiFi()
{
  Serial.print("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NETWORK, WIFI_PASSWORD);

    unsigned long startAttemptTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < WIFI_TIMEOUT_MS)
  {
    Serial.print(".");
    delay(100);
  }
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Failed!");
        // A restart can be added here if needed
  }
  else
  {
    Serial.println(" ");
    Serial.print("Connected to WiFi with IP: ");
    Serial.println(WiFi.localIP());
  }
}

bool pingGateway()
{
  bool success = Ping.ping(GATEWAY_IP, 3); // Ping gateway 3 times
  if (success)
  {
    Serial.println("Gateway ping successful");
    return true;
  }
  else
  {
    Serial.println("Gateway ping failed");
    return false;
  }
}
void IFFT_notification(float moisture, int humidity, float temp)
{
  HTTPClient http;
  http.begin("https://somwsite.com?e=" + event_name + "&k=" + key + "&v1=" + moisture + "&v2=" + humidity + "&v3=" + temp + "");
  http.GET();
  http.end();
  Serial.println("Notification sent!");
}

void sensors()
{
  float temp;
  int hum;

  sensors_event_t event;
  soilMoistureValue = analogRead(sensorPin);

  if (soilMoistureValue < WaterValue) {
    soilMoistureValue = WaterValue;
  } else if (soilMoistureValue > AirValue) {
    soilMoistureValue = AirValue;
  }

  Serial.println(soilMoistureValue);
  soilmoisturepercent = map(soilMoistureValue, AirValue, WaterValue, 0, 100);

  Serial.print(F("Soil Moisture: "));
  Serial.print(soilmoisturepercent);
  Serial.println(F("%"));

  dht.temperature().getEvent(&event);
  if (isnan(event.temperature))
  {
    Serial.println(F("Error reading temperature!"));
  }
  else
  {
    Serial.print(F("Temperature: "));
    Serial.print(event.temperature);
    Serial.println(F("°C"));
  }
  temp = event.temperature;

  dht.humidity().getEvent(&event);
  if (isnan(event.relative_humidity))
  {
    Serial.println(F("Error reading humidity!"));
  }
  else
  {
    Serial.print(F("Humidity: "));
    Serial.print(event.relative_humidity);
    Serial.println(F("%"));
  }
  hum = event.relative_humidity;
  Serial.println("");

  IFFT_notification(soilmoisturepercent, hum, temp);
}

void setup()
{
  // Initialize serial monitor
  Serial.begin(9600);

  // Initialize WiFi
  connectToWiFi();

  // Initialize DHT11 sensor
  dht.begin();
  Serial.println(F("DHT11 - Temperature and humidity sensor"));
  sensor_t sensor;
  dht.temperature().getSensor(&sensor);
  dht.humidity().getSensor(&sensor);

  // Initialize soil sensor
  pinMode(sensorPin, INPUT);

  // Set delay
  delayMS = sensor.min_delay / 100;
}

void loop()
{
  static unsigned long lastPingTime = 0;
  unsigned long currentTime = millis();

  // Check connectivity every PING_INTERVAL_MS
  if (currentTime - lastPingTime >= PING_INTERVAL_MS)
  {
    if (!pingGateway())
    {
      connectToWiFi();
    }
    lastPingTime = currentTime;
  }

  // Existing sensor reading and notification
  delay(10000);
  sensors();
  delay(50000);
}