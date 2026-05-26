#include <Arduino.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <WiFi.h>

#include "mqtt_config.h"

// ADXL345 SPI register map.
constexpr uint8_t REG_DEVID = 0x00;
constexpr uint8_t REG_BW_RATE = 0x2C;
constexpr uint8_t REG_POWER_CTL = 0x2D;
constexpr uint8_t REG_DATA_FORMAT = 0x31;
constexpr uint8_t REG_DATAX0 = 0x32;

constexpr uint8_t SPI_READ = 0x80;
constexpr uint8_t SPI_MULTI_BYTE = 0x40;

constexpr float kScaleGPerLsb = 0.0039f;
constexpr unsigned long kSampleIntervalMs = 250;
constexpr unsigned long kReconnectIntervalMs = 5000;

// Pin map: ESP32 / ADXL345 (SPI 4-wire). GND is board GND, not a GPIO.
constexpr int PIN_ADXL_VCC = 13;   // D13 -> ADXL VCC (or use 3V3 for stable power).
constexpr int PIN_ADXL_CS = 12;    // D12 -> ADXL CS.
constexpr int PIN_ADXL_MISO = 26;  // D26 -> ADXL SDO.
constexpr int PIN_ADXL_MOSI = 25;  // D25 -> ADXL SDA (MOSI / SDI).
constexpr int PIN_ADXL_SCK = 33;   // D33 -> ADXL SCL (SCK).
// Optional: D14 -> INT1, D27 -> INT2 (not used in this demo).

SPIClass adxlSpi(VSPI);
SPISettings adxlSpiSettings(5000000, MSBFIRST, SPI_MODE3);

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastWifiAttemptMs = 0;
unsigned long lastMqttAttemptMs = 0;

uint8_t readRegister(uint8_t reg) {
  adxlSpi.beginTransaction(adxlSpiSettings);
  digitalWrite(PIN_ADXL_CS, LOW);
  adxlSpi.transfer(reg | SPI_READ);
  const uint8_t value = adxlSpi.transfer(0x00);
  digitalWrite(PIN_ADXL_CS, HIGH);
  adxlSpi.endTransaction();
  return value;
}

void writeRegister(uint8_t reg, uint8_t value) {
  adxlSpi.beginTransaction(adxlSpiSettings);
  digitalWrite(PIN_ADXL_CS, LOW);
  adxlSpi.transfer(reg);
  adxlSpi.transfer(value);
  digitalWrite(PIN_ADXL_CS, HIGH);
  adxlSpi.endTransaction();
}

void readAccelerationRaw(int16_t& x, int16_t& y, int16_t& z) {
  uint8_t data[6];

  adxlSpi.beginTransaction(adxlSpiSettings);
  digitalWrite(PIN_ADXL_CS, LOW);
  adxlSpi.transfer(REG_DATAX0 | SPI_READ | SPI_MULTI_BYTE);
  for (uint8_t i = 0; i < sizeof(data); ++i) {
    data[i] = adxlSpi.transfer(0x00);
  }
  digitalWrite(PIN_ADXL_CS, HIGH);
  adxlSpi.endTransaction();

  x = static_cast<int16_t>((data[1] << 8) | data[0]);
  y = static_cast<int16_t>((data[3] << 8) | data[2]);
  z = static_cast<int16_t>((data[5] << 8) | data[4]);
}

void setupAdxl345() {
  writeRegister(REG_POWER_CTL, 0x00);   // Standby while configuring.
  writeRegister(REG_DATA_FORMAT, 0x0B); // Full resolution, +/-16 g, SPI 4-wire.
  writeRegister(REG_BW_RATE, 0x0A);     // 100 Hz output data rate.
  writeRegister(REG_POWER_CTL, 0x08);   // Measurement mode.
}

bool mqttAuthEnabled() { return MQTT_USER[0] != '\0'; }

void connectWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.printf("WiFi connecting to %s...\r\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttemptMs = millis();
}

void serviceWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  const unsigned long now = millis();
  if (now - lastWifiAttemptMs < kReconnectIntervalMs) {
    return;
  }

  Serial.println("WiFi reconnecting...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttemptMs = now;
}

void connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) {
    return;
  }

  Serial.printf("MQTT connecting to %s:%u...\r\n", MQTT_BROKER, MQTT_PORT);

  const bool connected = mqttAuthEnabled()
                             ? mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS)
                             : mqttClient.connect(MQTT_CLIENT_ID);

  if (connected) {
    Serial.printf("MQTT connected, publishing to %s\r\n", MQTT_TOPIC);
  } else {
    Serial.printf("MQTT connect failed, rc=%d\r\n", mqttClient.state());
  }

  lastMqttAttemptMs = millis();
}

void serviceMqtt() {
  if (!mqttClient.connected()) {
    const unsigned long now = millis();
    if (now - lastMqttAttemptMs >= kReconnectIntervalMs) {
      connectMqtt();
    }
    return;
  }

  mqttClient.loop();
}

bool publishAcceleration(int16_t rawX, int16_t rawY, int16_t rawZ, float xG, float yG,
                         float zG) {
  if (!mqttClient.connected()) {
    return false;
  }

  char payload[160];
  const int len = snprintf(payload, sizeof(payload),
                           "{\"raw\":{\"x\":%d,\"y\":%d,\"z\":%d},"
                           "\"g\":{\"x\":%.3f,\"y\":%.3f,\"z\":%.3f}}",
                           rawX, rawY, rawZ, xG, yG, zG);
  if (len <= 0 || len >= static_cast<int>(sizeof(payload))) {
    Serial.println("MQTT payload too large");
    return false;
  }

  const bool ok = mqttClient.publish(MQTT_TOPIC, payload);
  if (!ok) {
    Serial.println("MQTT publish failed");
  }
  return ok;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_ADXL_VCC, OUTPUT);
  digitalWrite(PIN_ADXL_VCC, HIGH);

  pinMode(PIN_ADXL_CS, OUTPUT);
  digitalWrite(PIN_ADXL_CS, HIGH);

  delay(20);
  adxlSpi.begin(PIN_ADXL_SCK, PIN_ADXL_MISO, PIN_ADXL_MOSI, PIN_ADXL_CS);

  const uint8_t deviceId = readRegister(REG_DEVID);
  Serial.printf("ADXL345 device ID: 0x%02X\r\n", deviceId);
  if (deviceId != 0xE5) {
    Serial.println("ADXL345 not detected. Check CS/SCK/MISO/MOSI, power, and ground.");
  }

  setupAdxl345();
  Serial.println("Reading ADXL345 acceleration over SPI...");

  connectWifi();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    serviceWifi();
  }
  Serial.println();
  Serial.printf("WiFi connected, IP %s\r\n", WiFi.localIP().toString().c_str());

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setBufferSize(sizeof(char) * 160);
  connectMqtt();
  while (!mqttClient.connected()) {
    delay(500);
    Serial.print(".");
    serviceMqtt();
  }
  Serial.println();
}

void loop() {
  serviceWifi();
  serviceMqtt();

  int16_t rawX = 0;
  int16_t rawY = 0;
  int16_t rawZ = 0;
  readAccelerationRaw(rawX, rawY, rawZ);

  const float xG = rawX * kScaleGPerLsb;
  const float yG = rawY * kScaleGPerLsb;
  const float zG = rawZ * kScaleGPerLsb;

  Serial.printf("raw x=%6d y=%6d z=%6d | g x=%7.3f y=%7.3f z=%7.3f\r\n", rawX, rawY, rawZ,
                xG, yG, zG);
  publishAcceleration(rawX, rawY, rawZ, xG, yG, zG);

  delay(kSampleIntervalMs);
}
