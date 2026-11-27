function createStore({ historyMax, onlineTimeoutMs }) {
  const history = [];
  const latest = { deviceId: null, values: {}, receivedAt: null };
  let lastReceivedMs = 0;

  function add(deviceId, values) {
    const now = new Date();
    const record = { deviceId, values, receivedAt: now.toISOString() };
    history.push(record);
    if (history.length > historyMax) {
      history.shift();
    }
    latest.deviceId = deviceId;
    Object.assign(latest.values, values);
    latest.receivedAt = record.receivedAt;
    lastReceivedMs = now.getTime();
    return record;
  }

  function isOnline() {
    return lastReceivedMs > 0 && Date.now() - lastReceivedMs <= onlineTimeoutMs;
  }

  function getLatest(defaultDeviceId) {
    return {
      deviceId: latest.deviceId || defaultDeviceId,
      values: { ...latest.values },
      receivedAt: latest.receivedAt,
      online: isOnline()
    };
  }

  function getHistory(limit) {
    return history.slice(-limit).reverse().map((record) => ({
      deviceId: record.deviceId,
      values: { ...record.values },
      receivedAt: record.receivedAt
    }));
  }

  return { add, getLatest, getHistory, isOnline };
}

module.exports = { createStore };
