/**
 * web_ui.h
 *
 * Embedded HTML for weather station web interface
 * Contains login page and main configuration UI stored in PROGMEM
 */

#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

// Login page HTML
const char LOGIN_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Weather Station - Login</title>
    <style>
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            align-items: center;
            justify-content: center;
            padding: 20px;
        }
        .login-container {
            background: white;
            border-radius: 12px;
            box-shadow: 0 10px 40px rgba(0,0,0,0.2);
            width: 100%;
            max-width: 400px;
            padding: 40px 30px;
            text-align: center;
        }
        h1 {
            color: #333;
            font-size: 28px;
            margin-bottom: 10px;
        }
        .subtitle {
            color: #666;
            font-size: 14px;
            margin-bottom: 30px;
        }
        input {
            width: 100%;
            padding: 14px 16px;
            margin: 10px 0;
            font-size: 16px;
            border: 2px solid #e1e1e1;
            border-radius: 8px;
            transition: border-color 0.3s;
        }
        input:focus {
            outline: none;
            border-color: #667eea;
        }
        button {
            width: 100%;
            padding: 14px;
            margin-top: 10px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            border: none;
            font-size: 16px;
            font-weight: 600;
            border-radius: 8px;
            cursor: pointer;
            transition: transform 0.2s, box-shadow 0.2s;
        }
        button:hover {
            transform: translateY(-2px);
            box-shadow: 0 4px 12px rgba(102, 126, 234, 0.4);
        }
        button:active {
            transform: translateY(0);
        }
        .error {
            color: #e74c3c;
            margin-top: 15px;
            font-size: 14px;
            min-height: 20px;
        }
        .icon {
            font-size: 48px;
            margin-bottom: 20px;
        }
    </style>
</head>
<body>
    <div class="login-container">
        <div class="icon">🌤️</div>
        <h1>Weather Station</h1>
        <p class="subtitle">Enter admin password to continue</p>
        <input type="password" id="password" placeholder="Password" autofocus>
        <button onclick="login()">Login</button>
        <div id="error" class="error"></div>
    </div>

    <script>
        async function login() {
            const password = document.getElementById('password').value;
            const errorDiv = document.getElementById('error');

            if (!password) {
                errorDiv.textContent = 'Please enter a password';
                return;
            }

            try {
                const resp = await fetch('/api/login', {
                    method: 'POST',
                    headers: {'Content-Type': 'application/json'},
                    body: JSON.stringify({password}),
                    credentials: 'same-origin'  // Required to send/receive cookies
                });

                if (resp.ok) {
                    console.log('Login successful');
                    console.log('All cookies:', document.cookie);

                    // Fetch the main page content with session header
                    setTimeout(async () => {
                        const sessionId = document.cookie.match(/session=([0-9A-F]{8})/i)?.[1];
                        console.log('Fetching main page with session:', sessionId);

                        const mainPageResp = await fetch('/', {
                            credentials: 'same-origin',
                            headers: sessionId ? {'X-Session-ID': sessionId} : {}
                        });

                        if (mainPageResp.ok) {
                            const html = await mainPageResp.text();
                            console.log('Main page loaded, replacing content...');
                            document.open();
                            document.write(html);
                            document.close();
                        } else {
                            console.log('Failed to load main page:', mainPageResp.status);
                            errorDiv.textContent = 'Login error - please refresh page';
                        }
                    }, 100);
                } else {
                    errorDiv.textContent = 'Invalid password';
                }
            } catch (err) {
                errorDiv.textContent = 'Connection error';
            }
        }

        document.getElementById('password').addEventListener('keypress', (e) => {
            if (e.key === 'Enter') login();
        });
    </script>
</body>
</html>
)rawliteral";

// Main configuration UI HTML
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Weather Station - Configuration</title>
    <style>
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Arial, sans-serif;
            background: #f5f5f5;
            padding-bottom: 40px;
        }
        .header {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 20px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
        }
        .header-content {
            max-width: 900px;
            margin: 0 auto;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }
        .header h1 {
            font-size: 24px;
        }
        .logout-btn {
            background: rgba(255,255,255,0.2);
            color: white;
            border: 1px solid rgba(255,255,255,0.3);
            padding: 8px 16px;
            border-radius: 6px;
            cursor: pointer;
            font-size: 14px;
            transition: background 0.3s;
        }
        .logout-btn:hover {
            background: rgba(255,255,255,0.3);
        }
        .container {
            max-width: 900px;
            margin: 20px auto;
            padding: 0 20px;
        }
        .status-bar {
            background: white;
            border-radius: 8px;
            padding: 15px 20px;
            margin-bottom: 20px;
            box-shadow: 0 2px 8px rgba(0,0,0,0.08);
            display: flex;
            flex-wrap: wrap;
            gap: 20px;
        }
        .status-item {
            font-size: 14px;
        }
        .status-label {
            color: #666;
            font-weight: 600;
        }
        .status-value {
            color: #333;
        }
        .card {
            background: white;
            border-radius: 8px;
            padding: 25px;
            margin-bottom: 20px;
            box-shadow: 0 2px 8px rgba(0,0,0,0.08);
        }
        .card h2 {
            color: #333;
            font-size: 20px;
            margin-bottom: 20px;
            padding-bottom: 10px;
            border-bottom: 2px solid #f0f0f0;
        }
        .form-group {
            margin-bottom: 20px;
        }
        label {
            display: block;
            color: #555;
            font-weight: 600;
            margin-bottom: 8px;
            font-size: 14px;
        }
        input, select {
            width: 100%;
            padding: 12px 14px;
            font-size: 15px;
            border: 2px solid #e1e1e1;
            border-radius: 6px;
            transition: border-color 0.3s;
        }
        input:focus, select:focus {
            outline: none;
            border-color: #667eea;
        }
        .input-hint {
            font-size: 12px;
            color: #999;
            margin-top: 5px;
        }
        .btn {
            padding: 12px 24px;
            font-size: 15px;
            font-weight: 600;
            border: none;
            border-radius: 6px;
            cursor: pointer;
            transition: all 0.3s;
        }
        .btn-primary {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
        }
        .btn-primary:hover {
            transform: translateY(-2px);
            box-shadow: 0 4px 12px rgba(102, 126, 234, 0.4);
        }
        .btn-danger {
            background: #e74c3c;
            color: white;
        }
        .btn-danger:hover {
            background: #c0392b;
        }
        .message {
            padding: 12px 16px;
            border-radius: 6px;
            margin-bottom: 15px;
            font-size: 14px;
            display: none;
        }
        .message.success {
            background: #d4edda;
            color: #155724;
            border: 1px solid #c3e6cb;
        }
        .message.error {
            background: #f8d7da;
            color: #721c24;
            border: 1px solid #f5c6cb;
        }
        .danger-zone {
            border: 2px solid #e74c3c;
            border-radius: 8px;
            padding: 20px;
            background: #fff5f5;
        }
        .danger-zone h3 {
            color: #e74c3c;
            margin-bottom: 10px;
        }
        .loading {
            display: inline-block;
            width: 16px;
            height: 16px;
            border: 2px solid #f3f3f3;
            border-top: 2px solid #667eea;
            border-radius: 50%;
            animation: spin 1s linear infinite;
            margin-left: 8px;
        }
        @keyframes spin {
            0% { transform: rotate(0deg); }
            100% { transform: rotate(360deg); }
        }
        @media (max-width: 600px) {
            .header h1 {
                font-size: 20px;
            }
            .status-bar {
                flex-direction: column;
                gap: 10px;
            }
        }
    </style>
</head>
<body>
    <div class="header">
        <div class="header-content">
            <h1>🌤️ Weather Station Configuration</h1>
            <button class="logout-btn" onclick="logout()">Logout</button>
        </div>
    </div>

    <div class="container">
        <div class="status-bar" id="statusBar">
            <div class="status-item">
                <span class="status-label">Mode:</span>
                <span class="status-value" id="mode">-</span>
            </div>
            <div class="status-item">
                <span class="status-label">IP:</span>
                <span class="status-value" id="ip">-</span>
            </div>
            <div class="status-item">
                <span class="status-label">Uptime:</span>
                <span class="status-value" id="uptime">-</span>
            </div>
            <div class="status-item">
                <span class="status-label">Timezone:</span>
                <span class="status-value" id="current-timezone">-</span>
            </div>
        </div>

        <!-- WiFi Settings -->
        <div class="card">
            <h2>WiFi Settings</h2>
            <div id="wifi-message" class="message"></div>
            <div class="form-group">
                <label for="ssid">Network Name (SSID)</label>
                <input type="text" id="ssid" placeholder="Enter WiFi SSID" maxlength="31">
                <div class="input-hint">1-31 characters</div>
            </div>
            <div class="form-group">
                <label for="wifipass">Password</label>
                <input type="password" id="wifipass" placeholder="Enter WiFi password" maxlength="63">
                <div class="input-hint">Max 63 characters (leave blank to keep current)</div>
            </div>
            <button class="btn btn-primary" onclick="saveWiFi()">Save WiFi Settings</button>
        </div>

        <!-- Location Settings -->
        <div class="card">
            <h2>Location Settings</h2>
            <div id="location-message" class="message"></div>
            <div class="form-group">
                <label for="latitude">Latitude</label>
                <input type="number" id="latitude" step="0.0001" min="-90" max="90" placeholder="39.10">
                <div class="input-hint">-90 to 90</div>
            </div>
            <div class="form-group">
                <label for="longitude">Longitude</label>
                <input type="number" id="longitude" step="0.0001" min="-180" max="180" placeholder="-78.25">
                <div class="input-hint">-180 to 180</div>
            </div>
            <div class="form-group">
                <label for="timezone">Timezone (DST Auto-Detect)</label>
                <select id="timezone">
                    <option value="" disabled hidden>-- Select Timezone --</option>
                    <!-- North America -->
                    <optgroup label="North America">
                        <option value="America/New_York">New York (EST/EDT)</option>
                        <option value="America/Chicago">Chicago (CST/CDT)</option>
                        <option value="America/Denver">Denver (MST/MDT)</option>
                        <option value="America/Los_Angeles">Los Angeles (PST/PDT)</option>
                        <option value="America/Toronto">Toronto (EST/EDT)</option>
                        <option value="America/Anchorage">Anchorage (AKST/AKDT)</option>
                    </optgroup>
                    <!-- South America -->
                    <optgroup label="South America">
                        <option value="America/Sao_Paulo">São Paulo (BRT/BRST)</option>
                        <option value="America/Argentina/Buenos_Aires">Buenos Aires (ART)</option>
                    </optgroup>
                    <!-- Europe -->
                    <optgroup label="Europe">
                        <option value="Europe/London">London (GMT/BST)</option>
                        <option value="Europe/Paris">Paris (CET/CEST)</option>
                        <option value="Europe/Berlin">Berlin (CET/CEST)</option>
                        <option value="Europe/Athens">Athens (EET/EEST)</option>
                    </optgroup>
                    <!-- Asia -->
                    <optgroup label="Asia">
                        <option value="Asia/Shanghai">Shanghai (CST)</option>
                        <option value="Asia/Hong_Kong">Hong Kong (HKT)</option>
                        <option value="Asia/Tokyo">Tokyo (JST)</option>
                        <option value="Asia/Seoul">Seoul (KST)</option>
                        <option value="Asia/Singapore">Singapore (SGT)</option>
                        <option value="Asia/Bangkok">Bangkok (ICT)</option>
                        <option value="Asia/Jakarta">Jakarta (WIB)</option>
                        <option value="Asia/Kolkata">India (IST)</option>
                        <option value="Asia/Karachi">Pakistan (PKT)</option>
                        <option value="Asia/Dubai">Dubai (GST)</option>
                        <option value="Asia/Dhaka">Dhaka (BST)</option>
                    </optgroup>
                    <!-- Oceania -->
                    <optgroup label="Oceania">
                        <option value="Australia/Sydney">Sydney (AEST/AEDT)</option>
                        <option value="Australia/Melbourne">Melbourne (AEST/AEDT)</option>
                        <option value="Australia/Brisbane">Brisbane (AEST)</option>
                        <option value="Australia/Perth">Perth (AWST)</option>
                        <option value="Pacific/Auckland">Auckland (NZST/NZDT)</option>
                        <option value="Pacific/Fiji">Fiji (FJT)</option>
                    </optgroup>
                    <!-- Other -->
                    <optgroup label="Other">
                        <option value="Europe/Moscow">Moscow (MSK)</option>
                        <option value="Africa/Cairo">Cairo (EET)</option>
                        <option value="Africa/Johannesburg">East Africa (EAT)</option>
                        <option value="Atlantic/Azores">Azores (AZOT/AZOST)</option>
                    </optgroup>
                </select>
                <div class="input-hint">Automatically adjusts for DST in your region</div>
            </div>
            <button class="btn btn-primary" onclick="saveLocation()">Save Location</button>
        </div>

        <!-- Display Units -->
        <div class="card">
            <h2>Display Units</h2>
            <div id="units-message" class="message"></div>
            <div class="form-group">
                <label for="temp-unit">Temperature Unit</label>
                <select id="temp-unit">
                    <option value="C">Celsius (°C)</option>
                    <option value="F">Fahrenheit (°F)</option>
                </select>
            </div>
            <div class="form-group">
                <label for="wind-unit">Wind Speed Unit</label>
                <select id="wind-unit">
                    <option value="K">Kilometers per hour (km/h)</option>
                    <option value="M">Miles per hour (mph)</option>
                </select>
            </div>
            <button class="btn btn-primary" onclick="saveUnits()">Save Units</button>
        </div>

        <!-- Admin Password -->
        <div class="card">
            <h2>Admin Password</h2>
            <div id="password-message" class="message"></div>
            <div class="form-group">
                <label for="new-password">New Password</label>
                <input type="password" id="new-password" placeholder="Enter new password" maxlength="31">
                <div class="input-hint">1-31 characters</div>
            </div>
            <div class="form-group">
                <label for="confirm-password">Confirm Password</label>
                <input type="password" id="confirm-password" placeholder="Confirm new password" maxlength="31">
            </div>
            <button class="btn btn-primary" onclick="savePassword()">Change Password</button>
        </div>

        <!-- Network Discovery (mDNS) -->
        <div class="card">
            <h2>Network Discovery</h2>
            <div id="mdns-message" class="message"></div>
            <div class="form-group">
                <label for="mdns-hostname">Device Hostname</label>
                <input type="text" id="mdns-hostname" placeholder="weatherstation" maxlength="31">
                <div class="input-hint">Access at http://[hostname].local/ (alphanumeric and hyphens only)</div>
            </div>
            <div class="form-group">
                <label for="mdns-toggle">Enable mDNS (Avahi/Bonjour)</label>
                <select id="mdns-toggle">
                    <option value="true">Enabled</option>
                    <option value="false">Disabled</option>
                </select>
                <div class="input-hint">Requires reboot to take effect</div>
            </div>
            <button class="btn btn-primary" onclick="saveHostname()">Save Hostname</button>
            <button class="btn btn-primary" onclick="saveMDNS()">Save mDNS Setting</button>
        </div>

        <!-- System Control -->
        <div class="card">
            <h2>System Control</h2>
            <div id="reboot-message" class="message"></div>
            <p style="margin: 10px 0; color: #666;">Reboot the device to apply configuration changes or troubleshoot issues.</p>
            <button class="btn btn-primary" onclick="rebootDevice()">Reboot Device</button>
        </div>

        <!-- Firmware Update -->
        <div class="card">
            <h2>Firmware Update</h2>
            <div id="firmware-message" class="message"></div>
            <p style="margin: 10px 0; color: #666;">Update the device firmware with a new .bin file. Device will reboot automatically after successful update.</p>

            <div class="firmware-upload-area" id="firmware-upload-area" style="
                border: 2px dashed #ccc;
                border-radius: 8px;
                padding: 30px;
                text-align: center;
                cursor: pointer;
                transition: all 0.3s ease;
                margin: 15px 0;
                background-color: #f9f9f9;
            ">
                <div id="upload-icon" style="font-size: 40px; margin-bottom: 10px;">📁</div>
                <p style="margin: 10px 0; font-weight: bold; color: #333;">Click to select or drag &amp; drop firmware file</p>
                <p style="margin: 5px 0; color: #666; font-size: 12px;">Only .bin files accepted (max 3MB)</p>
                <input type="file" id="firmware-file" accept=".bin" style="display: none;" onchange="selectFirmwareFile(event)">
            </div>

            <div id="firmware-progress-container" style="display: none; margin: 20px 0;">
                <div style="margin: 10px 0;">
                    <span id="firmware-status" style="font-weight: bold; color: #333;">Uploading...</span>
                    <span id="firmware-percent" style="float: right; color: #666;">0%</span>
                </div>
                <div style="
                    width: 100%;
                    height: 24px;
                    background-color: #e0e0e0;
                    border-radius: 4px;
                    overflow: hidden;
                    margin: 10px 0;
                ">
                    <div id="firmware-progress-bar" style="
                        width: 0%;
                        height: 100%;
                        background: linear-gradient(90deg, #4CAF50, #45a049);
                        transition: width 0.3s ease;
                    "></div>
                </div>
                <div id="firmware-details" style="font-size: 12px; color: #666; margin-top: 10px;">
                    <div>Uploaded: <span id="firmware-bytes">0</span> / <span id="firmware-total">0</span> bytes</div>
                </div>
            </div>

            <button class="btn btn-primary" id="firmware-upload-btn" onclick="uploadFirmware()" style="display: none;">Upload Firmware</button>
            <button class="btn btn-danger" id="firmware-cancel-btn" onclick="cancelFirmwareUpload()" style="display: none;">Cancel Upload</button>
        </div>

        <!-- Factory Reset -->
        <div class="card">
            <h2>Danger Zone</h2>
            <div class="danger-zone">
                <h3>⚠️ Factory Reset</h3>
                <p style="margin: 10px 0; color: #666;">This will reset all settings to defaults and reboot the device. This action cannot be undone.</p>
                <button class="btn btn-danger" onclick="factoryReset()">Factory Reset</button>
            </div>
        </div>
    </div>

    <script>
        // Mapping of IANA timezone names for DST-aware regions
        // These timezones have automatic DST detection
        const TIMEZONE_NAMES = [
            "America/New_York",
            "America/Chicago",
            "America/Denver",
            "America/Los_Angeles",
            "America/Toronto",
            "America/Anchorage",
            "America/Sao_Paulo",
            "America/Argentina/Buenos_Aires",
            "Europe/London",
            "Europe/Paris",
            "Europe/Berlin",
            "Europe/Athens",
            "Europe/Moscow",
            "Asia/Shanghai",
            "Asia/Hong_Kong",
            "Asia/Tokyo",
            "Asia/Seoul",
            "Asia/Singapore",
            "Asia/Bangkok",
            "Asia/Jakarta",
            "Asia/Kolkata",
            "Asia/Karachi",
            "Asia/Dubai",
            "Asia/Dhaka",
            "Africa/Cairo",
            "Africa/Johannesburg",
            "Australia/Sydney",
            "Australia/Melbourne",
            "Australia/Brisbane",
            "Australia/Perth",
            "Pacific/Auckland",
            "Pacific/Fiji",
            "Atlantic/Azores"
        ];

        // Load status on page load
        window.addEventListener('DOMContentLoaded', loadStatus);

        // Auto-refresh status every 30 seconds
        setInterval(loadStatus, 30000);

        // Helper function to get session ID from cookie
        function getSessionId() {
            const match = document.cookie.match(/session=([0-9A-F]{8})/i);
            return match ? match[1] : null;
        }

        // Helper function to check if a timezone name is valid
        function isValidTimezone(tz_name) {
            return TIMEZONE_NAMES.includes(tz_name);
        }

        async function loadStatus() {
            try {
                const sessionId = getSessionId();
                const headers = {};
                if (sessionId) {
                    headers['X-Session-ID'] = sessionId;
                }

                const resp = await fetch('/status', {
                    credentials: 'same-origin',
                    headers: headers
                });
                if (!resp.ok) {
                    if (resp.status === 401) {
                        window.location.href = '/';
                    }
                    return;
                }

                const data = await resp.json();

                // Update status bar
                document.getElementById('mode').textContent = data.mode;
                document.getElementById('ip').textContent = data.ip;
                document.getElementById('uptime').textContent = formatUptime(data.uptime);
                document.getElementById('current-timezone').textContent = data.timezone_name || '-';

                // Populate form fields
                document.getElementById('ssid').value = data.wifi_ssid || '';
                document.getElementById('latitude').value = data.latitude || '';
                document.getElementById('longitude').value = data.longitude || '';
                document.getElementById('timezone').value = data.timezone_name || '';
                document.getElementById('temp-unit').value = data.temp_unit || 'F';
                document.getElementById('wind-unit').value = data.wind_unit || 'M';
                document.getElementById('mdns-hostname').value = data.mdns_hostname || 'weatherstation';
                document.getElementById('mdns-toggle').value = data.mdns_enabled ? 'true' : 'false';
            } catch (err) {
                console.error('Failed to load status:', err);
            }
        }

        function formatUptime(seconds) {
            const days = Math.floor(seconds / 86400);
            const hours = Math.floor((seconds % 86400) / 3600);
            const mins = Math.floor((seconds % 3600) / 60);

            if (days > 0) return `${days}d ${hours}h ${mins}m`;
            if (hours > 0) return `${hours}h ${mins}m`;
            return `${mins}m`;
        }

        function showMessage(elementId, message, isError = false) {
            const el = document.getElementById(elementId);
            el.textContent = message;
            el.className = 'message ' + (isError ? 'error' : 'success');
            el.style.display = 'block';

            setTimeout(() => {
                el.style.display = 'none';
            }, 5000);
        }

        async function saveWiFi() {
            const ssid = document.getElementById('ssid').value;
            const password = document.getElementById('wifipass').value;

            if (!ssid) {
                showMessage('wifi-message', 'SSID is required', true);
                return;
            }

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/wifi', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({ssid, password}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('wifi-message', result.message || 'WiFi settings saved! Please reboot the device.');
                    document.getElementById('wifipass').value = ''; // Clear password field
                } else {
                    showMessage('wifi-message', result.error || 'Failed to save', true);
                }
            } catch (err) {
                showMessage('wifi-message', 'Network error: ' + err.message, true);
            }
        }

        async function saveLocation() {
            const latitude = parseFloat(document.getElementById('latitude').value);
            const longitude = parseFloat(document.getElementById('longitude').value);
            const timezone_name = document.getElementById('timezone').value;

            if (isNaN(latitude) || isNaN(longitude) || !timezone_name) {
                showMessage('location-message', 'All fields are required (including timezone)', true);
                return;
            }

            if (!isValidTimezone(timezone_name)) {
                showMessage('location-message', 'Selected timezone is not valid', true);
                return;
            }

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                // Send timezone name (server will auto-calculate offset with DST)
                const resp = await fetch('/api/location', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({latitude, longitude, timezone_name}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('location-message', result.message || 'Location saved with auto DST detection! Reboot required.');
                } else {
                    showMessage('location-message', result.error || 'Failed to save', true);
                }
            } catch (err) {
                showMessage('location-message', 'Network error: ' + err.message, true);
            }
        }

        async function saveUnits() {
            const temp_unit = document.getElementById('temp-unit').value;
            const wind_unit = document.getElementById('wind-unit').value;

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/units', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({temp_unit, wind_unit}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('units-message', result.message || 'Units saved! Reboot required.');
                } else {
                    showMessage('units-message', result.error || 'Failed to save', true);
                }
            } catch (err) {
                showMessage('units-message', 'Network error: ' + err.message, true);
            }
        }

        async function savePassword() {
            const password = document.getElementById('new-password').value;
            const confirm = document.getElementById('confirm-password').value;

            if (!password || !confirm) {
                showMessage('password-message', 'Both fields are required', true);
                return;
            }

            if (password !== confirm) {
                showMessage('password-message', 'Passwords do not match', true);
                return;
            }

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/password', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({password, confirm}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('password-message', 'Password changed successfully!');
                    document.getElementById('new-password').value = '';
                    document.getElementById('confirm-password').value = '';
                } else {
                    showMessage('password-message', result.error || 'Failed to change password', true);
                }
            } catch (err) {
                showMessage('password-message', 'Network error: ' + err.message, true);
            }
        }

        async function saveHostname() {
            const hostname = document.getElementById('mdns-hostname').value.trim();

            if (!hostname) {
                showMessage('mdns-message', 'Hostname is required', true);
                return;
            }

            // Validate hostname format
            if (!/^[a-zA-Z0-9-]+$/.test(hostname)) {
                showMessage('mdns-message', 'Hostname can only contain letters, numbers, and hyphens', true);
                return;
            }

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/hostname', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({hostname}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('mdns-message', result.message || 'Hostname saved! Reboot required.');
                } else {
                    showMessage('mdns-message', result.error || 'Failed to save', true);
                }
            } catch (err) {
                showMessage('mdns-message', 'Network error: ' + err.message, true);
            }
        }

        async function saveMDNS() {
            const enabled = document.getElementById('mdns-toggle').value === 'true';

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/mdns', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({enabled}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('mdns-message', result.message || 'mDNS setting saved! Reboot required.');
                } else {
                    showMessage('mdns-message', result.error || 'Failed to save', true);
                }
            } catch (err) {
                showMessage('mdns-message', 'Network error: ' + err.message, true);
            }
        }

        async function rebootDevice() {
            if (!confirm('Are you sure you want to reboot the device? This will apply all pending configuration changes.')) {
                return;
            }

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/reboot', {
                    method: 'POST',
                    headers: headers,
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    showMessage('reboot-message', 'Device is rebooting... Page will reload in 10 seconds.');
                    // Reload page after device reboots
                    setTimeout(() => {
                        window.location.reload();
                    }, 10000);
                } else {
                    showMessage('reboot-message', result.error || 'Failed to reboot', true);
                }
            } catch (err) {
                showMessage('reboot-message', 'Reboot initiated. Page will reload in 10 seconds.');
                setTimeout(() => {
                    window.location.reload();
                }, 10000);
            }
        }

        // Firmware update variables
        let firmwareFile = null;
        let isUploading = false;

        // Setup drag and drop for firmware
        document.addEventListener('DOMContentLoaded', function() {
            const uploadArea = document.getElementById('firmware-upload-area');
            if (!uploadArea) return;

            // Click to select file
            uploadArea.addEventListener('click', () => {
                document.getElementById('firmware-file').click();
            });

            // Drag and drop
            uploadArea.addEventListener('dragover', (e) => {
                e.preventDefault();
                uploadArea.style.borderColor = '#4CAF50';
                uploadArea.style.backgroundColor = '#f0f8f0';
            });

            uploadArea.addEventListener('dragleave', () => {
                uploadArea.style.borderColor = '#ccc';
                uploadArea.style.backgroundColor = '#f9f9f9';
            });

            uploadArea.addEventListener('drop', (e) => {
                e.preventDefault();
                uploadArea.style.borderColor = '#ccc';
                uploadArea.style.backgroundColor = '#f9f9f9';

                const files = e.dataTransfer.files;
                if (files.length > 0) {
                    const file = files[0];
                    if (file.name.endsWith('.bin')) {
                        selectFirmwareFileObject(file);
                    } else {
                        showMessage('firmware-message', 'Only .bin files are accepted', true);
                    }
                }
            });
        });

        function selectFirmwareFile(event) {
            const file = event.target.files[0];
            if (file) {
                selectFirmwareFileObject(file);
            }
        }

        function selectFirmwareFileObject(file) {
            // Validate file size (max 3MB)
            const maxSize = 3 * 1024 * 1024;  // 3MB
            if (file.size > maxSize) {
                showMessage('firmware-message', `File too large. Maximum size is 3MB (yours is ${(file.size / 1024 / 1024).toFixed(2)}MB)`, true);
                return;
            }

            if (!file.name.endsWith('.bin')) {
                showMessage('firmware-message', 'Only .bin files are accepted', true);
                return;
            }

            firmwareFile = file;
            document.getElementById('firmware-upload-area').style.display = 'none';
            document.getElementById('firmware-upload-btn').style.display = 'inline-block';

            showMessage('firmware-message', `Selected: ${file.name} (${(file.size / 1024).toFixed(2)} KB)`);
        }

        async function uploadFirmware() {
            if (!firmwareFile) {
                showMessage('firmware-message', 'Please select a firmware file first', true);
                return;
            }

            if (isUploading) {
                showMessage('firmware-message', 'Upload already in progress', true);
                return;
            }

            isUploading = true;
            document.getElementById('firmware-upload-btn').style.display = 'none';
            document.getElementById('firmware-cancel-btn').style.display = 'inline-block';
            document.getElementById('firmware-progress-container').style.display = 'block';
            document.getElementById('firmware-status').textContent = 'Uploading firmware...';
            showMessage('firmware-message', 'Uploading ' + (firmwareFile.size / 1024).toFixed(0) + ' KB...');

            try {
                console.log('Uploading firmware: ' + firmwareFile.name + ' (' + firmwareFile.size + ' bytes)');

                // Create FormData for multipart/form-data upload
                const formData = new FormData();
                formData.append('firmware', firmwareFile);

                // Upload with session authentication
                const sessionId = getSessionId();
                const options = {
                    method: 'POST',
                    body: formData
                };

                if (sessionId) {
                    options.headers = {
                        'X-Session-ID': sessionId
                    };
                }

                const response = await fetch('/api/firmware', options);

                console.log('Response status: ' + response.status);

                // Update progress
                document.getElementById('firmware-progress-bar').style.width = '100%';
                document.getElementById('firmware-percent').textContent = '100%';
                document.getElementById('firmware-bytes').textContent = (firmwareFile.size / 1024).toFixed(0);
                document.getElementById('firmware-total').textContent = (firmwareFile.size / 1024).toFixed(0);

                if (!response.ok) {
                    const errorText = await response.text();
                    console.error('Error response: ' + errorText);
                    showMessage('firmware-message', 'Upload failed: HTTP ' + response.status, true);
                    isUploading = false;
                    document.getElementById('firmware-upload-btn').style.display = 'inline-block';
                    document.getElementById('firmware-cancel-btn').style.display = 'none';
                    return;
                }

                const result = await response.json();
                console.log('Upload result:', result);

                if (result.status === 'error') {
                    showMessage('firmware-message', 'Error: ' + (result.error || 'Unknown error'), true);
                    isUploading = false;
                    document.getElementById('firmware-upload-btn').style.display = 'inline-block';
                    document.getElementById('firmware-cancel-btn').style.display = 'none';
                    return;
                }

                // Success!
                document.getElementById('firmware-status').textContent = 'Update successful! Device rebooting...';
                showMessage('firmware-message', 'Firmware update complete. Device is rebooting...');
                document.getElementById('firmware-upload-btn').style.display = 'none';
                document.getElementById('firmware-cancel-btn').style.display = 'none';

                // Show reconnection message after delay
                setTimeout(() => {
                    showMessage('firmware-message', 'Device should be back online in 30 seconds. Refresh the page to reconnect.');
                }, 5000);

            } catch (error) {
                console.error('Upload error:', error);
                showMessage('firmware-message', 'Upload failed: ' + error.message, true);
                isUploading = false;
                document.getElementById('firmware-upload-btn').style.display = 'inline-block';
                document.getElementById('firmware-cancel-btn').style.display = 'none';
            }
        }

        function cancelFirmwareUpload() {
            if (confirm('Cancel firmware upload?')) {
                isUploading = false;
                firmwareFile = null;
                document.getElementById('firmware-upload-area').style.display = 'block';
                document.getElementById('firmware-upload-btn').style.display = 'none';
                document.getElementById('firmware-cancel-btn').style.display = 'none';
                document.getElementById('firmware-progress-container').style.display = 'none';
                document.getElementById('firmware-progress-bar').style.width = '0%';
                document.getElementById('firmware-percent').textContent = '0%';
                showMessage('firmware-message', 'Upload cancelled');
            }
        }

        async function factoryReset() {
            if (!confirm('Are you sure you want to factory reset this device? All settings will be lost.')) {
                return;
            }

            if (!confirm('This action CANNOT be undone. The device will reboot. Continue?')) {
                return;
            }

            try {
                const sessionId = getSessionId();
                const headers = {'Content-Type': 'application/json'};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                const resp = await fetch('/api/reset', {
                    method: 'POST',
                    headers: headers,
                    body: JSON.stringify({confirm: 'RESET'}),
                    credentials: 'same-origin'
                });

                const result = await resp.json();

                if (resp.ok) {
                    alert('Factory reset complete. Device is rebooting...');
                    window.location.href = '/';
                } else {
                    alert('Error: ' + (result.error || 'Failed to reset'));
                }
            } catch (err) {
                alert('Network error: ' + err.message);
            }
        }

        async function logout() {
            try {
                const sessionId = getSessionId();
                const headers = {};
                if (sessionId) headers['X-Session-ID'] = sessionId;

                await fetch('/api/logout', {
                    credentials: 'same-origin',
                    headers: headers
                });
                window.location.href = '/';
            } catch (err) {
                console.error('Logout error:', err);
                window.location.href = '/';
            }
        }
    </script>
</body>
</html>
)rawliteral";

#endif // WEB_UI_H
