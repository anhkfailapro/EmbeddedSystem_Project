#include "global.h"



// ============================================
// NEO BLINKY
// ============================================
int neo_status = 0;
int fsm_state = FSM_NORMAL;
Adafruit_NeoPixel neoStrip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
SemaphoreHandle_t xDataMutex = xSemaphoreCreateMutex();
SemaphoreHandle_t neoMutex = xSemaphoreCreateMutex();


// ============================================
// LCD
// ============================================
char lcdBuffer[3][16] = {"Temp: 0.00C", "Humid: 0.00%", "State: NORMAL"};
LiquidCrystal_I2C lcd(33, 16, 2);
SemaphoreHandle_t xI2CMutex = xSemaphoreCreateMutex();
bool is_anomaly = 0;
bool glob_sensor_valid = false;
uint32_t glob_sensor_last_ms = 0;

// ============================================
// DHT20
// ============================================
DHT20 dht20;
QueueHandle_t xSensorQueue = xQueueCreate(10, sizeof(SensorData_t));

// ============================================
// TINYML
// ============================================
String glob_tinyml_status = "UNKNOWN";
