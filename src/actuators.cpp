#include "actuators.h"

#include <math.h>
#include <Preferences.h>

#include "global.h"

namespace {
constexpr uint8_t FAN_DUTY = 128;   // Yolo:Bit mini fan used 50% PWM.
constexpr uint8_t PUMP_DUTY = 255;  // The Yolo UNO USB switch is an on/off input.
constexpr uint32_t PUMP_PULSE_MS = 2000;
constexpr uint32_t PUMP_CYCLE_MS = 60000;
constexpr uint32_t PUMP_MANUAL_MAX_MS = 30000;
constexpr float FAN_HYSTERESIS_C = 1.0f;
constexpr float PUMP_HYSTERESIS_PERCENT = 3.0f;

SemaphoreHandle_t stateMutex = nullptr;
SemaphoreHandle_t settingsMutex = nullptr;
ActuatorMode fanMode = ActuatorMode::Manual;
ActuatorMode pumpMode = ActuatorMode::Manual;
bool fanManualOn = false;
bool pumpManualOn = false;
bool fanOn = false;
bool pumpOn = false;
float fanThresholdC = 40.0f;
float pumpHumidityThreshold = 60.0f;
bool pumpAutoDemand = false;
bool pumpCycleStarted = false;
uint32_t pumpCycleStartMs = 0;
uint32_t pumpManualStartMs = 0;
uint32_t version = 1;

void saveSettings() {
    xSemaphoreTake(settingsMutex, portMAX_DELAY);
    ActuatorMode localFanMode;
    ActuatorMode localPumpMode;
    float localFanThreshold;
    float localPumpThreshold;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    localFanMode = fanMode;
    localPumpMode = pumpMode;
    localFanThreshold = fanThresholdC;
    localPumpThreshold = pumpHumidityThreshold;
    xSemaphoreGive(stateMutex);

    Preferences preferences;
    if (!preferences.begin("actuators", false)) {
        xSemaphoreGive(settingsMutex);
        return;
    }
    preferences.putBool("fan_auto", localFanMode == ActuatorMode::Auto);
    preferences.putBool("pump_auto", localPumpMode == ActuatorMode::Auto);
    preferences.putFloat("fan_temp", localFanThreshold);
    preferences.putFloat("pump_humi", localPumpThreshold);
    preferences.end();
    xSemaphoreGive(settingsMutex);
}
} // namespace

const char* modeName(ActuatorMode mode) {
    return mode == ActuatorMode::Auto ? "auto" : "manual";
}

void actuatorsBegin() {
    // Force the driver inputs low before starting either PWM channel.
    pinMode(FAN_GPIO, OUTPUT);
    pinMode(PUMP_GPIO, OUTPUT);
    digitalWrite(FAN_GPIO, LOW);
    digitalWrite(PUMP_GPIO, LOW);

    stateMutex = xSemaphoreCreateMutex();
    settingsMutex = xSemaphoreCreateMutex();
    if (stateMutex == nullptr || settingsMutex == nullptr) {
        Serial.println("Actuator mutex allocation failed");
        if (stateMutex != nullptr) vSemaphoreDelete(stateMutex);
        if (settingsMutex != nullptr) vSemaphoreDelete(settingsMutex);
        stateMutex = nullptr;
        settingsMutex = nullptr;
        return;
    }

    Preferences preferences;
    if (preferences.begin("actuators", true)) {
        fanMode = preferences.getBool("fan_auto", false) ? ActuatorMode::Auto : ActuatorMode::Manual;
        pumpMode = preferences.getBool("pump_auto", false) ? ActuatorMode::Auto : ActuatorMode::Manual;
        float storedFan = preferences.getFloat("fan_temp", fanThresholdC);
        float storedPump = preferences.getFloat("pump_humi", pumpHumidityThreshold);
        if (isfinite(storedFan) && storedFan >= 15.0f && storedFan <= 60.0f) fanThresholdC = storedFan;
        if (isfinite(storedPump) && storedPump >= 10.0f && storedPump <= 95.0f) pumpHumidityThreshold = storedPump;
        preferences.end();
    }
    // Manual ON is deliberately not restored after a reboot.
}

ActuatorSnapshot actuatorsSnapshot() {
    ActuatorSnapshot snapshot{};
    if (stateMutex == nullptr) return snapshot;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    snapshot.fanMode = fanMode;
    snapshot.pumpMode = pumpMode;
    snapshot.fanOn = fanOn;
    snapshot.pumpOn = pumpOn;
    snapshot.fanThresholdC = fanThresholdC;
    snapshot.pumpHumidityThreshold = pumpHumidityThreshold;
    snapshot.version = version;
    xSemaphoreGive(stateMutex);

    xSemaphoreTake(xDataMutex, portMAX_DELAY);
    snapshot.sensorValid = glob_sensor_valid &&
                           (uint32_t)(millis() - glob_sensor_last_ms) <= SENSOR_FRESHNESS_MS;
    xSemaphoreGive(xDataMutex);
    return snapshot;
}

bool setFanMode(ActuatorMode mode) {
    if (stateMutex == nullptr) return false;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    bool persistMode = fanMode != mode;
    fanMode = mode;
    fanManualOn = false;
    if (fanOn) {
        analogWrite(FAN_GPIO, 0);
        fanOn = false;
    }
    ++version;
    xSemaphoreGive(stateMutex);
    if (persistMode) saveSettings();
    return true;
}

bool setPumpMode(ActuatorMode mode) {
    if (stateMutex == nullptr) return false;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    bool persistMode = pumpMode != mode;
    pumpMode = mode;
    pumpManualOn = false;
    pumpAutoDemand = false;
    pumpCycleStarted = false;
    if (pumpOn) {
        analogWrite(PUMP_GPIO, 0);
        pumpOn = false;
    }
    ++version;
    xSemaphoreGive(stateMutex);
    if (persistMode) saveSettings();
    return true;
}

bool setFanState(bool on) {
    if (stateMutex == nullptr) return false;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    bool persistMode = fanMode != ActuatorMode::Manual;
    fanMode = ActuatorMode::Manual;
    fanManualOn = on;
    if (fanOn != on) {
        analogWrite(FAN_GPIO, on ? FAN_DUTY : 0);
        fanOn = on;
    }
    ++version;
    xSemaphoreGive(stateMutex);
    if (persistMode) saveSettings();
    return true;
}

bool setPumpState(bool on) {
    if (stateMutex == nullptr) return false;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    bool persistMode = pumpMode != ActuatorMode::Manual;
    bool wasManualOn = pumpMode == ActuatorMode::Manual && pumpManualOn;
    pumpMode = ActuatorMode::Manual;
    pumpManualOn = on;
    if (on && !wasManualOn) pumpManualStartMs = millis();
    pumpAutoDemand = false;
    pumpCycleStarted = false;
    if (pumpOn != on) {
        analogWrite(PUMP_GPIO, on ? PUMP_DUTY : 0);
        pumpOn = on;
    }
    ++version;
    xSemaphoreGive(stateMutex);
    if (persistMode) saveSettings();
    return true;
}

bool setFanThreshold(float temperatureC) {
    if (stateMutex == nullptr || !isfinite(temperatureC) || temperatureC < 15.0f || temperatureC > 60.0f) return false;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    fanThresholdC = temperatureC;
    ++version;
    xSemaphoreGive(stateMutex);
    saveSettings();
    return true;
}

bool setPumpHumidityThreshold(float humidityPercent) {
    if (stateMutex == nullptr || !isfinite(humidityPercent) || humidityPercent < 10.0f || humidityPercent > 95.0f) return false;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    pumpHumidityThreshold = humidityPercent;
    ++version;
    xSemaphoreGive(stateMutex);
    saveSettings();
    return true;
}

void actuatorsTask(void* parameter) {
    (void)parameter;
    if (stateMutex == nullptr) {
        vTaskDelete(nullptr);
        return;
    }
    for (;;) {
        float temperature;
        float humidity;
        bool sensorValid;
        uint32_t now = millis();
        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        temperature = glob_temperature;
        humidity = glob_humidity;
        sensorValid = glob_sensor_valid &&
                      (uint32_t)(now - glob_sensor_last_ms) <= SENSOR_FRESHNESS_MS;
        xSemaphoreGive(xDataMutex);

        xSemaphoreTake(stateMutex, portMAX_DELAY);
        if (pumpMode == ActuatorMode::Manual && pumpManualOn &&
            (uint32_t)(now - pumpManualStartMs) >= PUMP_MANUAL_MAX_MS) {
            pumpManualOn = false;
            ++version;
        }
        bool requestedFan = fanManualOn;
        if (fanMode == ActuatorMode::Auto) {
            requestedFan = sensorValid && (fanOn
                ? temperature > fanThresholdC - FAN_HYSTERESIS_C
                : temperature >= fanThresholdC);
        }

        bool requestedPump = pumpManualOn;
        if (pumpMode == ActuatorMode::Auto) {
            requestedPump = false;
            if (!sensorValid) {
                pumpAutoDemand = false;
                pumpCycleStarted = false;
            } else {
                if (humidity >= pumpHumidityThreshold + PUMP_HYSTERESIS_PERCENT) {
                    pumpAutoDemand = false;
                } else if (humidity < pumpHumidityThreshold) {
                    pumpAutoDemand = true;
                }
                if (pumpAutoDemand &&
                    (!pumpCycleStarted || (uint32_t)(now - pumpCycleStartMs) >= PUMP_CYCLE_MS)) {
                    pumpCycleStartMs = now;
                    pumpCycleStarted = true;
                }
                requestedPump = pumpAutoDemand && pumpCycleStarted &&
                                (uint32_t)(now - pumpCycleStartMs) < PUMP_PULSE_MS;
            }
        }

        if (requestedFan != fanOn) {
            analogWrite(FAN_GPIO, requestedFan ? FAN_DUTY : 0);
            fanOn = requestedFan;
            ++version;
        }
        if (requestedPump != pumpOn) {
            analogWrite(PUMP_GPIO, requestedPump ? PUMP_DUTY : 0);
            pumpOn = requestedPump;
            ++version;
        }
        xSemaphoreGive(stateMutex);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
