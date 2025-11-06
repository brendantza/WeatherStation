/**
 * WebServerManager.cpp
 *
 * Implementation of web server and configuration interface
 */

#include "WebServerManager.h"
#include "web_ui.h"
#include "DSTRules.h"
#include <WiFi.h>

// Session expiry duration (24 hours in milliseconds)
const unsigned long SESSION_EXPIRY_MS = 86400000;

// Maximum concurrent sessions (memory constraint)
const uint8_t MAX_SESSIONS = 3;

/**
 * Initialize and start the web server
 */
void WebServerManager::begin(ConfigManager* configMgr, uint16_t port) {
    this->configMgr = configMgr;

    // Tell server to collect our custom headers
    const char* headerKeys[] = {"Cookie", "X-Session-ID"};
    server.collectHeaders(headerKeys, 2);

    // Register route handlers
    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/status", HTTP_GET, [this]() { handleStatus(); });
    server.on("/api/login", HTTP_POST, [this]() { handleLogin(); });
    server.on("/api/logout", HTTP_GET, [this]() { handleLogout(); });
    server.on("/api/wifi", HTTP_POST, [this]() { handleWiFiUpdate(); });
    server.on("/api/location", HTTP_POST, [this]() { handleLocationUpdate(); });
    server.on("/api/units", HTTP_POST, [this]() { handleUnitsUpdate(); });
    server.on("/api/password", HTTP_POST, [this]() { handlePasswordUpdate(); });
    server.on("/api/mdns", HTTP_POST, [this]() { handleMDNSUpdate(); });
    server.on("/api/hostname", HTTP_POST, [this]() { handleHostnameUpdate(); });
    server.on("/api/reboot", HTTP_POST, [this]() { handleReboot(); });
    server.on("/api/reset", HTTP_POST, [this]() { handleFactoryReset(); });
    // Firmware upload with streaming handler to avoid buffering entire file
    server.on("/api/firmware", HTTP_POST,
        [this]() { handleFirmwareUpload(); },
        [this]() { handleFirmwareUploadData(); }
    );
    server.on("/api/firmware/status", HTTP_GET, [this]() { handleFirmwareStatus(); });
    server.onNotFound([this]() { handleNotFound(); });

    // Start server
    server.begin(port);

    Serial.printf("Web server started on port %d\n", port);
    if (WiFi.getMode() == WIFI_STA) {
        Serial.printf("Access UI at: http://%s/\n", WiFi.localIP().toString().c_str());
    }
}

/**
 * Handle incoming HTTP requests
 */
void WebServerManager::handleClient() {
    pruneExpiredSessions();
    server.handleClient();
}

/**
 * Stop the web server
 */
void WebServerManager::stop() {
    server.stop();
    sessions.clear();
    Serial.println("Web server stopped");
}

/**
 * Check if current request is authenticated
 */
bool WebServerManager::checkAuth() {
    String sessionStr = "";
    uint32_t sessionId = 0;

    // Debug: Print ALL headers
    Serial.printf("checkAuth: Headers count: %d\n", server.headers());
    for (int i = 0; i < server.headers(); i++) {
        Serial.printf("  Header[%d]: %s = %s\n", i, server.headerName(i).c_str(), server.header(i).c_str());
    }

    // Try custom header first (workaround for browser cookie issues)
    if (server.hasHeader("X-Session-ID")) {
        sessionStr = server.header("X-Session-ID");
        sessionId = strtoul(sessionStr.c_str(), NULL, 16);
        Serial.printf("checkAuth: Found X-Session-ID header: %s (0x%08X)\n", sessionStr.c_str(), sessionId);
    }
    // Fall back to Cookie header
    else if (server.hasHeader("Cookie")) {
        String cookie = server.header("Cookie");
        Serial.printf("checkAuth: Cookie header: %s\n", cookie.c_str());

        // Extract session ID from cookie
        int idx = cookie.indexOf("session=");
        if (idx == -1) {
            Serial.println("checkAuth: No session= found in cookie");
            return false;
        }

        sessionStr = cookie.substring(idx + 8, idx + 16);
        sessionId = strtoul(sessionStr.c_str(), NULL, 16);
        Serial.printf("checkAuth: Checking session ID: %08X\n", sessionId);
    }
    else {
        Serial.println("checkAuth: No Cookie or X-Session-ID header found");
        return false;
    }

    // Check if session exists and is valid
    unsigned long now = millis();
    for (auto& session : sessions) {
        if (session.sessionId == sessionId &&
            session.authenticated &&
            session.expiry > now) {
            Serial.println("checkAuth: Session valid!");
            return true;
        }
    }

    Serial.printf("checkAuth: Session invalid (active sessions: %d)\n", sessions.size());
    return false;
}

/**
 * Create new authenticated session
 */
uint32_t WebServerManager::createSession() {
    // Generate random session ID
    uint32_t sessionId = esp_random();

    // Create session
    WebSession session = {
        .sessionId = sessionId,
        .expiry = millis() + SESSION_EXPIRY_MS,
        .authenticated = true
    };

    // Enforce max sessions limit
    if (sessions.size() >= MAX_SESSIONS) {
        sessions.erase(sessions.begin());  // Remove oldest
    }

    sessions.push_back(session);

    Serial.printf("Session created: %08X from %s\n", sessionId, getClientIP().c_str());
    return sessionId;
}

/**
 * Remove expired sessions
 */
void WebServerManager::pruneExpiredSessions() {
    unsigned long now = millis();

    // Remove expired sessions
    sessions.erase(
        std::remove_if(sessions.begin(), sessions.end(),
            [now](const WebSession& s) { return s.expiry < now; }),
        sessions.end()
    );
}

/**
 * Serve main UI or login page
 */
void WebServerManager::handleRoot() {
    if (checkAuth()) {
        // Authenticated - serve main UI
        server.send(200, "text/html", INDEX_HTML);
    } else {
        // Not authenticated - serve login page
        server.send(200, "text/html", LOGIN_HTML);
    }
}

/**
 * Return current configuration as JSON
 */
void WebServerManager::handleStatus() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    // Load current config
    WeatherConfig config;
    if (!configMgr->loadConfig(config)) {
        server.send(500, "application/json", "{\"error\":\"Failed to load config\"}");
        return;
    }

    // Build JSON response
    DynamicJsonDocument doc(512);

    // Network info
    doc["mode"] = (WiFi.getMode() == WIFI_AP) ? "AP" : "Station";
    doc["ip"] = WiFi.localIP().toString();
    doc["uptime"] = millis() / 1000;

    // Configuration
    doc["wifi_ssid"] = config.wifi_ssid;
    doc["latitude"] = config.latitude;
    doc["longitude"] = config.longitude;
    doc["timezone_offset"] = config.timezone_offset;
    doc["timezone_name"] = config.timezone_name;
    doc["temp_unit"] = String(config.temp_unit);
    doc["wind_unit"] = String(config.wind_unit);
    doc["ntp_server"] = config.ntp_server;
    doc["mdns_enabled"] = config.mdns_enabled;
    doc["mdns_hostname"] = config.mdns_hostname;

    String response;
    serializeJson(doc, response);
    server.send(200, "application/json", response);
}

/**
 * Process login request
 */
void WebServerManager::handleLogin() {
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    String password = doc["password"].as<String>();

    // Load config to check password
    WeatherConfig config;
    if (!configMgr->loadConfig(config)) {
        server.send(500, "application/json", "{\"error\":\"Config error\"}");
        return;
    }

    // Validate password
    if (password == String(config.admin_password)) {
        uint32_t sessionId = createSession();

        // Set session cookie
        char cookie[120];
        sprintf(cookie, "session=%08X; Path=/; Max-Age=86400; SameSite=Lax", sessionId);
        server.sendHeader("Set-Cookie", cookie);
        server.send(200, "application/json", "{\"status\":\"ok\"}");

        Serial.printf("Login successful from %s, session=%08X, cookie=%s\n", getClientIP().c_str(), sessionId, cookie);
    } else {
        server.send(401, "application/json", "{\"error\":\"Invalid password\"}");
        Serial.printf("Login failed from %s\n", getClientIP().c_str());
    }
}

/**
 * Clear session (logout)
 */
void WebServerManager::handleLogout() {
    if (server.hasHeader("Cookie")) {
        String cookie = server.header("Cookie");
        int idx = cookie.indexOf("session=");
        if (idx != -1) {
            String sessionStr = cookie.substring(idx + 8, idx + 16);
            uint32_t sessionId = strtoul(sessionStr.c_str(), NULL, 16);

            // Remove session
            sessions.erase(
                std::remove_if(sessions.begin(), sessions.end(),
                    [sessionId](const WebSession& s) { return s.sessionId == sessionId; }),
                sessions.end()
            );

            Serial.printf("Session logged out: %08X\n", sessionId);
        }
    }

    // Clear cookie
    server.sendHeader("Set-Cookie", "session=; Max-Age=0");
    server.send(200, "application/json", "{\"status\":\"ok\"}");
}

/**
 * Update WiFi settings
 */
void WebServerManager::handleWiFiUpdate() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    String ssid = doc["ssid"].as<String>();
    String password = doc["password"].as<String>();

    // Validate input
    if (ssid.length() == 0 || ssid.length() > 31) {
        server.send(400, "application/json", "{\"error\":\"SSID must be 1-31 characters\"}");
        return;
    }

    if (password.length() > 63) {
        server.send(400, "application/json", "{\"error\":\"Password must be max 63 characters\"}");
        return;
    }

    // Update configuration
    if (configMgr->updateWiFi(ssid.c_str(), password.c_str())) {
        server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"WiFi settings saved. Reboot required.\"}");
        Serial.printf("WiFi updated: SSID=%s\n", ssid.c_str());
    } else {
        server.send(500, "application/json", "{\"error\":\"Failed to save WiFi settings\"}");
    }
}

/**
 * Update location settings
 */
void WebServerManager::handleLocationUpdate() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    float latitude = doc["latitude"].as<float>();
    float longitude = doc["longitude"].as<float>();

    // Check if timezone_name or timezone_offset is provided
    bool has_tz_name = doc.containsKey("timezone_name") && !doc["timezone_name"].isNull();
    bool has_tz_offset = doc.containsKey("timezone_offset");

    const char* timezone_name = has_tz_name ? doc["timezone_name"].as<const char*>() : "";
    int timezone_offset = has_tz_offset ? doc["timezone_offset"].as<int>() : 0;

    // Validate input
    if (latitude < -90 || latitude > 90) {
        server.send(400, "application/json", "{\"error\":\"Latitude must be -90 to 90\"}");
        return;
    }

    if (longitude < -180 || longitude > 180) {
        server.send(400, "application/json", "{\"error\":\"Longitude must be -180 to 180\"}");
        return;
    }

    // If timezone name provided, update with timezone name and DST support
    if (has_tz_name && strlen(timezone_name) > 0) {
        // Store timezone name for DST detection
        configMgr->updateTimezone(timezone_name, true);  // true = enable DST

        // Calculate the correct timezone offset based on timezone name and current date
        // This is needed so the offset is set correctly even before first boot completes
        time_t now = time(nullptr);
        struct tm timeinfo = *localtime(&now);

        // Find the DST rule for this timezone
        // Note: Must include DSTRules.h for this to work
        const DSTRule* rule = DSTDetector::findDSTRule(timezone_name);
        if (rule != nullptr) {
            // Calculate effective offset based on current date and DST status
            timezone_offset = DSTDetector::getEffectiveOffset(*rule,
                                                              timeinfo.tm_year + 1900,
                                                              timeinfo.tm_mon + 1,
                                                              timeinfo.tm_mday);
            Serial.printf("Calculated offset for %s: %d seconds\n", timezone_name, timezone_offset);
        } else {
            Serial.printf("Warning: No DST rule found for %s, using offset 0\n", timezone_name);
            timezone_offset = 0;
        }

        // Update location with calculated offset
        configMgr->updateLocation(latitude, longitude, timezone_offset);

        server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Location saved with auto DST detection. Reboot required.\"}");
        Serial.printf("Location updated: %.4f, %.4f, TZ=%s (offset: %d seconds)\n", latitude, longitude, timezone_name, timezone_offset);
    }
    // Fallback to timezone offset if name not provided
    else if (has_tz_offset) {
        if (configMgr->updateLocation(latitude, longitude, timezone_offset)) {
            server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Location saved (legacy offset mode). Reboot required.\"}");
            Serial.printf("Location updated: %.4f, %.4f, TZ=%d\n", latitude, longitude, timezone_offset);
        } else {
            server.send(500, "application/json", "{\"error\":\"Failed to save location\"}");
        }
    }
    else {
        server.send(400, "application/json", "{\"error\":\"Timezone not provided\"}");
    }
}

/**
 * Update display units
 */
void WebServerManager::handleUnitsUpdate() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    String temp_unit = doc["temp_unit"].as<String>();
    String wind_unit = doc["wind_unit"].as<String>();

    // Validate input
    if (temp_unit != "C" && temp_unit != "F") {
        server.send(400, "application/json", "{\"error\":\"Temp unit must be C or F\"}");
        return;
    }

    if (wind_unit != "K" && wind_unit != "M") {
        server.send(400, "application/json", "{\"error\":\"Wind unit must be K or M\"}");
        return;
    }

    // Update configuration
    if (configMgr->updateUnits(temp_unit.charAt(0), wind_unit.charAt(0))) {
        server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Units saved. Reboot required.\"}");
        Serial.printf("Units updated: Temp=%c, Wind=%c\n", temp_unit.charAt(0), wind_unit.charAt(0));
    } else {
        server.send(500, "application/json", "{\"error\":\"Failed to save units\"}");
    }
}

/**
 * Change admin password
 */
void WebServerManager::handlePasswordUpdate() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    String newPassword = doc["password"].as<String>();
    String confirmPassword = doc["confirm"].as<String>();

    // Validate input
    if (newPassword.length() == 0 || newPassword.length() > 31) {
        server.send(400, "application/json", "{\"error\":\"Password must be 1-31 characters\"}");
        return;
    }

    if (newPassword != confirmPassword) {
        server.send(400, "application/json", "{\"error\":\"Passwords do not match\"}");
        return;
    }

    // Update configuration
    if (configMgr->updatePassword(newPassword.c_str())) {
        server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Password changed successfully\"}");
        Serial.println("Admin password changed");
    } else {
        server.send(500, "application/json", "{\"error\":\"Failed to save password\"}");
    }
}

/**
 * Update mDNS setting
 */
void WebServerManager::handleMDNSUpdate() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    bool enabled = doc["enabled"].as<bool>();

    // Update configuration
    if (configMgr->updateMDNS(enabled)) {
        server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"mDNS setting saved. Reboot required.\"}");
        Serial.printf("mDNS setting updated: %s\n", enabled ? "enabled" : "disabled");
    } else {
        server.send(500, "application/json", "{\"error\":\"Failed to save mDNS setting\"}");
    }
}

/**
 * Update mDNS hostname
 */
void WebServerManager::handleHostnameUpdate() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    String hostname = doc["hostname"].as<String>();

    // Update configuration
    if (configMgr->updateHostname(hostname.c_str())) {
        server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Hostname saved. Reboot required.\"}");
        Serial.printf("Hostname updated to: %s\n", hostname.c_str());
    } else {
        server.send(500, "application/json", "{\"error\":\"Failed to save hostname\"}");
    }
}

/**
 * Reboot device
 */
void WebServerManager::handleReboot() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Device is rebooting...\"}");
    Serial.println("Reboot requested from web UI");

    // Small delay to allow response to be sent
    delay(500);
    ESP.restart();
}

/**
 * Factory reset device
 */
void WebServerManager::handleFactoryReset() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"error\":\"No body\"}");
        return;
    }

    // Parse JSON body
    DynamicJsonDocument doc(256);
    DeserializationError error = deserializeJson(doc, server.arg("plain"));

    if (error) {
        server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    String confirm = doc["confirm"].as<String>();

    // Require explicit confirmation
    if (confirm != "RESET") {
        server.send(400, "application/json", "{\"error\":\"Confirmation required\"}");
        return;
    }

    // Perform factory reset
    configMgr->resetToDefaults();

    server.send(200, "application/json", "{\"status\":\"ok\",\"message\":\"Factory reset complete. Device will reboot.\"}");
    Serial.println("Factory reset requested from web UI");

    // Reboot after short delay
    delay(1000);
    ESP.restart();
}

/**
 * Handle 404 errors
 */
void WebServerManager::handleNotFound() {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

/**
 * Get client IP address
 */
String WebServerManager::getClientIP() {
    if (server.hasHeader("X-Forwarded-For")) {
        return server.header("X-Forwarded-For");
    }
    return server.client().remoteIP().toString();
}

/**
 * Handle firmware upload streaming data
 * Called as binary chunks arrive from client
 */
void WebServerManager::handleFirmwareUploadData() {
    HTTPUpload& upload = server.upload();

    // Check upload status
    if (upload.status == UPLOAD_FILE_START) {
        // Verify authentication
        if (!checkAuth()) {
            Serial.println("OTA: Upload rejected - authentication failed");
            firmwareUpload.hasError = true;
            firmwareUpload.errorMessage = "Authentication required";
            return;
        }

        Serial.println("OTA: Firmware upload request received");
        Serial.printf("OTA: Upload started, filename: %s\n", upload.filename.c_str());

        // Initialize upload state - we don't know final size yet in multipart
        firmwareUpload.expectedSize = 3145728;  // Max allowed size
        firmwareUpload.receivedSize = 0;
        firmwareUpload.authenticated = true;
        firmwareUpload.hasError = false;
        firmwareUpload.lastLog = millis();

        // Start firmware update - use max size for now
        if (!FirmwareUpdater::start(firmwareUpload.expectedSize)) {
            Serial.printf("OTA: Failed to start: %s\n", FirmwareUpdater::lastError.c_str());
            firmwareUpload.hasError = true;
            firmwareUpload.errorMessage = FirmwareUpdater::lastError;
            Update.abort();
            return;
        }

        Serial.println("OTA: Firmware update started");

    } else if (upload.status == UPLOAD_FILE_WRITE) {
        // Data chunk received
        if (firmwareUpload.hasError) {
            return;
        }

        // Check if chunk is valid
        if (upload.currentSize == 0) {
            return;
        }

        // Check size limit before writing
        if (firmwareUpload.receivedSize + upload.currentSize > 3145728) {
            Serial.printf("OTA: Firmware too large! Received %u, trying to add %u\n",
                firmwareUpload.receivedSize, upload.currentSize);
            firmwareUpload.hasError = true;
            firmwareUpload.errorMessage = "Firmware too large";
            Update.abort();
            return;
        }

        // Write chunk to firmware
        size_t written = FirmwareUpdater::write(upload.buf, upload.currentSize);

        if (written != upload.currentSize) {
            Serial.printf("OTA: Write error - wrote %u of %u bytes\n", written, upload.currentSize);
            firmwareUpload.hasError = true;
            firmwareUpload.errorMessage = "Write failed";
            Update.abort();
            return;
        }

        firmwareUpload.receivedSize += written;

        // Log progress every second
        if (millis() - firmwareUpload.lastLog > 1000) {
            Serial.printf("OTA: Received %u bytes\n", firmwareUpload.receivedSize);
            firmwareUpload.lastLog = millis();
        }

    } else if (upload.status == UPLOAD_FILE_END) {
        // Upload complete - size is now known
        Serial.printf("OTA: Upload complete, received %u bytes\n", firmwareUpload.receivedSize);
        firmwareUpload.expectedSize = firmwareUpload.receivedSize;

    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        // Upload aborted
        Serial.println("OTA: Upload aborted");
        firmwareUpload.hasError = true;
        firmwareUpload.errorMessage = "Upload aborted";
        Update.abort();
    }
}

/**
 * Handle firmware upload completion
 * Called after all data has been received and upload handler finishes
 */
void WebServerManager::handleFirmwareUpload() {
    // If no upload happened, nothing to do
    if (firmwareUpload.expectedSize == 0) {
        return;
    }

    // Check if upload had errors
    if (firmwareUpload.hasError) {
        DynamicJsonDocument response(128);
        response["error"] = firmwareUpload.errorMessage;
        response["status"] = "error";
        String json;
        serializeJson(response, json);
        server.send(400, "application/json", json);

        firmwareUpload.expectedSize = 0;
        firmwareUpload.authenticated = false;
        return;
    }

    // Check if we got all the data
    if (firmwareUpload.receivedSize != firmwareUpload.expectedSize) {
        Serial.printf("OTA: Size mismatch! Expected %u but got %u bytes\n",
            firmwareUpload.expectedSize, firmwareUpload.receivedSize);
        server.send(400, "application/json",
            "{\"error\":\"Size mismatch\"}");

        Update.abort();
        firmwareUpload.expectedSize = 0;
        firmwareUpload.authenticated = false;
        return;
    }

    Serial.printf("OTA: All data received, finalizing update...\n");

    // Finalize and validate firmware
    if (!FirmwareUpdater::finish()) {
        DynamicJsonDocument response(128);
        response["error"] = FirmwareUpdater::lastError;
        response["status"] = "error";
        String json;
        serializeJson(response, json);
        server.send(400, "application/json", json);

        firmwareUpload.expectedSize = 0;
        firmwareUpload.authenticated = false;
        return;
    }

    // Success - send response
    DynamicJsonDocument response(256);
    response["status"] = "success";
    response["message"] = "Firmware update successful. Device rebooting...";
    String json;
    serializeJson(response, json);
    server.send(200, "application/json", json);

    Serial.println("OTA: Update successful, rebooting in 1 second...");

    // Reset state
    firmwareUpload.expectedSize = 0;
    firmwareUpload.authenticated = false;

    delay(1000);
    ESP.restart();
}

/**
 * Get firmware upload progress
 * Simple status endpoint
 */
void WebServerManager::handleFirmwareStatus() {
    if (!checkAuth()) {
        sendAuthRequired();
        return;
    }

    DynamicJsonDocument response(128);
    response["status"] = "idle";
    String json;
    serializeJson(response, json);
    server.send(200, "application/json", json);
}

/**
 * Send 401 Unauthorized response
 */
void WebServerManager::sendAuthRequired() {
    server.send(401, "application/json", "{\"error\":\"Authentication required\"}");
}
