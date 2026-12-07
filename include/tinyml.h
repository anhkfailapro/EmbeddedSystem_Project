#ifndef __TINY_ML__
#define __TINY_ML__

#include <Arduino.h>

#include "dht_anomaly_model.h"
#include "global.h"

#if __has_include(<TensorFlowLite_ESP32.h>)
#define TINYML_ENABLED 1
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"
#else
#define TINYML_ENABLED 0
#endif

void setupTinyML();
void tiny_ml_task(void *pvParameters);

struct AiSnapshot {
    const char* status;
    float score;
    bool heatWarning;
    float heatScore;
    float temperatureForecast;
    float humidityForecast;
    const char* irrigationStatus;
    float irrigationScore;
    float modelScore; // Legacy 2-input model, not used for control.
    uint32_t lastMs;
};

AiSnapshot aiSnapshot();

#endif
