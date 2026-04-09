#include "global.h"
#include "taskConnectWifi.h"
#include "taskLedBlink.h"
#include "taskTempHumi.h"
#include "taskWebServer.h"
#include "tinyml.h"
#include "neo_blinky.h"
#include "coreiot.h"
#include <Arduino.h>
#include "monitor.h"
#include "DHT_sensor.h"

void setup() {
    Serial.begin(115200);
    delay(1000);
    xTaskCreate(taskLedBlink, "LED Blink", 4096, nullptr, 1, nullptr);
    xTaskCreate(taskTempHumi, "Temp and Humi", 2000, NULL, 1, NULL);
    xTaskCreate(taskConnectWifi, "Connect WiFi", 4096, NULL, 1, NULL); 
    delay(500);
    xTaskCreate(coreiot_task, "CoreIOT", 4096, NULL, 1, NULL);
    delay(500);
    xTaskCreate(taskWebServer, "Web Server", 8192, NULL, 1, NULL);
    delay(500);
    xTaskCreate(tiny_ml_task, "TinyML", 4096, NULL, 1, NULL);
    delay(500);
    Wire.begin(11, 12);

    dht20.begin();
    lcd.begin();
    lcd.backlight();

    //xTaskCreate(taskLedBlink, "LED Blink", 4096, nullptr, 1, nullptr);
    //xTaskCreate(taskTempHumi, "Temp and Humi", 2000, NULL, 1, NULL);
    xTaskCreate(neo_blinky, "Task NEO Blink", 2048, NULL, 2, NULL);
    //xTaskCreate(LCD_task, "LCD Task", 2048, NULL, 2, NULL);
    xTaskCreate(dht_sensor, "DHT Sensor", 2048, NULL, 2, NULL);
    xTaskCreate(LCD_task, "LCD Task", 2048, NULL, 2, NULL);

}



void loop() {}
