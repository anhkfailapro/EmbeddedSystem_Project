function showTab(n) {
    var tabs = document.querySelectorAll('.tab');
    var contents = document.querySelectorAll('.tab-content');

    for (var i = 0; i < tabs.length; i++) {
        tabs[i].classList.remove('active');
        if (contents[i].classList.contains('active')) {
            contents[i].style.opacity = '0';
            setTimeout(
                (function(idx) {
                    return function() {
                        contents[idx].classList.remove('active');
                    };
                })(i),
                150
            );
        }
    }

    setTimeout(function() {
        tabs[n].classList.add('active');
        contents[n].classList.add('active');
        contents[n].style.opacity = '0';
        setTimeout(function() {
            contents[n].style.opacity = '1';
        }, 10);
    }, 150);
}

function togglePassword(inputId, button) {
    var input = document.getElementById(inputId);

    if (input.type === 'password') {
        input.type = 'text';
        button.setAttribute('aria-label', 'Hide password');
    } else {
        input.type = 'password';
        button.setAttribute('aria-label', 'Show password');
    }
}

function showStatus(t, m) {
    var st = document.getElementById('status');
    st.className = 'status ' + t + ' show';
    st.textContent = m;

    if (t == 'success') {
        setTimeout(function() {
            st.style.opacity = '0';
            st.style.transform = 'translateY(-10px) scale(0.95)';
            setTimeout(function() {
                st.classList.remove('show');
                st.style.opacity = '';
                st.style.transform = '';
            }, 300);
        }, 4000);
    }
}

function validateWifi() {
    var s = document.getElementById('wifi_ssid');
    var p = document.getElementById('wifi_password');
    var se = document.getElementById('wifi_ssidError');
    var pe = document.getElementById('wifi_passwordError');

    var v = s.value.trim();
    if (!v) {
        s.classList.add('error');
        se.textContent = 'SSID required!';
        se.classList.add('show');
        return false;
    }
    if (v.length > 32) {
        s.classList.add('error');
        se.textContent = 'Max 32 chars';
        se.classList.add('show');
        return false;
    }
    s.classList.remove('error');
    se.classList.remove('show');

    if (p.value.length > 64) {
        p.classList.add('error');
        pe.textContent = 'Max 64 chars';
        pe.classList.add('show');
        return false;
    }
    p.classList.remove('error');
    pe.classList.remove('show');

    return true;
}

function validateDevice() {
    var d = document.getElementById('device_id');
    var i = document.getElementById('send_interval');
    var de = document.getElementById('device_idError');
    var ie = document.getElementById('send_intervalError');

    var v = d.value.trim();
    if (!v) {
        d.classList.add('error');
        de.textContent = 'Device ID required!';
        de.classList.add('show');
        return false;
    }
    if (v.length > 32) {
        d.classList.add('error');
        de.textContent = 'Max 32 chars';
        de.classList.add('show');
        return false;
    }
    d.classList.remove('error');
    de.classList.remove('show');

    var iv = parseInt(i.value);
    if (isNaN(iv) || iv < 1000 || iv > 600000) {
        i.classList.add('error');
        ie.textContent = 'Interval must be 1000-600000 ms';
        ie.classList.add('show');
        return false;
    }
    i.classList.remove('error');
    ie.classList.remove('show');

    return true;
}

function validateAP() {
    var s = document.getElementById('ap_ssid');
    var p = document.getElementById('ap_password');
    var se = document.getElementById('ap_ssidError');
    var pe = document.getElementById('ap_passwordError');

    var v = s.value.trim();
    if (!v) {
        s.classList.add('error');
        se.textContent = 'AP SSID required!';
        se.classList.add('show');
        return false;
    }
    if (v.length > 32) {
        s.classList.add('error');
        se.textContent = 'Max 32 chars';
        se.classList.add('show');
        return false;
    }
    s.classList.remove('error');
    se.classList.remove('show');

    if (p.value.length > 64) {
        p.classList.add('error');
        pe.textContent = 'Max 64 chars';
        pe.classList.add('show');
        return false;
    }
    p.classList.remove('error');
    pe.classList.remove('show');

    return true;
}

document.getElementById('wifiForm').addEventListener('submit', async function(e) {
    e.preventDefault();
    if (!validateWifi()) return;

    var btn = document.getElementById('wifiBtn');
    var originalText = btn.textContent;
    btn.disabled = true;
    btn.innerHTML = '<span class="loading"></span>Testing...';
    showStatus('info', 'Testing connection...');

    var fd = new FormData();
    fd.append('ssid', document.getElementById('wifi_ssid').value.trim());
    fd.append('password', document.getElementById('wifi_password').value);

    try {
        var tr = await fetch('/test', { method: 'POST', body: fd });
        var trt = await tr.text();

        if (trt == 'SUCCESS') {
            var sr = await fetch('/connect', { method: 'POST', body: fd });
            var srt = await sr.text();

            if (sr.ok) {
                showStatus('success', 'WiFi configured!');
                btn.textContent = 'Connected!';
                btn.style.background = '#28a745';
            } else {
                showStatus('error', 'Error: ' + srt);
                btn.disabled = false;
                btn.textContent = originalText;
                btn.style.background = '';
            }
        } else {
            var em = '';
            switch (trt) {
                case 'SSID_NOT_FOUND':
                    em = 'Network not found';
                    break;
                case 'WRONG_PASSWORD':
                    em = 'Wrong password';
                    break;
                case 'CONNECTION_FAILED':
                    em = 'Connection failed';
                    break;
                case 'TIMEOUT':
                    em = 'Timeout';
                    break;
                default:
                    em = 'Failed: ' + trt;
            }
            showStatus('error', em);
            btn.disabled = false;
            btn.textContent = originalText;
            btn.style.background = '';
        }
    } catch (err) {
        showStatus('error', 'Error: ' + err.message);
        btn.disabled = false;
        btn.textContent = originalText;
        btn.style.background = '';
    }
});

document.getElementById('deviceForm').addEventListener('submit', async function(e) {
    e.preventDefault();
    if (!validateDevice()) return;

    var btn = document.getElementById('deviceBtn');
    var originalText = btn.textContent;
    btn.disabled = true;
    btn.innerHTML = '<span class="loading"></span>Saving...';
    showStatus('info', 'Saving device config...');

    var fd = new FormData();
    fd.append('device_id', document.getElementById('device_id').value.trim());
    fd.append('send_interval', document.getElementById('send_interval').value);

    try {
        var r = await fetch('/device', { method: 'POST', body: fd });
        var rt = await r.text();

        if (r.ok) {
            showStatus('success', 'Device config saved!');
            btn.textContent = '✓ Saved!';
            btn.style.background = 'linear-gradient(135deg, #10b981 0%, #059669 100%)';
            setTimeout(function() {
                btn.disabled = false;
                btn.textContent = originalText;
                btn.style.background = '';
            }, 2000);
        } else {
            showStatus('error', 'Error: ' + rt);
            btn.disabled = false;
            btn.textContent = originalText;
        }
    } catch (err) {
        showStatus('error', 'Error: ' + err.message);
        btn.disabled = false;
        btn.textContent = originalText;
    }
});

document.getElementById('apForm').addEventListener('submit', async function(e) {
    e.preventDefault();
    if (!validateAP()) return;

    var btn = document.getElementById('apBtn');
    var originalText = btn.textContent;
    btn.disabled = true;
    btn.innerHTML = '<span class="loading"></span>Saving...';
    showStatus('info', 'Saving AP config...');

    var fd = new FormData();
    fd.append('ap_ssid', document.getElementById('ap_ssid').value.trim());
    fd.append('ap_password', document.getElementById('ap_password').value);

    try {
        var r = await fetch('/ap', { method: 'POST', body: fd });
        var rt = await r.text();

        if (r.ok) {
            showStatus('success', 'AP config saved! Restart required.');
            btn.textContent = '✓ Saved!';
            btn.style.background = 'linear-gradient(135deg, #10b981 0%, #059669 100%)';
            setTimeout(function() {
                btn.disabled = false;
                btn.textContent = originalText;
                btn.style.background = '';
            }, 2000);
        } else {
            showStatus('error', 'Error: ' + rt);
            btn.disabled = false;
            btn.textContent = originalText;
        }
    } catch (err) {
        showStatus('error', 'Error: ' + err.message);
        btn.disabled = false;
        btn.textContent = originalText;
    }
});

document.getElementById('ledForm').addEventListener('submit', async function(e) {
    e.preventDefault();

    var btn = document.getElementById('ledBtn');
    var originalText = btn.textContent;
    btn.disabled = true;
    btn.innerHTML = '<span class="loading"></span>Saving...';
    showStatus('info', 'Updating LED state...');

    var fd = new FormData();
    var ledState = document.getElementById('led_state').checked ? '1' : '0';
    fd.append('led_state', ledState);

    try {
        var r = await fetch('/led', { method: 'POST', body: fd });
        var rt = await r.text();

        if (r.ok) {
            showStatus('success', 'LED updated successfully!');
            btn.textContent = '✓ Applied!';
            btn.style.background = 'linear-gradient(135deg, #10b981 0%, #059669 100%)';
            setTimeout(function() {
                btn.disabled = false;
                btn.textContent = originalText;
                btn.style.background = '';
            }, 1500);
        } else {
            showStatus('error', 'Error: ' + rt);
            btn.disabled = false;
            btn.textContent = originalText;
            btn.style.background = '';
        }
    } catch (err) {
        showStatus('error', 'Error: ' + err.message);
        btn.disabled = false;
        btn.textContent = originalText;
        btn.style.background = '';
    }
});

async function scanWiFi() {
    var scanBtn = document.getElementById('scanBtn');
    var scanBtnText = document.getElementById('scanBtnText');
    var wifiList = document.getElementById('wifiList');

    scanBtn.disabled = true;
    scanBtnText.textContent = 'Scanning...';
    wifiList.innerHTML = '<div class="wifi-loading">Scanning for WiFi networks...</div>';

    try {
        var response = await fetch('/scan');
        if (!response.ok) {
            throw new Error('Scan failed');
        }

        var networks = await response.json();

        if (networks.length === 0) {
            wifiList.innerHTML = '<div class="wifi-empty">No WiFi networks found. Please try again.</div>';
            scanBtn.disabled = false;
            scanBtnText.textContent = 'Scan WiFi Networks';
            return;
        }

        networks.sort(function(a, b) {
            return b.rssi - a.rssi;
        });

        var uniqueNetworks = [];
        var seenSSIDs = {};
        for (var i = 0; i < networks.length; i++) {
            var ssid = networks[i].ssid;
            if (!seenSSIDs[ssid]) {
                seenSSIDs[ssid] = true;
                uniqueNetworks.push(networks[i]);
            }
        }

        wifiList.innerHTML = '';
        uniqueNetworks.forEach(function(network) {
            var wifiItem = document.createElement('div');
            wifiItem.className = 'wifi-item';
            wifiItem.onclick = function() {
                selectWiFi(network.ssid);
            };

            var signalBars = getSignalBars(network.rssi);
            var lockIcon = network.encryption
                ? '<svg class="lock-icon" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2" ry="2"></rect><path d="M7 11V7a5 5 0 0 1 10 0v4"></path></svg>'
                : '<svg class="lock-icon open" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2" ry="2"></rect><path d="M7 11V7a5 5 0 0 1 5-5 5 5 0 0 1 5 5v4"></path></svg>';

            wifiItem.innerHTML =
                '<div class="wifi-item-content">' +
                '<div class="wifi-info">' +
                '<div class="wifi-name">' +
                escapeHtml(network.ssid) +
                '</div>' +
                '<div class="wifi-details">' +
                signalBars +
                '</div>' +
                '</div>' +
                '<div class="wifi-icons">' +
                lockIcon +
                '<svg class="arrow-icon" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12h14M12 5l7 7-7 7"></path></svg>' +
                '</div>' +
                '</div>';

            wifiList.appendChild(wifiItem);
        });

        scanBtn.disabled = false;
        scanBtnText.textContent = 'Scan WiFi Networks';
    } catch (err) {
        wifiList.innerHTML = '<div class="wifi-error">Error scanning WiFi: ' + err.message + '</div>';
        scanBtn.disabled = false;
        scanBtnText.textContent = 'Scan WiFi Networks';
    }
}

function getSignalBars(rssi) {
    var bars = '';
    var strength = '';
    var className = '';

    if (rssi >= -50) {
        bars = '▮▮▮▮';
        strength = 'Excellent';
        className = 'signal-excellent';
    } else if (rssi >= -60) {
        bars = '▮▮▮▯';
        strength = 'Good';
        className = 'signal-good';
    } else if (rssi >= -70) {
        bars = '▮▮▯▯';
        strength = 'Fair';
        className = 'signal-fair';
    } else {
        bars = '▮▯▯▯';
        strength = 'Weak';
        className = 'signal-weak';
    }

    return '<span class="signal-bars ' + className + '">' + bars + '</span> <span class="signal-text">' + strength + '</span>';
}

function selectWiFi(ssid) {
    document.getElementById('wifi_ssid').value = ssid;
    document.getElementById('wifi_ssid').focus();

    document.getElementById('wifi_password').value = '';

    var wifiItems = document.querySelectorAll('.wifi-item');
    wifiItems.forEach(function(item) {
        item.classList.remove('selected');
        if (item.textContent.includes(ssid)) {
            item.classList.add('selected');
        }
    });

    document.getElementById('wifi_ssid').scrollIntoView({ behavior: 'smooth', block: 'center' });
}

function escapeHtml(text) {
    var div = document.createElement('div');
    div.textContent = text;
    return div.innerHTML;
}

document.addEventListener('DOMContentLoaded', function() {
    var scanBtn = document.getElementById('scanBtn');
    if (scanBtn) {
        scanBtn.addEventListener('click', scanWiFi);
    }
});

window.addEventListener('load', async function() {
    try {
        var r = await fetch('/config');
        if (r.ok) {
            var d = await r.json();
            if (d.device_id) document.getElementById('device_id').value = d.device_id;
            if (d.send_interval) {
                document.getElementById('send_interval').value = d.send_interval;
            }
            if (d.ap_ssid) document.getElementById('ap_ssid').value = d.ap_ssid;
            if (d.ap_password) document.getElementById('ap_password').value = d.ap_password;
            if (typeof d.led_state !== 'undefined') {
                var ledCheckbox = document.getElementById('led_state');
                ledCheckbox.checked = d.led_state === 1;
                document.getElementById('led_stateText').textContent = ledCheckbox.checked ? 'LED is ON' : 'LED is OFF';
            }
        }
    } catch (err) {
        console.log('Failed to load config:', err);
    }
});

document.getElementById('led_state').addEventListener('change', function() {
    document.getElementById('led_stateText').textContent = this.checked ? 'LED is ON' : 'LED is OFF';
});

var actuatorState = null;
var actuatorBusy = false;
var actuatorReadId = 0;

function setActuatorInputsEnabled(enabled) {
    ['fan', 'pump'].forEach(function(device) {
        var mode = document.getElementById(device + '_mode');
        var manual = document.getElementById(device + '_state');
        var form = document.getElementById(device + 'ThresholdForm');
        mode.disabled = !enabled;
        manual.disabled = !enabled || mode.value !== 'manual';
        form.querySelector('input').disabled = !enabled;
        form.querySelector('button').disabled = !enabled;
    });
    var calibrationForm = document.getElementById('soilCalibrationForm');
    calibrationForm.querySelectorAll('input, button').forEach(function(input) {
        input.disabled = !enabled;
    });
}

function renderActuators(data) {
    actuatorState = data;
    var sensorValid = data.sensor_valid === 1 || data.sensor_valid === true;
    var sensorStatus = document.getElementById('sensorStatus');
    var soilValid = data.soil_sensor_valid === 1 || data.soil_sensor_valid === true;
    var soilCalibrated = data.soil_calibrated === 1 || data.soil_calibrated === true;
    sensorStatus.textContent = 'DHT20: ' + (sensorValid ? 'ready' : 'unavailable') +
        ' | Soil A1: ' + (soilValid ? (soilCalibrated ? 'calibrated' : 'needs calibration') : 'unavailable');
    sensorStatus.classList.toggle('sensor-unavailable', !sensorValid || !soilValid || !soilCalibrated);

    ['fan', 'pump'].forEach(function(device) {
        var mode = document.getElementById(device + '_mode');
        var manual = document.getElementById(device + '_state');
        var actual = document.getElementById(device + 'ActualState');
        var thresholdId = device === 'fan' ? 'fan_threshold' : 'pump_soil_threshold';
        var threshold = document.getElementById(thresholdId);
        var isOn = data[device + '_state'] === 1 || data[device + '_state'] === true;

        mode.value = data[device + '_mode'] === 'auto' ? 'auto' : 'manual';
        manual.checked = isOn;
        actual.textContent = isOn ? 'ON' : 'OFF';
        actual.classList.toggle('is-on', isOn);

        // Preserve a threshold value while the user is typing during the 5 s poll.
        if (document.activeElement !== threshold && data[thresholdId] !== undefined) {
            threshold.value = data[thresholdId];
        }
    });
    var soilState = document.getElementById('soilState');
    soilState.textContent = soilValid ? (soilCalibrated ? 'READY' : 'CALIBRATE') : 'UNAVAILABLE';
    document.getElementById('soilReading').textContent =
        'ADC reading: ' + (typeof data.soil_raw === 'number' ? data.soil_raw : '--') +
        (typeof data.soil_moisture === 'number' ? ' | Soil moisture: ' + data.soil_moisture.toFixed(1) + '%' : ' | Soil moisture: --');
    ['soil_dry_raw', 'soil_wet_raw'].forEach(function(id) {
        var input = document.getElementById(id);
        if (document.activeElement !== input && data[id]) input.value = data[id];
    });
    var aiState = document.getElementById('aiState');
    aiState.textContent = data.ai_status || 'UNKNOWN';
    aiState.classList.toggle('is-warning', data.ai_status === 'WARNING');
    document.getElementById('aiReading').textContent =
        'Temperature in 5 min: ' +
        (typeof data.ai_temperature_forecast === 'number' ? data.ai_temperature_forecast.toFixed(1) + ' °C' : '--') +
        ' | Humidity in 5 min: ' +
        (typeof data.ai_humidity_forecast === 'number' ? data.ai_humidity_forecast.toFixed(1) + '%' : '--') +
        ' | Irrigation: ' + (data.ai_irrigation_status || 'UNKNOWN') +
        ' | Score: ' + (typeof data.ai_score === 'number' ? data.ai_score.toFixed(2) : '--');
    setActuatorInputsEnabled(!actuatorBusy);
}

async function fetchActuators() {
    var response = await fetch('/actuators', { cache: 'no-store' });
    if (!response.ok) {
        throw new Error('Cannot read actuator state (' + response.status + ')');
    }
    return await response.json();
}

async function loadActuators(silent) {
    if (actuatorBusy) return;
    var readId = ++actuatorReadId;
    try {
        var data = await fetchActuators();
        if (readId === actuatorReadId && !actuatorBusy) renderActuators(data);
    } catch (err) {
        if (readId !== actuatorReadId || actuatorBusy) return;
        document.getElementById('sensorStatus').textContent = 'Device status unavailable';
        actuatorState = null;
        setActuatorInputsEnabled(false);
        if (!silent) showStatus('error', err.message);
    }
}

async function postActuatorField(field, value) {
    if (actuatorBusy) return;
    var pinInput = document.getElementById('control_pin');
    var controlPin = pinInput.value.trim();
    if (!/^\d{8}$/.test(controlPin)) {
        if (actuatorState) renderActuators(actuatorState);
        showStatus('error', 'Enter the 8-digit Control PIN shown in Serial Monitor.');
        pinInput.focus();
        return;
    }
    actuatorBusy = true;
    actuatorReadId++;
    setActuatorInputsEnabled(false);
    try {
        var body = new URLSearchParams();
        body.append(field, value);
        body.append('control_pin', controlPin);
        var response = await fetch('/actuators', { method: 'POST', body: body });
        if (!response.ok) {
            throw new Error((await response.text()) || 'Control request failed');
        }
        renderActuators(await fetchActuators());
        showStatus('success', 'Control updated.');
    } catch (err) {
        showStatus('error', err.message);
        try {
            renderActuators(await fetchActuators());
        } catch (refreshError) {
            document.getElementById('sensorStatus').textContent = 'Device status unavailable';
            actuatorState = null;
        }
    } finally {
        actuatorBusy = false;
        setActuatorInputsEnabled(actuatorState !== null);
    }
}

['fan', 'pump'].forEach(function(device) {
    document.getElementById(device + '_mode').addEventListener('change', function() {
        postActuatorField(device + '_mode', this.value);
    });
    document.getElementById(device + '_state').addEventListener('change', function() {
        postActuatorField(device + '_state', this.checked ? '1' : '0');
    });

    var form = document.getElementById(device + 'ThresholdForm');
    form.addEventListener('submit', function(e) {
        e.preventDefault();
        var input = form.querySelector('input');
        if (!input.reportValidity()) return;
        postActuatorField(input.id, input.value);
    });
});

document.getElementById('soilCalibrationForm').addEventListener('submit', async function(e) {
    e.preventDefault();
    if (actuatorBusy) return;
    var dry = document.getElementById('soil_dry_raw');
    var wet = document.getElementById('soil_wet_raw');
    if (!dry.reportValidity() || !wet.reportValidity()) return;
    var controlPin = document.getElementById('control_pin').value.trim();
    if (!/^\d{8}$/.test(controlPin)) {
        showStatus('error', 'Enter the 8-digit Control PIN shown in Serial Monitor.');
        return;
    }
    actuatorBusy = true;
    actuatorReadId++;
    setActuatorInputsEnabled(false);
    try {
        var body = new URLSearchParams();
        body.append('dry_raw', dry.value);
        body.append('wet_raw', wet.value);
        body.append('control_pin', controlPin);
        var response = await fetch('/soil/calibration', { method: 'POST', body: body });
        if (!response.ok) throw new Error((await response.text()) || 'Calibration failed');
        renderActuators(await fetchActuators());
        showStatus('success', 'Soil sensor calibrated.');
    } catch (err) {
        showStatus('error', err.message);
    } finally {
        actuatorBusy = false;
        setActuatorInputsEnabled(actuatorState !== null);
    }
});

loadActuators(false);
setInterval(function() { loadActuators(true); }, 5000);
