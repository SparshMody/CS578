// ESP32 + US-100: VCC to 3V3, Trig to GPIO5, Echo to GPIO18.
// Remove the sensor's mode jumper. Serial Monitor: 115200 baud.
#include <WiFi.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include "local_config.h"

const char* BIN_ID = "bin-1";
const char* BIN_LOCATION = "Lab hallway";
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int LED_PIN = 2;
const int SAMPLE_COUNT = 5;
const int CONFIRM_COUNT = 3;
const float DEFAULT_EMPTY_CM = 60.0;
const float DEFAULT_FULL_CM = 8.0;
const char* LEVEL_NAMES[] = {"25%", "50%", "75%", "Full"};

Preferences settings;
float emptyCm = DEFAULT_EMPTY_CM;
float fullCm = DEFAULT_FULL_CM;
float distanceCm = -1;
float fillPercent = -1;
float validRatio = 0;
int level = 0;
int nextLevel = -1;
int sameCount = 0;
unsigned long lastMeasure = 0;
unsigned long lastSend = 0;
unsigned long lastWifiAttempt = 0;
unsigned long sequence = 0;

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  float distance = duration * 0.0343f / 2;
  if (duration == 0 || distance < 2 || distance > 400) return -1;
  return distance;
}

float readAverageDistance() {
  float total = 0;
  int validCount = 0;
  for (int i = 0; i < SAMPLE_COUNT; i++) {
    float distance = readDistance();
    if (distance > 0) {
      total += distance;
      validCount++;
    }
    delay(60);
  }
  validRatio = float(validCount) / SAMPLE_COUNT;
  if (validCount < 3) return -1;
  return total / validCount;
}

float calculateFill(float distance) {
  float percent = (emptyCm - distance) / (emptyCm - fullCm) * 100;
  return constrain(percent, 0.0f, 100.0f);
}

int getLevel(float percent) {
  if (percent < 37.5) return 0;
  if (percent < 62.5) return 1;
  if (percent < 87.5) return 2;
  return 3;
}

void resetReading() {
  distanceCm = -1;
  fillPercent = -1;
  nextLevel = -1;
  sameCount = 0;
  digitalWrite(LED_PIN, LOW);
}

void measureBin() {
  distanceCm = readAverageDistance();
  if (distanceCm < 0) {
    resetReading();
    Serial.println("No valid reading");
    return;
  }
  fillPercent = calculateFill(distanceCm);
  int measuredLevel = getLevel(fillPercent);
  if (measuredLevel == nextLevel) {
    if (sameCount < CONFIRM_COUNT) sameCount++;
  } else {
    nextLevel = measuredLevel;
    sameCount = 1;
  }
  if (sameCount >= CONFIRM_COUNT) level = nextLevel;
  digitalWrite(LED_PIN, level == 3 ? HIGH : LOW);
  Serial.printf("CSV,%lu,%.1f,%.1f,%s,%.2f\n", millis(), distanceCm,
                fillPercent, LEVEL_NAMES[level], validRatio);
}

void saveCalibration() {
  settings.begin("smartbin", false);
  settings.putFloat("empty", emptyCm);
  settings.putFloat("full", fullCm);
  settings.end();
  resetReading();
}

void calibrate(char command) {
  Serial.println("Calibrating: keep the surface still.");
  float distance = readAverageDistance();
  resetReading();
  if (distance < 0) {
    Serial.println("Calibration failed: no valid reading.");
    return;
  }
  if (command == 'e') {
    if (distance <= fullCm + 5) {
      Serial.println("Empty distance must exceed full distance by more than 5 cm.");
      return;
    }
    emptyCm = distance;
  } else {
    if (distance < 5 || distance >= emptyCm - 5) {
      Serial.println("Full distance must be at least 5 cm and below empty minus 5 cm.");
      return;
    }
    fullCm = distance;
  }
  saveCalibration();
  Serial.printf("Saved: empty=%.1f cm, full=%.1f cm\n", emptyCm, fullCm);
}

void handleSerial() {
  if (!Serial.available()) return;
  char command = Serial.read();
  if (command == 'e' || command == 'f') {
    calibrate(command);
  } else if (command == 's') {
    Serial.printf("empty=%.1f cm, full=%.1f cm, distance=%.1f cm, fill=%.1f%%\n",
                  emptyCm, fullCm, distanceCm, fillPercent);
    Serial.println(WiFi.status() == WL_CONNECTED ? "Wi-Fi connected" : "Wi-Fi disconnected");
  } else if (command == 'r') {
    emptyCm = DEFAULT_EMPTY_CM;
    fullCm = DEFAULT_FULL_CM;
    saveCalibration();
    Serial.println("Calibration reset to defaults.");
  } else if (command == 'h') {
    Serial.println("e: empty, f: full, s: status, r: reset, h: help");
  }
}

void connectWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiAttempt < 10000) return;
  lastWifiAttempt = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Connecting to Wi-Fi...");
}

String jsonText(String text) {
  text.replace("\\", "\\\\");
  text.replace("\"", "\\\"");
  text.replace("\n", "\\n");
  text.replace("\r", "\\r");
  text.replace("\t", "\\t");
  return "\"" + text + "\"";
}

void sendStatus() {
  // Stop updates on invalid readings so the dashboard can mark old data STALE.
  if (distanceCm < 0 || WiFi.status() != WL_CONNECTED) return;
  String body = "{\"bin_id\":" + jsonText(BIN_ID);
  body += ",\"location\":" + jsonText(BIN_LOCATION);
  body += ",\"seq\":" + String(sequence++);
  body += ",\"uptime_ms\":" + String(millis());
  body += ",\"distance_cm\":" + String(distanceCm, 1);
  body += ",\"fill_pct\":" + String(fillPercent, 1);
  body += ",\"level\":" + jsonText(LEVEL_NAMES[level]);
  body += ",\"empty_cm\":" + String(emptyCm, 1);
  body += ",\"full_cm\":" + String(fullCm, 1);
  body += ",\"valid_ratio\":" + String(validRatio, 2);
  body += ",\"rssi\":" + String(WiFi.RSSI());
  body += ",\"raw_median_cm\":null}";

  HTTPClient http;
  http.setTimeout(3000);
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  int response = http.POST(body);
  http.end();
  if (response != 200) Serial.printf("Send failed: %d\n", response);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  settings.begin("smartbin", true);
  emptyCm = settings.getFloat("empty", DEFAULT_EMPTY_CM);
  fullCm = settings.getFloat("full", DEFAULT_FULL_CM);
  settings.end();
  if (!isfinite(emptyCm) || !isfinite(fullCm) || fullCm < 5 || emptyCm <= fullCm + 5) {
    emptyCm = DEFAULT_EMPTY_CM;
    fullCm = DEFAULT_FULL_CM;
  }
  Serial.println("e: empty, f: full, s: status, r: reset, h: help");
  Serial.println("CSV,ms,average_cm,fill_pct,level,valid_ratio");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttempt = millis();
}

void loop() {
  handleSerial();
  connectWifi();
  if (millis() - lastMeasure >= 1000) {
    lastMeasure = millis();
    measureBin();
  }
  if (millis() - lastSend >= 5000) {
    lastSend = millis();
    sendStatus();
  }
}
