#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "ConfigManager.h"

/**
 * WiFi connection states for state machine
 */
enum WiFiState {
    WIFI_UNINITIALIZED,  // Initial state before any connection attempt
    WIFI_AP_MODE,        // Access Point mode for configuration
    WIFI_CONNECTING,     // Currently attempting to connect
    WIFI_CONNECTED,      // Successfully connected to network
    WIFI_FAILED          // All connection attempts failed
};

/**
 * WiFiManager - Handles WiFi connection with automatic fallback to AP mode
 *
 * Features:
 * - 5 retry attempts with exponential backoff (2s, 4s, 8s, 16s, 30s)
 * - Automatic fallback to AP mode after connection failures
 * - Reconnection monitoring for dropped connections
 * - Support for both Station (STA) and Access Point (AP) modes
 */
class WiFiManager {
public:
    /**
     * Initialize WiFi manager and attempt connection
     * @param config Configuration with WiFi credentials
     * @return Current WiFi state after initialization
     */
    WiFiState begin(const WeatherConfig& config);

    /**
     * Attempt to connect to specified network with retry logic
     * Implements exponential backoff: 2s, 4s, 8s, 16s, 30s
     * @param ssid Network name (SSID)
     * @param pass Network password
     * @return Final WiFi state after all attempts (WIFI_CONNECTED or WIFI_FAILED)
     */
    WiFiState connectToNetwork(const char* ssid, const char* pass);

    /**
     * Start Access Point mode for configuration
     * @param apName AP SSID (default: "WeatherStation-Setup")
     * @param apPass AP password (nullptr or empty for open network)
     */
    void startAPMode(const char* apName, const char* apPass = nullptr);

    /**
     * Monitor connection and attempt reconnection if lost
     * Call this periodically in loop() (recommended: every 30 seconds)
     * Will attempt one reconnection if connection is lost
     */
    void handleReconnection();

    /**
     * Get current WiFi state
     * @return Current state from WiFiState enum
     */
    WiFiState getState() const { return currentState; }

    /**
     * Check if currently connected to network
     * @return true if in WIFI_CONNECTED state
     */
    bool isConnected() const { return currentState == WIFI_CONNECTED; }

    /**
     * Get IP address (works in both station and AP mode)
     * @return IPAddress object (station IP in STA mode, AP IP in AP mode)
     */
    IPAddress getIPAddress() const;

    /**
     * Get Access Point name if in AP mode
     * @return AP SSID string
     */
    String getAPName() const { return apName; }

    /**
     * Check if AP mode timeout has elapsed (5 minutes)
     * Should be called periodically in the main loop
     * @return true if AP mode has been active for more than 5 minutes
     */
    bool isAPTimeoutElapsed() const;

    /**
     * Get time elapsed in AP mode in milliseconds
     * @return Milliseconds since AP mode started, 0 if not in AP mode
     */
    unsigned long getAPModeElapsedTime() const;

private:
    WiFiState currentState;          // Current state in the state machine
    uint8_t connectionAttempts;      // Number of connection attempts made
    unsigned long lastAttemptTime;   // Timestamp of last connection attempt
    unsigned long apModeStartTime;   // Timestamp when AP mode was started
    String apName;                   // Stored AP name when in AP mode

    // Connection parameters
    static const uint8_t MAX_ATTEMPTS = 5;               // Maximum retry attempts
    static const uint16_t RETRY_DELAY_MS = 2000;        // Base retry delay (2 seconds)
    static const uint16_t CONNECTION_TIMEOUT_MS = 10000; // Timeout per attempt (10 seconds)
    static const uint16_t MAX_BACKOFF_MS = 30000;       // Maximum backoff delay (30 seconds)
    static const unsigned long AP_MODE_TIMEOUT_MS = 300000; // AP mode timeout: 5 minutes
};

#endif
