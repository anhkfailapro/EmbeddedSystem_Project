function readInt(name, fallback) {
  const value = Number.parseInt(process.env[name], 10);
  return Number.isInteger(value) && value > 0 ? value : fallback;
}

module.exports = {
  port: readInt('PORT', 3000),
  mqttUrl: process.env.MQTT_URL || 'mqtt://localhost:1883',
  mqttTopic: process.env.MQTT_TOPIC || 'bkit-1/telemetry',
  onlineTimeoutMs: readInt('ONLINE_TIMEOUT_MS', 30000),
  historyMax: readInt('HISTORY_MAX', 1000),
  maxPayloadBytes: readInt('MAX_PAYLOAD_BYTES', 1024),
  apiToken: process.env.API_TOKEN || ''
};
