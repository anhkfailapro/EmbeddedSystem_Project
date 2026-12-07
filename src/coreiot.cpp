#include "coreiot.h"

#include "global.h"
#include "taskTempHumi.h"
#include "actuators.h"
#include "soil_sensor.h"
#include "tinyml.h"
#include <math.h>

// ----------- CORE IOT CONFIG -----------
static const char* COREIOT_SERVER = "app.coreiot.io";
static const int   COREIOT_PORT   = 1883;
static const char* COREIOT_TOKEN  = "yr1akiur4otyf6wzqa94"; // ThingsBoard/CoreIoT access token

// ----------- GATEWAY MQTT CONFIG -----------
static const char* GATEWAY_HOST     = "10.0.58.40";
static const int   GATEWAY_PORT     = 1883;
static const char* GATEWAY_USERNAME = "mqttclient";
static const char* GATEWAY_PASSWORD = "12345678";
static const char* GATEWAY_TOPIC    = "tinyml/gateway/telemetry";

static const char* COREIOT_TELEMETRY_TOPIC = "v1/devices/me/telemetry";
static const char* COREIOT_ATTRIBUTES_TOPIC = "v1/devices/me/attributes";

WiFiClient   gatewayNetClient;
WiFiClient   coreiotNetClient;
PubSubClient gatewayMqttClient(gatewayNetClient);
PubSubClient coreiotMqttClient(coreiotNetClient);

static uint32_t lastPublishedAttributeVersion = 0;

static JsonVariantConst rpcValue(JsonVariantConst params) {
    if (params.is<JsonObjectConst>()) {
        JsonVariantConst value = params["value"];
        if (!value.isNull()) return value;
        return params["state"];
    }
    return params;
}

static bool parseRpcBool(JsonVariantConst value, bool& result) {
    if (value.is<bool>()) {
        result = value.as<bool>();
        return true;
    }
    if (value.is<int>()) {
        int number = value.as<int>();
        if (number == 0 || number == 1) {
            result = number == 1;
            return true;
        }
    }
    if (value.is<const char*>()) {
        String text = value.as<const char*>();
        text.toUpperCase();
        if (text == "ON" || text == "TRUE" || text == "1") {
            result = true;
            return true;
        }
        if (text == "OFF" || text == "FALSE" || text == "0") {
            result = false;
            return true;
        }
    }
    return false;
}

static bool parseRpcMode(JsonVariantConst value, ActuatorMode& result) {
    if (!value.is<const char*>()) return false;
    String text = value.as<const char*>();
    text.toLowerCase();
    if (text == "auto") {
        result = ActuatorMode::Auto;
        return true;
    }
    if (text == "manual") {
        result = ActuatorMode::Manual;
        return true;
    }
    return false;
}

static bool parseRpcNumber(JsonVariantConst value, float& result) {
    if (value.is<int>() || value.is<float>() || value.is<double>()) {
        result = value.as<float>();
        return isfinite(result);
    }
    return false;
}

static void rpcCallback(char* topic, byte* payload, unsigned int length) {
    StaticJsonDocument<384> request;
    DeserializationError error = deserializeJson(request, payload, length);
    bool accepted = false;
    const char* reason = "Invalid RPC payload";

    if (!error) {
        const char* method = request["method"] | "";
        JsonVariantConst value = rpcValue(request["params"]);
        bool on;
        float threshold;
        ActuatorMode mode;
        if (strcmp(method, "setFanState") == 0 && parseRpcBool(value, on)) {
            accepted = setFanState(on);
        } else if (strcmp(method, "setPumpState") == 0 && parseRpcBool(value, on)) {
            accepted = setPumpState(on);
        } else if (strcmp(method, "setFanMode") == 0 && parseRpcMode(value, mode)) {
            accepted = setFanMode(mode);
        } else if (strcmp(method, "setPumpMode") == 0 && parseRpcMode(value, mode)) {
            accepted = setPumpMode(mode);
        } else if (strcmp(method, "setFanThreshold") == 0 && parseRpcNumber(value, threshold)) {
            accepted = setFanThreshold(threshold);
        } else if (strcmp(method, "setPumpSoilThreshold") == 0 && parseRpcNumber(value, threshold)) {
            accepted = setPumpSoilThreshold(threshold);
        } else if (strcmp(method, "getActuatorState") == 0) {
            accepted = true;
        } else {
            reason = "Unknown method or invalid parameter";
        }
    }

    ActuatorSnapshot state = actuatorsSnapshot();
    StaticJsonDocument<384> response;
    response["success"] = accepted;
    if (!accepted) response["error"] = reason;
    response["fan_state"] = state.fanOn ? 1 : 0;
    response["pump_state"] = state.pumpOn ? 1 : 0;
    response["fan_mode"] = modeName(state.fanMode);
    response["pump_mode"] = modeName(state.pumpMode);
    response["fan_threshold"] = state.fanThresholdC;
    response["pump_soil_threshold"] = state.pumpSoilThreshold;
    response["sensor_valid"] = state.sensorValid;
    response["soil_sensor_valid"] = state.soilSensorValid;

    const char* requestId = strrchr(topic, '/');
    if (requestId != nullptr && requestId[1] != '\0') {
        String responseTopic = String("v1/devices/me/rpc/response/") + (requestId + 1);
        String responsePayload;
        serializeJson(response, responsePayload);
        coreiotMqttClient.publish(responseTopic.c_str(), responsePayload.c_str());
    }
}

static bool connectGatewayBroker() {
    if (gatewayMqttClient.connected()) {
        return true;
    }

    String clientId = "ESP32-GW-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.println("Connecting to Gateway broker...");

    bool ok = gatewayMqttClient.connect(clientId.c_str(), GATEWAY_USERNAME, GATEWAY_PASSWORD);

    if (ok) {
        Serial.println("Gateway broker connected (username/password hop le).");
        return true;
    }

    Serial.print("Gateway broker connect failed, rc=");
    Serial.println(gatewayMqttClient.state());
    return false;
}

static bool connectCoreIoTDirect() {
    if (coreiotMqttClient.connected()) {
        return true;
    }

    String clientId = "ESP32-Core-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    Serial.println("Connecting directly to CoreIoT...");

    bool ok = coreiotMqttClient.connect(clientId.c_str(), COREIOT_TOKEN, nullptr);

    if (ok) {
        Serial.println("Connected directly to CoreIoT.");
        if (!coreiotMqttClient.subscribe("v1/devices/me/rpc/request/+")) {
            coreiotMqttClient.disconnect();
            return false;
        }
        lastPublishedAttributeVersion = 0;
        return true;
    }

    Serial.print("Direct CoreIoT connect failed, rc=");
    Serial.println(coreiotMqttClient.state());
    return false;
}

static bool publishTelemetry() {
    StaticJsonDocument<1024> doc;
    ActuatorSnapshot state = actuatorsSnapshot();
    SoilReading soil = soilReading();
    AiSnapshot ai = aiSnapshot();
    doc["device_id"]   = glob_device_id;
    xSemaphoreTake(xDataMutex, portMAX_DELAY);
    bool sensorValid = glob_sensor_valid &&
                       (uint32_t)(millis() - glob_sensor_last_ms) <= SENSOR_FRESHNESS_MS;
    if (sensorValid) {
        doc["temperature"] = glob_temperature;
        doc["humidity"] = glob_humidity;
    }
    xSemaphoreGive(xDataMutex);
    doc["sensor_valid"] = sensorValid;
    doc["soil_sensor_valid"] = soil.signalValid;
    doc["soil_calibrated"] = soil.calibrated;
    if (soil.lastMs != 0 && (uint32_t)(millis() - soil.lastMs) <= SOIL_FRESHNESS_MS) {
        doc["soil_raw"] = soil.raw;
        if (soil.signalValid && soil.calibrated) {
            doc["soil_moisture"] = soil.moisturePercent;
        }
    }
    doc["ai_status"] = ai.status;
    doc["ai_irrigation_status"] = ai.irrigationStatus;
    doc["ai_heat_warning"] = ai.heatWarning;
    if (isfinite(ai.score)) doc["ai_score"] = ai.score;
    if (isfinite(ai.heatScore)) doc["ai_heat_score"] = ai.heatScore;
    if (isfinite(ai.irrigationScore)) doc["ai_irrigation_score"] = ai.irrigationScore;
    if (isfinite(ai.temperatureForecast)) doc["ai_temperature_forecast"] = ai.temperatureForecast;
    if (isfinite(ai.humidityForecast)) doc["ai_humidity_forecast"] = ai.humidityForecast;
    if (isfinite(ai.modelScore)) doc["ai_model_score"] = ai.modelScore;
    doc["fan_state"] = state.fanOn ? 1 : 0;
    doc["pump_state"] = state.pumpOn ? 1 : 0;
    doc["fan_mode"] = modeName(state.fanMode);
    doc["pump_mode"] = modeName(state.pumpMode);
    doc["fan_threshold"] = state.fanThresholdC;
    doc["pump_soil_threshold"] = state.pumpSoilThreshold;
    doc["ts"]          = millis();

    String payload;
    serializeJson(doc, payload);

    if (coreiotMqttClient.connected()) {
        bool ok = coreiotMqttClient.publish(COREIOT_TELEMETRY_TOPIC, payload.c_str());
        if (ok) Serial.println("Published directly to CoreIoT: " + payload);
        return ok;
    }
    if (gatewayMqttClient.connected()) {
        bool ok = gatewayMqttClient.publish(GATEWAY_TOPIC, payload.c_str());
        if (ok) Serial.println("Published via Gateway: " + payload);
        return ok;
    }
    return false;
}

static void publishStateAttributes() {
    if (!coreiotMqttClient.connected()) return;
    ActuatorSnapshot state = actuatorsSnapshot();
    if (state.version == lastPublishedAttributeVersion) return;

    StaticJsonDocument<384> doc;
    doc["fan_state"] = state.fanOn ? 1 : 0;
    doc["pump_state"] = state.pumpOn ? 1 : 0;
    doc["fan_mode"] = modeName(state.fanMode);
    doc["pump_mode"] = modeName(state.pumpMode);
    doc["fan_threshold"] = state.fanThresholdC;
    doc["pump_soil_threshold"] = state.pumpSoilThreshold;
    String payload;
    serializeJson(doc, payload);
    if (coreiotMqttClient.publish(COREIOT_ATTRIBUTES_TOPIC, payload.c_str())) {
        lastPublishedAttributeVersion = state.version;
    }
}

static void setup_coreiot() {
    gatewayMqttClient.setServer(GATEWAY_HOST, GATEWAY_PORT);
    coreiotMqttClient.setServer(COREIOT_SERVER, COREIOT_PORT);
    coreiotMqttClient.setCallback(rpcCallback);
    gatewayMqttClient.setBufferSize(1536);
    coreiotMqttClient.setBufferSize(1536);
    coreiotNetClient.setTimeout(2);
    coreiotMqttClient.setSocketTimeout(2);
}

void coreiot_task(void* pvParameters) {
    (void)pvParameters;

    setup_coreiot();

    while (WiFi.status() != WL_CONNECTED) {
        Serial.println("coreiot_task: waiting WiFi connection...");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    uint32_t lastCoreAttemptMs = 0;
    uint32_t lastGatewayAttemptMs = 0;
    uint32_t lastTelemetryMs = 0;
    bool triedCore = false;
    bool triedGateway = false;
    for (;;) {
        if (WiFi.status() != WL_CONNECTED) {
            if (gatewayMqttClient.connected()) {
                gatewayMqttClient.disconnect();
            }
            if (coreiotMqttClient.connected()) {
                coreiotMqttClient.disconnect();
            }
            triedCore = false;
            triedGateway = false;
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        uint32_t now = millis();
        if (!coreiotMqttClient.connected() &&
            (!triedCore || (uint32_t)(now - lastCoreAttemptMs) >= 15000)) {
            triedCore = true;
            lastCoreAttemptMs = now;
            connectCoreIoTDirect();
        }
        if (coreiotMqttClient.connected()) {
            if (gatewayMqttClient.connected()) gatewayMqttClient.disconnect();
            coreiotMqttClient.loop();
            publishStateAttributes();
        } else {
            if (!gatewayMqttClient.connected() &&
                (!triedGateway || (uint32_t)(now - lastGatewayAttemptMs) >= 10000)) {
                triedGateway = true;
                lastGatewayAttemptMs = now;
                connectGatewayBroker();
            }
            gatewayMqttClient.loop();
        }

        uint32_t interval = glob_send_interval;
        if ((uint32_t)(now - lastTelemetryMs) >= interval) {
            publishTelemetry();
            lastTelemetryMs = now;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
