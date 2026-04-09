#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <Arduino.h>
#include "freertos/semphr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <Adafruit_NeoPixel.h>
#include <LiquidCrystal_I2C.h>
#include "DHT20.h"

// ============================================
// NEO BLINKY
// ============================================
extern int fsm_state;
extern int neo_status;
extern Adafruit_NeoPixel neoStrip;
extern SemaphoreHandle_t xDataMutex;
extern SemaphoreHandle_t neoMutex;

#define NORMAL_TEMP         0
#define MED_TEMP            1
#define HIGH_TEMP           2

#define NEO_PIN             8
#define LED_COUNT           1
#define BREATHING_DELAY     20
#define RAINBOW_SLOW_DELAY  100
#define RAINBOW_FAST_DELAY  20

#define FSM_NORMAL          0
#define FSM_CONFIG          1
#define FSM_TINYML          2

// ============================================
// LCD
// ============================================
extern LiquidCrystal_I2C lcd;
extern char lcdBuffer[3][16];
extern SemaphoreHandle_t xI2CMutex;

// ============================================
// SENSOR DATA
// ============================================
extern float glob_temperature;
extern float glob_humidity;
extern bool glob_pump_state;
extern bool glob_led_enabled;

// ============================================
// DHT20
// ============================================
extern DHT20 dht20;
extern QueueHandle_t xSensorQueue;
typedef struct {
    float temperature;
    float humidity;
} SensorData_t;

// ============================================
// DEVICE CONFIGURATION
// ============================================
extern String glob_device_id;
extern unsigned long glob_send_interval;  // Thời gian gửi dữ liệu (ms)

// ============================================
// WIFI CONFIGURATION
// ============================================
extern String wifi_ssid;
extern String wifi_password;
extern bool wifi_configured;

// ============================================
// DEFAULT VALUES
// ============================================
#ifndef DEFAULT_DEVICE_ID
#define DEFAULT_DEVICE_ID "YoloUno-001"
#endif

#ifndef DEFAULT_SEND_INTERVAL
#define DEFAULT_SEND_INTERVAL 10000  // 10 giây (ms)
#endif

#ifndef DEFAULT_AP_SSID
#define DEFAULT_AP_SSID "YoloUno-Setup-Thanhhuy"
#endif

#ifndef DEFAULT_AP_PASSWORD
#define DEFAULT_AP_PASSWORD "12345678"
#endif

#endif