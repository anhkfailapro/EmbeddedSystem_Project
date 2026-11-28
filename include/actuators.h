#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>

enum class ActuatorMode : uint8_t { Manual, Auto };

struct ActuatorSnapshot {
    ActuatorMode fanMode;
    ActuatorMode pumpMode;
    bool fanOn;
    bool pumpOn;
    float fanThresholdC;
    float pumpHumidityThreshold;
    bool sensorValid;
    uint32_t version;
};

// Physical Yolo UNO ports: D3 = ESP32-S3 GPIO6, D9 = ESP32-S3 GPIO18.
constexpr uint8_t FAN_GPIO = 6;
constexpr uint8_t PUMP_GPIO = 18;

void actuatorsBegin();
void actuatorsTask(void* parameter);
ActuatorSnapshot actuatorsSnapshot();

bool setFanMode(ActuatorMode mode);
bool setPumpMode(ActuatorMode mode);
bool setFanState(bool on);   // A manual command selects Manual mode.
bool setPumpState(bool on);  // A manual command selects Manual mode.
bool setFanThreshold(float temperatureC);
bool setPumpHumidityThreshold(float humidityPercent);

const char* modeName(ActuatorMode mode);

#endif
