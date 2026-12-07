#include "monitor.h"
#include "tinyml.h"

void LCD_UpdateBuffer(float temp, float humid) {
    snprintf(lcdBuffer[0], sizeof(lcdBuffer), "Temp: %.2fC", temp);
    snprintf(lcdBuffer[1], sizeof(lcdBuffer), "Humid: %.2f%%", humid);

    // if(temp <= 30){
    //     snprintf(lcdBuffer[2], sizeof(lcdBuffer), "State: Normal");
    // } else if(temp <= 40){
    //     snprintf(lcdBuffer[2], sizeof(lcdBuffer), "State: Warning");
    // } else{
    //     snprintf(lcdBuffer[2], sizeof(lcdBuffer), " !!!CRITICAL!!!");
    // }
    AiSnapshot ai = aiSnapshot();
    if (strcmp(ai.status, "UNKNOWN") == 0) {
        snprintf(lcdBuffer[2], sizeof(lcdBuffer), "State: Unknown");
    } else if (strcmp(ai.status, "WARNING") == 0) {
        snprintf(lcdBuffer[2], sizeof(lcdBuffer), "State: Warning");
    } else {
        snprintf(lcdBuffer[2], sizeof(lcdBuffer), "State: Normal");
    }
}

void LCD_task(void* pvParameters) {
    const int numLines = 3;
    int       curLine  = 0;
    int       critRep  = 0;

    while (1) {
        if (fsm_state == FSM_TINYML) {
            vTaskDelay(100);
            continue;
        }

        xSemaphoreTake(xDataMutex, portMAX_DELAY);
        float temp  = glob_temperature;
        float humid = glob_humidity;
        xSemaphoreGive(xDataMutex);

        LCD_UpdateBuffer(temp, humid);

        xSemaphoreTake(xI2CMutex, portMAX_DELAY);
        lcd.clear();

        int lineA = curLine;
        int lineB = (curLine + 1) % numLines;

        if (strcmp(lcdBuffer[lineA], " !!!CRITICAL!!!") == 0) {
            if (critRep < 2) {
                lcd.setCursor(0, 0);
                lcd.print(lcdBuffer[lineA]);
                lcd.setCursor(0, 1);
                lcd.print(lcdBuffer[lineA]);
                critRep++;
                xSemaphoreGive(xI2CMutex);
                vTaskDelay(1000);
                continue;
            }
            critRep = 0;
        }

        lcd.setCursor(0, 0);
        lcd.print(lcdBuffer[lineA]);
        lcd.setCursor(0, 1);
        lcd.print(lcdBuffer[lineB]);
        xSemaphoreGive(xI2CMutex);

        curLine = (curLine + 1) % numLines;
        vTaskDelay(5000);
    }
}
