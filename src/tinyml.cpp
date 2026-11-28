#include "tinyml.h"
#include "taskTempHumi.h"

// Globals, for the convenience of one-shot setup.
#if TINYML_ENABLED
namespace
{
    tflite::ErrorReporter *error_reporter = nullptr;
    const tflite::Model *model = nullptr;
    tflite::MicroInterpreter *interpreter = nullptr;
    TfLiteTensor *input = nullptr;
    TfLiteTensor *output = nullptr;
    constexpr int kTensorArenaSize = 8 * 1024; // Adjust size based on your model
    constexpr float kAnomalyThreshold = 0.5f;  // result >= threshold => anomaly
    uint8_t tensor_arena[kTensorArenaSize];
} // namespace
#endif

void setupTinyML()
{
    Serial.println("TensorFlow Lite Init....");
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;

    model = tflite::GetModel(dht_anomaly_model_tflite); // g_model_data is from model_data.h
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        error_reporter->Report("Model provided is schema version %d, not equal to supported version %d.",
                               model->version(), TFLITE_SCHEMA_VERSION);
        return;
    }

    static tflite::AllOpsResolver resolver;
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;

    TfLiteStatus allocate_status = interpreter->AllocateTensors();
    if (allocate_status != kTfLiteOk)
    {
        error_reporter->Report("AllocateTensors() failed");
        return;
    }

    input = interpreter->input(0);
    output = interpreter->output(0);

    Serial.println("TensorFlow Lite Micro initialized on ESP32.");
}

void tiny_ml_task(void *pvParameters)
{

    setupTinyML();
    if (interpreter == nullptr || input == nullptr || output == nullptr) {
        Serial.println("TinyML unavailable");
        vTaskDelete(nullptr);
        return;
    }

    while (1)
    {

        float temperature;
        float humidity;
        bool sensorValid;
        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        temperature = glob_temperature;
        humidity = glob_humidity;
        sensorValid = glob_sensor_valid &&
                      (uint32_t)(millis() - glob_sensor_last_ms) <= SENSOR_FRESHNESS_MS;
        xSemaphoreGive(xDataMutex);
        if (!sensorValid) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        input->data.f[0] = temperature;
        input->data.f[1] = humidity;

        // Run inference
        TfLiteStatus invoke_status = interpreter->Invoke();
        if (invoke_status != kTfLiteOk)
        {
            error_reporter->Report("Invoke failed");
            return;
        }

        // Get and process output
        float result = output->data.f[0];
        is_anomaly = result >= kAnomalyThreshold;

        Serial.print("Inference result: ");
        Serial.println(result, 6);

        if (is_anomaly)
        {
            glob_tinyml_status = "ANOMALY";
            Serial.println("Status: BAT THUONG (ANOMALY)");
        }
        else
        {
            glob_tinyml_status = "NORMAL";
            Serial.println("Status: BINH THUONG (NORMAL)");
        }

        vTaskDelay(5000);
    }
}
