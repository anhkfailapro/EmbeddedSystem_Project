# IoT Modbus System — Backend server (Member 2)

Flow: board -> MQTT (Mosquitto, topic `bkit-1/telemetry`) -> this server (memory) -> REST API -> dashboard.

Use **cmd.exe** for every command below, not PowerShell (PowerShell changes the quotes in JSON, and `curl` there is a different command).

## 1. One-time setup

1. Install Node.js 24 and Mosquitto (mosquitto.org). Check: `node -v` and `"C:\Program Files\mosquitto\mosquitto.exe" -h`.
2. Install packages (uses the exact versions in `package-lock.json`, and does not change that file):
   ```
   cd server
   npm ci
   ```
   Use `npm install <package>` only when you add or update a package on purpose, then commit the new `package-lock.json`.
3. Optional settings: create a file `server\.env` by hand. Every setting has a default, so this file is not required.

   | Name | Default | Meaning |
   |---|---|---|
   | PORT | 3000 | API port |
   | MQTT_URL | mqtt://localhost:1883 | broker address |
   | MQTT_TOPIC | bkit-1/telemetry | topic to read |
   | ONLINE_TIMEOUT_MS | 30000 | `online` becomes false after this time without data |
   | HISTORY_MAX | 1000 | records kept in memory (lost on restart) |
   | MAX_PAYLOAD_BYTES | 1024 | bigger messages are ignored |
   | API_TOKEN | (empty) | empty = no login. If set, requests need `Authorization: Bearer <API_TOKEN>` |

   Never commit `.env`. Never put a real token in a document.

## 2. Start (3 windows)

Run each window from the `iot-modbus-system` folder.

Window A – broker (stop the Mosquitto Windows service first if it already uses port 1883):
```
"C:\Program Files\mosquitto\mosquitto.exe" -c broker\mosquitto-demo.conf -v
```
Window B – server:
```
cd server
npm start
```
Expected: `[http] listening ...`, `[mqtt] connected ...`, `[mqtt] subscribed to bkit-1/telemetry`.

Window C – fake board (only when the real board is not used):
```
cd server
npm run fake-board
```

## 3. API

| Method | Path | Result |
|---|---|---|
| GET | /api/readings/latest | `{ deviceId, values, receivedAt, online }` |
| GET | /api/readings?limit=100 | array of `{ deviceId, values, receivedAt }`, newest first. limit 1–1000, a wrong limit uses 100 |
| GET | /api/health | `{ status, mqttConnected, deviceOnline }`, never needs a token |

## 4. Verify BEFORE test day (no board needed)

Run each test. `pub` below means:
`"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -t bkit-1/telemetry -m`

| # | Do | Expected |
|---|---|---|
| 1 | Start broker, server, fake board. Run `curl.exe http://localhost:3000/api/readings/latest` | `values` has temperature and humidity, `online: true` |
| 2 | Stop fake board (Ctrl+C). Wait 35 s. Call latest again | `online: false`, last values still shown |
| 3 | `pub "not json"` | Server log: `ignored message ... not valid JSON`. Server keeps running |
| 4 | `pub "{\"a\":1}"` then `pub "{\"b\":2}"` | latest `values` has both `a` and `b` |
| 5 | Restart the server, call latest before any message | `values: {}`, `receivedAt: null`, `online: false` |
| 6 | `curl.exe -I -H "Origin: http://example.com" http://localhost:3000/api/readings/latest` | Header `Access-Control-Allow-Origin: *` |
| 7 | `curl.exe "http://localhost:3000/api/readings?limit=3"` | max 3 records, newest first |
| 8 | (only if you use a token) `set API_TOKEN=<API_TOKEN>` then `npm start`. Call latest without header, then with `-H "Authorization: Bearer <API_TOKEN>"` | 401 first, 200 second |
| 9 | From your phone on the same WiFi, open `http://<LAPTOP_IP>:3000/api/health` | JSON shows. If not: firewall port 3000 or WiFi blocks devices (use phone hotspot) |

Firewall (admin cmd, once):
```
netsh advfirewall firewall add rule name="Mosquitto 1883" dir=in action=allow protocol=TCP localport=1883
netsh advfirewall firewall add rule name="IoT API 3000" dir=in action=allow protocol=TCP localport=3000
```
Find the laptop IP with `ipconfig` (WiFi adapter, IPv4). Give it to Member 1 (broker) and Member 3 (API).

## 5. Verify ON test day (real board)

Check one step at a time, in this order:
1. Broker sees the board: open a 4th window and run
   `"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -t bkit-1/# -v`.
   A message must appear every 10 s. If not, the problem is the board or WiFi, not the server.
2. Do NOT run the fake board (it uses the same topic and mixes the data).
3. Server log shows `[mqtt] bkit-1 keys=...` every 10 s. If it shows `ignored message`, read the reason and compare the real payload from step 1 with the rules: JSON object, numbers only, max 1 KB.
4. `curl.exe http://localhost:3000/api/readings/latest` shows the same numbers as the board LCD and the simulator (register value / 10).
5. Change a value in the Modbus simulator. Within about 10 s plus the dashboard poll time, latest and the dashboard change.

Things still open, to confirm on test day: payload shape (one message with many keys, or one per key; the server handles both), register count and names, board topic spelling.
