#include "soil_sensor.h"

#include <math.h>
#include <Preferences.h>

#include "global.h"

namespace {
constexpr uint16_t MIN_RAW = 20;
constexpr uint16_t MAX_RAW = 4075;
constexpr uint16_t MIN_CALIBRATION_SPAN = 150;

SoilReading current{0, NAN, false, false, 0, 0, 0};

bool calibrationValid(uint16_t dryRaw, uint16_t wetRaw) {
    return dryRaw >= MIN_RAW && dryRaw <= MAX_RAW &&
           wetRaw >= MIN_RAW && wetRaw <= MAX_RAW &&
           abs(static_cast<int>(dryRaw) - static_cast<int>(wetRaw)) >= MIN_CALIBRATION_SPAN;
}

float moistureFromRaw(uint16_t raw, uint16_t dryRaw, uint16_t wetRaw) {
    float value = 100.0f * (static_cast<float>(raw) - dryRaw) /
                  (static_cast<float>(wetRaw) - dryRaw);
    return constrain(value, 0.0f, 100.0f);
}

uint16_t readMedianAdc() {
    uint16_t values[5];
    for (uint8_t i = 0; i < 5; ++i) {
        values[i] = analogRead(SOIL_GPIO);
        vTaskDelay(pdMS_TO_TICKS(2));
    }
    for (uint8_t i = 1; i < 5; ++i) {
        uint16_t value = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > value) {
            values[j + 1] = values[j];
            --j;
        }
        values[j + 1] = value;
    }
    return values[2];
}
} // namespace

void soilSensorBegin() {
    pinMode(SOIL_GPIO, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(SOIL_GPIO, ADC_11db);

    Preferences preferences;
    if (preferences.begin("soil_sensor", true)) {
        uint16_t dryRaw = preferences.getUShort("dry", 0);
        uint16_t wetRaw = preferences.getUShort("wet", 0);
        if (calibrationValid(dryRaw, wetRaw)) {
            current.dryRaw = dryRaw;
            current.wetRaw = wetRaw;
            current.calibrated = true;
        }
        preferences.end();
    }
}

void soilSensorTask(void* parameter) {
    (void)parameter;
    for (;;) {
        uint16_t raw = readMedianAdc();
        bool valid = raw >= MIN_RAW && raw <= MAX_RAW;

        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        current.raw = raw;
        current.signalValid = valid;
        current.moisturePercent = valid && current.calibrated
            ? moistureFromRaw(raw, current.dryRaw, current.wetRaw) : NAN;
        current.lastMs = millis();
        float moisture = current.moisturePercent;
        bool calibrated = current.calibrated;
        xSemaphoreGive(xDataMutex);

        Serial.printf("Soil A1 raw=%u, moisture=%.1f%%, calibrated=%d, valid=%d\n",
                      raw, moisture, calibrated, valid);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

SoilReading soilReading() {
    SoilReading reading;
    xSemaphoreTake(xDataMutex, portMAX_DELAY);
    reading = current;
    xSemaphoreGive(xDataMutex);
    reading.signalValid = reading.signalValid &&
                          (uint32_t)(millis() - reading.lastMs) <= SOIL_FRESHNESS_MS;
    if (!reading.signalValid) reading.moisturePercent = NAN;
    return reading;
}

bool setSoilCalibration(uint16_t dryRaw, uint16_t wetRaw) {
    if (!calibrationValid(dryRaw, wetRaw)) return false;
    Preferences preferences;
    if (!preferences.begin("soil_sensor", false)) return false;
    bool saved = preferences.putUShort("dry", dryRaw) == sizeof(uint16_t) &&
                 preferences.putUShort("wet", wetRaw) == sizeof(uint16_t);
    preferences.end();
    if (!saved) return false;

    xSemaphoreTake(xDataMutex, portMAX_DELAY);
    current.dryRaw = dryRaw;
    current.wetRaw = wetRaw;
    current.calibrated = true;
    current.moisturePercent = current.signalValid
        ? moistureFromRaw(current.raw, dryRaw, wetRaw) : NAN;
    xSemaphoreGive(xDataMutex);
    return true;
}
