#include "WiFiManager.h"

/**
 * Initialize WiFi manager and attempt connection
 *
 * Logic:
 * 1. Check if WiFi credentials are configured
 * 2. If no SSID, start in AP mode immediately
 * 3. If SSID exists, attempt connection
 * 4. Return resulting state
 */
WiFiState WiFiManager::begin(const WeatherConfig& config) {
    currentState = WIFI_UNINITIALIZED;
    connectionAttempts = 0;
    lastAttemptTime = 0;
    apModeStartTime = 0;

    Serial.println("WiFiManager: Initializing...");

    // Check if WiFi SSID is configured
    if (strlen(config.wifi_ssid) == 0) {
        Serial.println("WiFiManager: No WiFi credentials configured");
        Serial.println("WiFiManager: Starting Access Point mode for initial setup");
        startAPMode("WeatherStation-Setup", nullptr);
        return WIFI_AP_MODE;
    }

    // Credentials exist - attempt connection
    Serial.printf("WiFiManager: Found credentials for SSID: %s\n", config.wifi_ssid);
    return connectToNetwork(config.wifi_ssid, config.wifi_password);
}

/**
 * Attempt to connect to WiFi network with exponential backoff
 *
 * Retry strategy:
 * - Attempt 1: 2s delay
 * - Attempt 2: 4s delay
 * - Attempt 3: 8s delay
 * - Attempt 4: 16s delay
 * - Attempt 5: 30s delay (capped)
 *
 * Each attempt waits up to 10 seconds for connection to establish
 */
WiFiState WiFiManager::connectToNetwork(const char* ssid, const char* pass) {
    Serial.println("WiFiManager: Starting connection sequence");
    Serial.printf("WiFiManager: Target SSID: %s\n", ssid);

    // Set WiFi mode to station (client)
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);  // Clear any previous connection state
    delay(100);

    currentState = WIFI_CONNECTING;
    connectionAttempts = 0;

    // Attempt connection up to MAX_ATTEMPTS times
    while (connectionAttempts < MAX_ATTEMPTS) {
        connectionAttempts++;
        Serial.printf("\nWiFiManager: Connection attempt %d/%d\n",
                     connectionAttempts, MAX_ATTEMPTS);

        // Start connection attempt
        WiFi.begin(ssid, pass);
        lastAttemptTime = millis();

        // Wait for connection with timeout
        unsigned long startTime = millis();
        while (WiFi.status() != WL_CONNECTED &&
               millis() - startTime < CONNECTION_TIMEOUT_MS) {
            delay(100);

            // Print progress dots every second
            if ((millis() - startTime) % 1000 == 0) {
                Serial.print(".");
            }
        }
        Serial.println();

        // Check if connection succeeded
        if (WiFi.status() == WL_CONNECTED) {
            currentState = WIFI_CONNECTED;
            Serial.println("WiFiManager: Connection successful!");
            Serial.printf("WiFiManager: IP Address: %s\n", WiFi.localIP().toString().c_str());
            Serial.printf("WiFiManager: Signal Strength: %d dBm\n", WiFi.RSSI());
            return WIFI_CONNECTED;
        }

        // Connection failed - log the reason
        Serial.printf("WiFiManager: Attempt %d failed - Status code: %d\n",
                     connectionAttempts, WiFi.status());

        // If not the last attempt, calculate backoff delay
        if (connectionAttempts < MAX_ATTEMPTS) {
            // Exponential backoff: 2^(attempt-1) * base delay
            // Attempt 1: 2^0 * 2000 = 2000ms (2s)
            // Attempt 2: 2^1 * 2000 = 4000ms (4s)
            // Attempt 3: 2^2 * 2000 = 8000ms (8s)
            // Attempt 4: 2^3 * 2000 = 16000ms (16s)
            // Attempt 5: 2^4 * 2000 = 32000ms, capped at 30000ms (30s)
            uint16_t backoffDelay = RETRY_DELAY_MS * (1 << (connectionAttempts - 1));

            // Cap at maximum backoff time
            if (backoffDelay > MAX_BACKOFF_MS) {
                backoffDelay = MAX_BACKOFF_MS;
            }

            Serial.printf("WiFiManager: Waiting %d ms before retry...\n", backoffDelay);
            delay(backoffDelay);
        }
    }

    // All attempts exhausted
    Serial.println("WiFiManager: All connection attempts failed");
    currentState = WIFI_FAILED;
    WiFi.disconnect(true);

    return WIFI_FAILED;
}

/**
 * Start Access Point mode for configuration
 *
 * Creates an open or password-protected AP
 * Default IP: 192.168.4.1 (ESP32 default)
 */
void WiFiManager::startAPMode(const char* apName, const char* apPass) {
    Serial.println("WiFiManager: Starting Access Point mode");

    // Record when AP mode started for timeout tracking
    apModeStartTime = millis();

    // Set WiFi mode to Access Point
    WiFi.mode(WIFI_AP);
    delay(100);

    this->apName = String(apName);

    // Start AP with or without password
    bool apStarted = false;
    if (apPass && strlen(apPass) > 0) {
        apStarted = WiFi.softAP(apName, apPass);
        Serial.printf("WiFiManager: AP started - SSID: %s (password protected)\n", apName);
        Serial.printf("WiFiManager: Password: %s\n", apPass);
    } else {
        apStarted = WiFi.softAP(apName);
        Serial.printf("WiFiManager: AP started - SSID: %s (open network)\n", apName);
    }

    if (!apStarted) {
        Serial.println("WiFiManager: ERROR - Failed to start Access Point!");
        return;
    }

    // Get and display AP IP address
    IPAddress apIP = WiFi.softAPIP();
    Serial.printf("WiFiManager: AP IP address: %s\n", apIP.toString().c_str());
    Serial.println("WiFiManager: Connect to the AP and navigate to http://192.168.4.1");

    currentState = WIFI_AP_MODE;
}

/**
 * Monitor connection and attempt reconnection if lost
 *
 * Should be called periodically (recommended: every 30 seconds)
 * Only monitors when in WIFI_CONNECTED state
 * Attempts one reconnection on connection loss
 */
void WiFiManager::handleReconnection() {
    // Only monitor if we think we're connected
    if (currentState != WIFI_CONNECTED) {
        return;
    }

    // Check actual WiFi status
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFiManager: Connection lost detected!");
        Serial.println("WiFiManager: Attempting automatic reconnection...");

        currentState = WIFI_CONNECTING;

        // Try to reconnect using WiFi library's reconnect
        // This uses the last known SSID/password
        WiFi.reconnect();

        // Wait for reconnection with timeout
        unsigned long startTime = millis();
        while (WiFi.status() != WL_CONNECTED &&
               millis() - startTime < CONNECTION_TIMEOUT_MS) {
            delay(100);

            // Print progress
            if ((millis() - startTime) % 1000 == 0) {
                Serial.print(".");
            }
        }
        Serial.println();

        // Check result
        if (WiFi.status() == WL_CONNECTED) {
            currentState = WIFI_CONNECTED;
            Serial.println("WiFiManager: Reconnection successful!");
            Serial.printf("WiFiManager: IP Address: %s\n", WiFi.localIP().toString().c_str());
        } else {
            currentState = WIFI_FAILED;
            Serial.println("WiFiManager: Reconnection failed");
            Serial.println("WiFiManager: Manual intervention or AP mode may be required");
        }
    }
}

/**
 * Get IP address based on current mode
 *
 * @return Station IP if in STA mode, AP IP if in AP mode
 */
IPAddress WiFiManager::getIPAddress() const {
    if (currentState == WIFI_AP_MODE) {
        return WiFi.softAPIP();
    } else {
        return WiFi.localIP();
    }
}

/**
 * Check if AP mode timeout has elapsed (5 minutes)
 *
 * @return true if currently in AP mode AND 5 minutes have passed
 */
bool WiFiManager::isAPTimeoutElapsed() const {
    // Only check timeout if in AP mode
    if (currentState != WIFI_AP_MODE) {
        return false;
    }

    // If AP mode start time not set, not ready to timeout yet
    if (apModeStartTime == 0) {
        return false;
    }

    // Check if timeout has elapsed
    unsigned long elapsedMs = millis() - apModeStartTime;
    bool timeoutElapsed = elapsedMs >= AP_MODE_TIMEOUT_MS;

    if (timeoutElapsed) {
        Serial.printf("WiFiManager: AP mode timeout elapsed (%lu ms)\n", elapsedMs);
    }

    return timeoutElapsed;
}

/**
 * Get time elapsed in AP mode
 *
 * @return Milliseconds since AP mode started, 0 if not in AP mode
 */
unsigned long WiFiManager::getAPModeElapsedTime() const {
    if (currentState != WIFI_AP_MODE || apModeStartTime == 0) {
        return 0;
    }

    return millis() - apModeStartTime;
}
