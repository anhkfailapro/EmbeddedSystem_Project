#include "taskTempHumi.h"

#include <math.h>

#include "global.h"

float glob_temperature = NAN;
float glob_humidity = NAN;

void taskTempHumi(void* pvParameters) {
    (void)pvParameters;
    vTaskDelay(pdMS_TO_TICKS(2000));
    for (;;) {
        float temperature = NAN;
        float humidity = NAN;
        bool valid = false;

        xSemaphoreTake(xI2CMutex, portMAX_DELAY);
        if (dht20.read() == 0) {
            temperature = dht20.getTemperature();
            humidity = dht20.getHumidity();
            valid = isfinite(temperature) && isfinite(humidity) &&
                    temperature >= -40.0f && temperature <= 80.0f &&
                    humidity >= 0.0f && humidity <= 100.0f;
        }
        xSemaphoreGive(xI2CMutex);

        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        glob_sensor_valid = valid;
        if (valid) {
            glob_temperature = temperature;
            glob_humidity = humidity;
            glob_sensor_last_ms = millis();
        }
        xSemaphoreGive(xDataMutex);

        if (valid) {
            Serial.printf("DHT20: %.1f C, %.1f %% RH\n", temperature, humidity);
        } else {
            Serial.println("DHT20 read failed; automatic outputs disabled");
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
