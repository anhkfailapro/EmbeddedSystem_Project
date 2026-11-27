const crypto = require('node:crypto');
const express = require('express');

const DEFAULT_LIMIT = 100;

function tokenMatches(expected, header) {
  const match = /^Bearer (.+)$/.exec(header || '');
  if (!match) {
    return false;
  }
  const a = Buffer.from(match[1]);
  const b = Buffer.from(expected);
  return a.length === b.length && crypto.timingSafeEqual(a, b);
}

function createRouter(config, store, mqttClient) {
  const router = express.Router();
  const defaultDeviceId = config.mqttTopic.split('/')[0];

  router.get('/health', (req, res) => {
    res.json({ status: 'ok', mqttConnected: mqttClient.connected, deviceOnline: store.isOnline() });
  });

  router.use((req, res, next) => {
    if (!config.apiToken || tokenMatches(config.apiToken, req.get('authorization'))) {
      return next();
    }
    res.status(401).json({ error: 'unauthorized' });
  });

  router.get('/readings/latest', (req, res) => {
    res.json(store.getLatest(defaultDeviceId));
  });

  router.get('/readings', (req, res) => {
    let limit = Number(req.query.limit);
    if (!Number.isInteger(limit) || limit < 1 || limit > config.historyMax) {
      limit = DEFAULT_LIMIT;
    }
    res.json(store.getHistory(limit));
  });

  return router;
}

module.exports = { createRouter };
