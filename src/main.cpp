#include <Arduino.h>
#include "taskLedBlink.h"
#include "taskTempHumi.h"

void setup() {
    Serial.begin(115200);
    delay(1000);

    xTaskCreate(taskLedBlink, "LED Blink", 4096, nullptr, 1, nullptr);
    xTaskCreate(taskTempHumi, "Temp and Humi", 2000, NULL, 1, NULL);
}

void loop() {}
