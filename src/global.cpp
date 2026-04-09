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

// ============================================
// DHT20
// ============================================
DHT20 dht20;
QueueHandle_t xSensorQueue = xQueueCreate(10, sizeof(SensorData_t));
