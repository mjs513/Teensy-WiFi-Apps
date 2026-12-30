#ifdef defined(ARDUINO_ESP32C3_DEV)
  #pragma message "Found: ARDUINO ESP32C3 is defined!"
#endif
#ifdef ARDUINO_XIAO_ESP32C5
  #pragma message "Found: ARDUINO ESP32C5 is defined!"
#endif
#ifdef ARDUINO_XIAO_ESP32C6
  #pragma message "Found: ARDUINO ESP32C6 is defined!"
#endif

#include "Arduino.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include "Secrets.h"
#include "driver/gpio.h"

#if defined(ARDUINO_ESP32C3_DEV)
#define RX2 20  // Connect to Teensy 4.1 TX
#define TX2 21  // Connect to Teensy 4.1 RX
#elif defined(ARDUINO_XIAO_ESP32C5)
#define serialPort Serial1
#define RX2 D2  //Serial5 TX on T4.1 -12
#define TX2 D1   // Serial5 RX on T4.1 -8
#elif defined(ARDUINO_XIAO_ESP32C6)
#define RX2 1  //Serial5 TX on T4.1
#define TX2 2  // Serial5 RX on T4.1
#endif

// -------------------------------------------------------------------
// Wi-Fi Credentials & Hardware Pins
// -------------------------------------------------------------------
const char* ssid     = SSID;
const char* password = PASSWORD;

WiFiClient client;
JsonDocument doc;

// -------------------------------------------------------------------
// API Endpoint Configuration
// -------------------------------------------------------------------
const char* server               = "api.open-meteo.com";
const char* geocoding_api_server = "geocoding-api.open-meteo.com";
const char* air_quality_server   = "air-quality-api.open-meteo.com";
const int   port                 = 80;

// Dynamic Location Parameters (Updated dynamically via Geocoding)
String weather_city      = "New York";
float  weather_latitude  = 40.7128;
float  weather_longitude = -74.0060;
String weather_time_zone = "America/New_York";

// -------------------------------------------------------------------
// State Machine Definitions
// -------------------------------------------------------------------
enum AppState {
  IDLE,
  FETCH_CITY,
  FETCH_CURRENT,
  FETCH_HOURLY,
  FETCH_DAILY,
  FETCH_AIR_QUALITY
};

AppState currentState = IDLE;

// Forward Declarations
bool sendMapCityRequest();
bool sendCurrentRequest();
bool sendHourlyRequest();
bool sendDailyRequest();
bool sendAirQualityRequest();
bool processIncomingStream(const char* typeLabel);

// -------------------------------------------------------------------
// Helper to Construct Exact URL Query Strings
// -------------------------------------------------------------------
String buildQueryString(const char *basePath, JsonDocument &params) {
  String query = String(basePath);
  bool first = true;

  JsonObject obj = params.as<JsonObject>();
  for (JsonPair kv : obj) {
    query += first ? '?' : '&';
    first = false;

    query += kv.key().c_str();
    query += '=';

    if (kv.value().is<JsonArray>()) {
      bool firstElement = true;
      for (JsonVariant val : kv.value().as<JsonArray>()) {
        if (!firstElement) query += ',';
        query += val.as<String>();
        firstElement = false;
      }
    } else {
      query += kv.value().as<String>();
    }
  }
  return query;
}

// -------------------------------------------------------------------
// Request Builders
// -------------------------------------------------------------------
bool sendMapCityRequest() {
  client.stop();
  if (!client.connect(geocoding_api_server, port)) return false;

  JsonDocument params;
  params["name"] = weather_city;
  params["count"] = 1;

  String resource = buildQueryString("/v1/search", params);
  Serial.print("Geocoding Query: ");
  Serial.println(resource);  
  
  client.print("GET ");
  client.print(resource.c_str());
  client.print(" HTTP/1.0\r\nHost: geocoding-api.open-meteo.com\r\nUser-Agent: ESP32-C3\r\nConnection: close\r\n\r\n");
  return true;
}

bool sendCurrentRequest() {
  client.stop();
  if (!client.connect(server, port)) return false;

  JsonDocument params;
  params["latitude"] = weather_latitude;
  params["longitude"] = weather_longitude;

  JsonArray current = params["current"].to<JsonArray>();
  current.add("temperature_2m");
  current.add("wind_speed_10m");
  current.add("wind_direction_10m");
  current.add("weather_code");
  current.add("surface_pressure");
  current.add("rain");
  current.add("snowfall");
  current.add("precipitation");

  params["timezone"] = weather_time_zone;
  params["wind_speed_unit"] = "mph";
  params["temperature_unit"] = "fahrenheit";
  params["precipitation_unit"] = "inch";

  String resource = buildQueryString("/v1/forecast", params);

  client.print("GET ");
  client.print(resource.c_str());
  client.print(" HTTP/1.0\r\nHost: api.open-meteo.com\r\nUser-Agent: ESP32-C3\r\nConnection: close\r\n\r\n");
  return true;
}

bool sendHourlyRequest() {
  client.stop();
  if (!client.connect(server, port)) return false;

  JsonDocument params;
  params["latitude"] = weather_latitude;
  params["longitude"] = weather_longitude;

  JsonArray hourly = params["hourly"].to<JsonArray>();
  hourly.add("temperature_2m");
  hourly.add("precipitation_probability");
  hourly.add("precipitation");
  hourly.add("rain");
  hourly.add("snowfall");
  hourly.add("pressure_msl");
  hourly.add("wind_speed_10m");

  params["timezone"] = weather_time_zone;
  params["forecast_days"] = 1;
  params["wind_speed_unit"] = "mph";
  params["temperature_unit"] = "fahrenheit";
  params["precipitation_unit"] = "inch";

  String resource = buildQueryString("/v1/forecast", params);

  client.print("GET ");
  client.print(resource.c_str());
  client.print(" HTTP/1.0\r\nHost: api.open-meteo.com\r\nUser-Agent: ESP32-C3\r\nConnection: close\r\n\r\n");
  return true;
}

bool sendDailyRequest() {
  client.stop();
  if (!client.connect(server, port)) return false;

  JsonDocument params;
  params["latitude"] = weather_latitude;
  params["longitude"] = weather_longitude;

  JsonArray daily = params["daily"].to<JsonArray>();
  daily.add("temperature_2m_max");
  daily.add("temperature_2m_min");
  daily.add("snowfall_sum");
  daily.add("precipitation_probability_max");
  daily.add("weather_code");
  daily.add("wind_speed_10m_max");
  daily.add("wind_gusts_10m_max");
  daily.add("wind_direction_10m_dominant");
  daily.add("rain_sum");
  daily.add("precipitation_sum");
  daily.add("sunrise");
  daily.add("sunset");
  daily.add("relative_humidity_2m_mean");
  daily.add("cloud_cover_mean");
    
  params["timezone"] = weather_time_zone;
  params["wind_speed_unit"] = "mph";
  params["temperature_unit"] = "fahrenheit";
  params["precipitation_unit"] = "inch";

  String resource = buildQueryString("/v1/forecast", params);

  client.print("GET ");
  client.print(resource.c_str());
  client.print(" HTTP/1.0\r\nHost: api.open-meteo.com\r\nUser-Agent: ESP32-C3\r\nConnection: close\r\n\r\n");
  return true;
}

bool sendAirQualityRequest() {
  client.stop();
  if (!client.connect(air_quality_server, port)) return false;

  JsonDocument params;
  params["latitude"] = weather_latitude;
  params["longitude"] = weather_longitude;

  JsonArray current = params["current"].to<JsonArray>();
  current.add("us_aqi");
  current.add("pm2_5");
  current.add("pm10");

  params["timezone"] = weather_time_zone;

  String resource = buildQueryString("/v1/air-quality", params);  

  client.print("GET ");
  client.print(resource.c_str());
  client.print(" HTTP/1.0\r\nHost: air-quality-api.open-meteo.com\r\nUser-Agent: ESP32-C3\r\nConnection: close\r\n\r\n");
  return true;
}

// -------------------------------------------------------------------
// Stream Processor & Data Emitter
// -------------------------------------------------------------------
#if 0
bool processIncomingStream(const char* typeLabel) {
  if (!client.connected() && client.available() == 0) {
    return true; 
  }

  // Wait briefly for network buffer to fill
  uint32_t timeout = millis();
  while (client.available() == 0 && (millis() - timeout < 2000)) {
    delay(10);
  }

  // Find end of HTTP headers (\r\n\r\n)
  if (client.find("\r\n\r\n")) {
    String payload = "";
    payload.reserve(10*1024); // Pre-allocate heap to avoid fragmentation

    uint32_t start = millis();
    while ((client.connected() || client.available()) && (millis() - start < 10000)) {
      while (client.available()) {
        payload += (char)client.read();
      }
    }

    // Extract dynamic coordinates internally if this was a geocoding lookup
    if (strcmp(typeLabel, "CITY") == 0) {
      doc.clear();
      DeserializationError err = deserializeJson(doc, payload);
      if (!err && doc["results"][0].containsKey("latitude")) {
        weather_latitude  = doc["results"][0]["latitude"].as<float>();
        weather_longitude = doc["results"][0]["longitude"].as<float>();
        
        if (doc["results"][0].containsKey("timezone")) {
          weather_time_zone = doc["results"][0]["timezone"].as<String>();
        }

        Serial.printf("[ESP32 Geo Update] Lat: %.4f, Lon: %.4f, TZ: %s\n", 
                      weather_latitude, weather_longitude, weather_time_zone.c_str());
      } else {
        Serial.println("[ESP32 Geo Error] Failed to extract coordinates from payload!");
      }
    }

    // Send formatted raw response to Teensy 4.1 over serialPort
    Serial1.print("JSON:");
    Serial1.print(typeLabel);
    Serial1.print(":");
    Serial1.println(payload);

    client.stop();
    return true;
  }

  client.stop();
  return false;
}
#else
bool processIncomingStream(const char* typeLabel) {

  if (!client.connected() && client.available() == 0) {
    return true;
  }

  // Wait briefly for incoming HTTP data
  uint32_t timeout = millis();

  while (client.available() == 0 &&
         (millis() - timeout < 2000)) {
    delay(10);
  }

  // Find end of HTTP headers (\r\n\r\n)
  if (client.find("\r\n\r\n")) {

    #define JSON_BUFFER_SIZE (10 * 1024)

    char* json_buffer = (char*)malloc(JSON_BUFFER_SIZE);

    if (json_buffer == nullptr) {
      Serial.println("[ESP32] JSON buffer allocation failed!");
      client.stop();
      return false;
    }

    int bracket_level = 0;
    size_t buffer_index = 0;

    bool json_started = false;
    bool json_complete = false;
    bool buffer_overflow = false;
    bool in_string = false;
    bool escaped = false;

    // Wait for initial payload bytes
    uint32_t start = millis();

    while (client.available() == 0 &&
           (millis() - start < 1500)) {
      delay(10);
    }

    // Read JSON payload
    uint32_t overall_start = millis();

    while (millis() - overall_start < 10000) {

      while (client.available() > 0) {

        char c = client.read();

        // Check buffer capacity
        if (buffer_index >= JSON_BUFFER_SIZE) {
          buffer_overflow = true;
          break;
        }

        json_buffer[buffer_index++] = c;

        // Track JSON structure, ignoring braces inside strings
        if (in_string) {
          if (escaped) {
            escaped = false;
          }
          else if (c == '\\') {
            escaped = true;
          }
          else if (c == '"') {
            in_string = false;
          }
        }
        else {
          if (c == '"') {
            in_string = true;
          }
          else if (c == '{') {
            bracket_level++;
            json_started = true;
          }
          else if (c == '}') {
            bracket_level--;

            if (json_started && bracket_level == 0) {
              json_complete = true;
              break;
            }
          }
        }
      }

      if (json_complete || buffer_overflow) {
        break;
      }

      // Wait for additional incoming bytes
      start = millis();

      while (client.available() == 0 &&
             client.connected() &&
             (millis() - start < 1000)) {
        delay(10);
      }

      if (client.available() == 0) {
        break;
      }
    }

    Serial.printf(
      "[ESP32] JSON bytes: %u, bracket level: %d\n",
      (unsigned int)buffer_index,
      bracket_level
    );

    if (buffer_overflow) {
      Serial.println("[ESP32] JSON buffer overflow!");
      free(json_buffer);
      client.stop();
      return false;
    }

    if (!json_complete) {
      Serial.println("[ESP32] Incomplete JSON response!");
      free(json_buffer);
      client.stop();
      return false;
    }

    // Parse geocoding response when requested
    if (strcmp(typeLabel, "CITY") == 0) {

      doc.clear();

      DeserializationError err =
          deserializeJson(doc, json_buffer, buffer_index);

      if (!err && doc["results"][0].containsKey("latitude")) {

        weather_latitude =
            doc["results"][0]["latitude"].as<float>();

        weather_longitude =
            doc["results"][0]["longitude"].as<float>();

        if (doc["results"][0].containsKey("timezone")) {
          weather_time_zone =
              doc["results"][0]["timezone"].as<String>();
        }

        Serial.printf(
          "[ESP32 Geo Update] Lat: %.4f, Lon: %.4f, TZ: %s\n",
          weather_latitude,
          weather_longitude,
          weather_time_zone.c_str()
        );

      }
      else {
        Serial.println(
          "[ESP32 Geo Error] Failed to extract coordinates!"
        );
      }
    }

    // Forward original JSON payload to Teensy 4.1
    Serial1.print("JSON:");
    Serial1.print(typeLabel);
    Serial1.print(":");

    // Write exact payload length without requiring null termination
    Serial1.write(
      (const uint8_t*)json_buffer,
      buffer_index
    );

    Serial1.println();

    // Release buffer
    free(json_buffer);

    client.stop();
    return true;
  }

  client.stop();
  return false;
}
#endif
// -------------------------------------------------------------------
// Arduino Setup
// -------------------------------------------------------------------
void setup() {
#if defined(ARDUINO_XIAO_ESP32C5)
// Disconnect unused I/O to avoid possible conflicts
  gpio_reset_pin((gpio_num_t)D0);
  //gpio_reset_pin((gpio_num_t)D1);  //TX
  //gpio_reset_pin((gpio_num_t)D2);  //RX
  gpio_reset_pin((gpio_num_t)D3);
  gpio_reset_pin((gpio_num_t)D4);
  gpio_reset_pin((gpio_num_t)D5);
  gpio_reset_pin((gpio_num_t)D6);
  gpio_reset_pin((gpio_num_t)D7);  //Serial5
  gpio_reset_pin((gpio_num_t)D8);  //Serial5
  gpio_reset_pin((gpio_num_t)D9);
  gpio_reset_pin((gpio_num_t)D10);
#elif defined(ARDUINO_XIAO_ESP32C6)
  gpio_reset_pin((gpio_num_t)D0);
  //gpio_reset_pin((gpio_num_t)D1);
  //gpio_reset_pin((gpio_num_t)D2);
  gpio_reset_pin((gpio_num_t)D3);
  gpio_reset_pin((gpio_num_t)D4);
  gpio_reset_pin((gpio_num_t)D5);
  gpio_reset_pin((gpio_num_t)D6);
  gpio_reset_pin((gpio_num_t)D7);  //Serial5
  gpio_reset_pin((gpio_num_t)D8);  //Serial5
#endif

  Serial.begin(115200);                        // USB Serial Monitor
  Serial1.begin(4000000, SERIAL_8N1, RX2, TX2); // Hardware UART to Teensy 4.1

  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  // Perform handshake with Teensy 4.1
  while (true) {
    if (Serial1.available()) {
      char cmd = Serial1.read();
      if (cmd == '?') {
        Serial1.print("Y\n");
        Serial.println("Teensy Handshake Complete!");
        break;
      }
    }
  }
}

// -------------------------------------------------------------------
// Arduino Loop (State Machine Execution)
// -------------------------------------------------------------------
void loop() {
  // 1. Process Incoming Commands from Teensy 4.1
  if (Serial1.available()) {
    String commandLine = Serial1.readStringUntil('\n');
    commandLine.trim();

    if (commandLine.startsWith("CMD:CITY:")) {
      weather_city = commandLine.substring(9);
      weather_city.replace(' ', '+'); // URL safety
      if (sendMapCityRequest()) {
        currentState = FETCH_CITY;
      } else {
        Serial1.println("ERR:CONN_FAILED");
      }
    } 
    else if (commandLine == "CMD:CURRENT") {
      if (sendCurrentRequest()) currentState = FETCH_CURRENT;
      else Serial1.println("ERR:CONN_FAILED");
    } 
    else if (commandLine == "CMD:HOURLY") {
      if (sendHourlyRequest()) currentState = FETCH_HOURLY;
      else Serial1.println("ERR:CONN_FAILED");
    } 
    else if (commandLine == "CMD:DAILY") {
      if (sendDailyRequest()) currentState = FETCH_DAILY;
      else Serial1.println("ERR:CONN_FAILED");
    } 
    else if (commandLine == "CMD:AQI") {
      if (sendAirQualityRequest()) currentState = FETCH_AIR_QUALITY;
      else Serial1.println("ERR:CONN_FAILED");
    }
    else if (commandLine == "CMD:ESPRESTART") {
      Serial.println("ESP RESTART");
      ESP.restart();
    }
  }

  // 2. State-Based Stream Processing
  switch (currentState) {
    case FETCH_CITY:
      if (processIncomingStream("CITY")) currentState = IDLE;
      break;

    case FETCH_CURRENT:
      if (processIncomingStream("CURRENT")) currentState = IDLE;
      break;

    case FETCH_HOURLY:
      if (processIncomingStream("HOURLY")) currentState = IDLE;
      break;

    case FETCH_DAILY:
      if (processIncomingStream("DAILY")) currentState = IDLE;
      break;

    case FETCH_AIR_QUALITY:
      if (processIncomingStream("AQI")) currentState = IDLE;
      break;

    case IDLE:
    default:
      break;
  }
}