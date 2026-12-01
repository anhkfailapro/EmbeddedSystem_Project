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
    float pumpSoilThreshold;
    bool sensorValid;
    bool soilSensorValid;
    uint32_t version;
};

// Physical Yolo UNO ports: D3 = GPIO6, D7 = GPIO10. Move pump module to D7-D8.
constexpr uint8_t FAN_GPIO = 6;
constexpr uint8_t PUMP_GPIO = 10;

void actuatorsBegin();
void actuatorsTask(void* parameter);
ActuatorSnapshot actuatorsSnapshot();

bool setFanMode(ActuatorMode mode);
bool setPumpMode(ActuatorMode mode);
bool setFanState(bool on);   // A manual command selects Manual mode.
bool setPumpState(bool on);  // A manual command selects Manual mode.
bool setFanThreshold(float temperatureC);
bool setPumpSoilThreshold(float soilMoisturePercent);

const char* modeName(ActuatorMode mode);

#endif
