const mqtt = require('mqtt');

const url = process.env.MQTT_URL || 'mqtt://localhost:1883';
const topic = process.env.MQTT_TOPIC || 'bkit-1/telemetry';
const intervalMs = Number(process.env.FAKE_INTERVAL_MS) || 10000;

const client = mqtt.connect(url);

function round1(value) {
  return Math.round(value * 10) / 10;
}

function publish() {
  const payload = JSON.stringify({
    temperature: round1(25 + Math.random() * 5),
    humidity: round1(55 + Math.random() * 10)
  });
  client.publish(topic, payload, { qos: 0 });
  console.log(`[fake-board] ${topic} ${payload}`);
}

client.on('connect', () => {
  console.log(`[fake-board] connected to ${url}, every ${intervalMs} ms`);
  publish();
  setInterval(publish, intervalMs);
});

client.on('error', (err) => console.error(`[fake-board] ${err.message}`));
