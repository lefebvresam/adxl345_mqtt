#pragma once

// Copy to mqtt_config.h and edit (see README).

// Wi-Fi
static const char WIFI_SSID[] = "your-wifi-ssid";
static const char WIFI_PASSWORD[] = "your-wifi-password";

// MQTT broker
static const char MQTT_BROKER[] = "192.168.1.10";
static const uint16_t MQTT_PORT = 1883;
static const char MQTT_TOPIC[] = "home/sensor/adxl345";
static const char MQTT_CLIENT_ID[] = "esp32-adxl345";

// Leave empty if the broker needs no login.
static const char MQTT_USER[] = "";
static const char MQTT_PASS[] = "";
