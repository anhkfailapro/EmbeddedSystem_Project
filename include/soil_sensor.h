#ifndef SOIL_SENSOR_H
#define SOIL_SENSOR_H

#include <Arduino.h>

// Yolo UNO analog port A1-A2: A1 is ESP32-S3 GPIO2 (ADC1_CH1).
constexpr uint8_t SOIL_GPIO = 2;
constexpr uint32_t SOIL_FRESHNESS_MS = 15000;

struct SoilReading {
    uint16_t raw;
    float moisturePercent;
    bool signalValid;
    bool calibrated;
    uint16_t dryRaw;
    uint16_t wetRaw;
    uint32_t lastMs;
};

void soilSensorBegin();
void soilSensorTask(void* parameter);
SoilReading soilReading();
bool setSoilCalibration(uint16_t dryRaw, uint16_t wetRaw);

#endif
