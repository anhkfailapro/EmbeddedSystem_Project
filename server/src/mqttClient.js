const mqtt = require('mqtt');

function parsePayload(buffer, maxBytes) {
  if (buffer.length > maxBytes) {
    return { error: `payload too large (${buffer.length} bytes)` };
  }
  let data;
  try {
    data = JSON.parse(buffer.toString('utf8'));
  } catch {
    return { error: 'payload is not valid JSON' };
  }
  if (data === null || typeof data !== 'object' || Array.isArray(data)) {
    return { error: 'payload is not a JSON object' };
  }
  const values = {};
  for (const [key, value] of Object.entries(data)) {
    if (typeof value === 'number' && Number.isFinite(value)) {
      values[key] = value;
    }
  }
  if (Object.keys(values).length === 0) {
    return { error: 'payload has no numeric values' };
  }
  return { values };
}

function startMqtt(config, store) {
  const client = mqtt.connect(config.mqttUrl, { reconnectPeriod: 2000 });

  client.on('connect', () => {
    console.log(`[mqtt] connected to ${config.mqttUrl}`);
    client.subscribe(config.mqttTopic, { qos: 0 }, (err) => {
      if (err) {
        console.error(`[mqtt] subscribe failed: ${err.message}`);
      } else {
        console.log(`[mqtt] subscribed to ${config.mqttTopic}`);
      }
    });
  });

  client.on('reconnect', () => console.warn('[mqtt] reconnecting...'));
  client.on('offline', () => console.warn('[mqtt] broker offline'));
  client.on('error', (err) => console.error(`[mqtt] ${err.message}`));

  client.on('message', (topic, payload) => {
    const result = parsePayload(payload, config.maxPayloadBytes);
    if (result.error) {
      console.warn(`[mqtt] ignored message on ${topic}: ${result.error}`);
      return;
    }
    const deviceId = topic.split('/')[0];
    store.add(deviceId, result.values);
    console.log(`[mqtt] ${deviceId} keys=${Object.keys(result.values).join(',')}`);
  });

  return client;
}

module.exports = { startMqtt, parsePayload };
