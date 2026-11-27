const express = require('express');
const cors = require('cors');
const config = require('./config');
const { createStore } = require('./store');
const { startMqtt } = require('./mqttClient');
const { createRouter } = require('./routes');

const store = createStore(config);
const mqttClient = startMqtt(config, store);

const app = express();
app.use(cors());
app.use('/api', createRouter(config, store, mqttClient));
app.use((req, res) => res.status(404).json({ error: 'not found' }));

const server = app.listen(config.port, () => {
  console.log(`[http] listening on http://0.0.0.0:${config.port}`);
  console.log(`[http] API token check: ${config.apiToken ? 'ON' : 'OFF'}`);
});

function shutdown() {
  console.log('shutting down');
  mqttClient.end(true);
  server.close(() => process.exit(0));
}

process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
