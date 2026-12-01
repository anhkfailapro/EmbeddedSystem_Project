#include "tinyml.h"

#include <math.h>

#include "actuators.h"
#include "soil_sensor.h"
#include "taskTempHumi.h"

namespace {
constexpr size_t CLIMATE_WINDOW = 24; // About two minutes at five-second intervals.
constexpr size_t SOIL_WINDOW = 60;    // About five minutes.
constexpr uint32_t CLIMATE_FORECAST_MS = 5 * 60 * 1000;
constexpr uint32_t SOIL_FORECAST_MS = 30 * 60 * 1000;

struct Sample {
    uint32_t ms;
    float value;
};

template <size_t Capacity>
struct History {
    Sample samples[Capacity]{};
    size_t count = 0;
    size_t next = 0;

    void add(uint32_t ms, float value) {
        samples[next] = {ms, value};
        next = (next + 1) % Capacity;
        if (count < Capacity) ++count;
    }

    Sample at(size_t index) const {
        return samples[(next + Capacity - count + index) % Capacity];
    }

    void clear() { count = 0; next = 0; }
};

struct Trend {
    bool valid = false;
    float slopePerSecond = 0.0f;
    float rSquared = 0.0f;
    float forecast = NAN;
};

History<CLIMATE_WINDOW> temperatureHistory;
History<CLIMATE_WINDOW> humidityHistory;
History<SOIL_WINDOW> soilHistory;
uint32_t lastClimateSampleMs = 0;
uint32_t lastSoilSampleMs = 0;
uint8_t consecutiveClimateWarnings = 0;
AiSnapshot latestAi{"UNKNOWN", NAN, false, NAN, NAN, NAN,
                    "UNKNOWN", NAN, NAN, 0};

float clamp01(float value) { return constrain(value, 0.0f, 1.0f); }

template <size_t Capacity>
Trend forecastTrend(const History<Capacity>& history, size_t minimumCount,
                    uint32_t horizonMs) {
    Trend result;
    if (history.count < minimumCount) return result;
    Sample first = history.at(0);
    Sample last = history.at(history.count - 1);
    if ((uint32_t)(last.ms - first.ms) < (minimumCount - 1) * 4000) return result;

    float meanX = 0.0f;
    float meanY = 0.0f;
    for (size_t i = 0; i < history.count; ++i) {
        Sample sample = history.at(i);
        meanX += (uint32_t)(sample.ms - first.ms) / 1000.0f;
        meanY += sample.value;
    }
    meanX /= history.count;
    meanY /= history.count;

    float xx = 0.0f;
    float xy = 0.0f;
    float yy = 0.0f;
    for (size_t i = 0; i < history.count; ++i) {
        Sample sample = history.at(i);
        float x = (uint32_t)(sample.ms - first.ms) / 1000.0f - meanX;
        float y = sample.value - meanY;
        xx += x * x;
        xy += x * y;
        yy += y * y;
    }
    if (xx <= 0.0f) return result;
    result.valid = true;
    result.slopePerSecond = xy / xx;
    result.rSquared = yy > 0.0001f ? clamp01((xy * xy) / (xx * yy)) : 0.0f;
    result.forecast = last.value + result.slopePerSecond * (horizonMs / 1000.0f);
    return result;
}

#if TINYML_ENABLED
constexpr int TENSOR_ARENA_SIZE = 8 * 1024;
alignas(16) uint8_t tensorArena[TENSOR_ARENA_SIZE];
tflite::ErrorReporter* errorReporter = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;
#endif
} // namespace

AiSnapshot aiSnapshot() {
    xSemaphoreTake(xDataMutex, portMAX_DELAY);
    AiSnapshot snapshot = latestAi;
    xSemaphoreGive(xDataMutex);
    if (snapshot.lastMs == 0 || (uint32_t)(millis() - snapshot.lastMs) > 15000) {
        snapshot = {"UNKNOWN", NAN, false, NAN, NAN, NAN,
                    "UNKNOWN", NAN, NAN, snapshot.lastMs};
    }
    return snapshot;
}

void setupTinyML() {
#if TINYML_ENABLED
    static tflite::MicroErrorReporter reporter;
    errorReporter = &reporter;
    const tflite::Model* model = tflite::GetModel(dht_anomaly_model_tflite);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        Serial.println("Legacy TinyML model schema mismatch; forecast remains available");
        return;
    }
    static tflite::MicroMutableOpResolver<2> resolver;
    if (resolver.AddFullyConnected() != kTfLiteOk ||
        resolver.AddLogistic() != kTfLiteOk) {
        Serial.println("Legacy TinyML op registration failed");
        return;
    }
    static tflite::MicroInterpreter staticInterpreter(
        model, resolver, tensorArena, TENSOR_ARENA_SIZE, errorReporter);
    if (staticInterpreter.AllocateTensors() != kTfLiteOk) {
        Serial.println("Legacy TinyML tensor allocation failed");
        return;
    }
    TfLiteTensor* modelInput = staticInterpreter.input(0);
    TfLiteTensor* modelOutput = staticInterpreter.output(0);
    if (modelInput == nullptr || modelOutput == nullptr ||
        modelInput->type != kTfLiteFloat32 || modelOutput->type != kTfLiteFloat32 ||
        modelInput->dims->size != 2 || modelInput->dims->data[0] != 1 ||
        modelInput->dims->data[1] != 2 || modelOutput->dims->size != 2 ||
        modelOutput->dims->data[0] != 1 || modelOutput->dims->data[1] != 1) {
        Serial.println("Legacy TinyML tensor shape/type mismatch");
        return;
    }
    interpreter = &staticInterpreter;
    input = modelInput;
    output = modelOutput;
    Serial.printf("Legacy TinyML ready, arena used: %u bytes\n",
                  static_cast<unsigned>(interpreter->arena_used_bytes()));
#else
    Serial.println("Legacy TinyML library unavailable; forecast remains available");
#endif
}

void tiny_ml_task(void* parameter) {
    (void)parameter;
    setupTinyML();

    for (;;) {
        float temperature;
        float humidity;
        uint32_t climateMs;
        bool climateValid;
        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        temperature = glob_temperature;
        humidity = glob_humidity;
        climateMs = glob_sensor_last_ms;
        climateValid = glob_sensor_valid &&
                       (uint32_t)(millis() - climateMs) <= SENSOR_FRESHNESS_MS;
        xSemaphoreGive(xDataMutex);

        SoilReading soil = soilReading();
        ActuatorSnapshot actuators = actuatorsSnapshot();
        bool newClimateSample = false;
        if (climateValid && climateMs != lastClimateSampleMs) {
            temperatureHistory.add(climateMs, temperature);
            humidityHistory.add(climateMs, humidity);
            lastClimateSampleMs = climateMs;
            newClimateSample = true;
        } else if (!climateValid) {
            temperatureHistory.clear();
            humidityHistory.clear();
        }
        if (soil.signalValid && soil.calibrated && soil.lastMs != lastSoilSampleMs) {
            soilHistory.add(soil.lastMs, soil.moisturePercent);
            lastSoilSampleMs = soil.lastMs;
        } else if (!soil.signalValid || !soil.calibrated) {
            soilHistory.clear();
        }

        AiSnapshot next{"UNKNOWN", NAN, false, NAN, NAN, NAN,
                        "UNKNOWN", NAN, NAN, millis()};
        if (climateValid) {
            Trend tempTrend = forecastTrend(temperatureHistory, 12, CLIMATE_FORECAST_MS);
            Trend humidTrend = forecastTrend(humidityHistory, 12, CLIMATE_FORECAST_MS);
            next.temperatureForecast = tempTrend.valid && tempTrend.rSquared >= 0.5f
                ? constrain(tempTrend.forecast, temperature - 10.0f, temperature + 10.0f) : NAN;
            next.humidityForecast = humidTrend.valid && humidTrend.rSquared >= 0.5f
                ? constrain(humidTrend.forecast, 0.0f, 100.0f) : NAN;

            float heatScore = clamp01((temperature - actuators.fanThresholdC + 3.0f) / 3.0f);
            bool heatCandidate = temperature >= actuators.fanThresholdC;
            if (tempTrend.valid && tempTrend.rSquared >= 0.5f &&
                tempTrend.slopePerSecond > 0.0f) {
                heatScore = max(heatScore, clamp01(
                    (next.temperatureForecast - actuators.fanThresholdC + 3.0f) / 3.0f));
                heatCandidate = heatCandidate ||
                                next.temperatureForecast >= actuators.fanThresholdC;
            }
            bool humidityCandidate = humidTrend.valid &&
                                     humidTrend.rSquared >= 0.5f &&
                                     fabsf(next.humidityForecast - humidity) >= 15.0f;
            float humidityScore = humidTrend.valid && humidTrend.rSquared >= 0.5f
                ? clamp01(fabsf(next.humidityForecast - humidity) / 20.0f) : 0.0f;
            if (newClimateSample) {
                if (heatCandidate || humidityCandidate) {
                    if (consecutiveClimateWarnings < 2) ++consecutiveClimateWarnings;
                } else {
                    consecutiveClimateWarnings = 0;
                }
            }
            next.heatWarning = heatCandidate && consecutiveClimateWarnings >= 2;
            next.heatScore = heatScore;
            next.score = max(heatScore, humidityScore);
            next.status = consecutiveClimateWarnings >= 2 ? "WARNING" :
                          (tempTrend.valid && humidTrend.valid ? "NORMAL" : "UNKNOWN");

#if TINYML_ENABLED
            // The original model has no training provenance and is advisory only.
            if (interpreter != nullptr) {
                input->data.f[0] = temperature;
                input->data.f[1] = humidity;
                if (interpreter->Invoke() == kTfLiteOk) {
                    float score = output->data.f[0];
                    if (isfinite(score)) next.modelScore = score;
                }
            }
#endif
        } else {
            consecutiveClimateWarnings = 0;
        }

        if (soil.signalValid && soil.calibrated) {
            float moisture = soil.moisturePercent;
            float threshold = actuators.pumpSoilThreshold;
            Trend soilTrend = forecastTrend(soilHistory, 24, SOIL_FORECAST_MS);
            bool dry = moisture < threshold;
            bool soon = !dry && soilTrend.valid && soilTrend.rSquared >= 0.4f &&
                        soilTrend.slopePerSecond < 0.0f &&
                        moisture <= threshold + 10.0f &&
                        soilTrend.forecast < threshold;
            next.irrigationStatus = dry ? "DRY" : (soon ? "SOON" : "NORMAL");
            next.irrigationScore = dry ? 1.0f :
                max(clamp01((threshold + 10.0f - moisture) / 20.0f), soon ? 0.7f : 0.0f);
            if (climateValid && temperature >= 32.0f && humidity <= 45.0f) {
                next.irrigationScore = min(1.0f, next.irrigationScore + 0.1f);
            }
            next.score = isfinite(next.score)
                ? max(next.score, next.irrigationScore) : next.irrigationScore;
            if (dry || soon) next.status = "WARNING";
        }

        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        latestAi = next;
        is_anomaly = strcmp(next.status, "WARNING") == 0;
        glob_tinyml_status = next.status;
        xSemaphoreGive(xDataMutex);

        Serial.printf("AI: %s heat=%.2f irrigation=%s soil=%.1f%% legacy=%.3f\n",
                      next.status, next.heatScore, next.irrigationStatus,
                      soil.moisturePercent, next.modelScore);
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
