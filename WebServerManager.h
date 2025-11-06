/**
 * WebServerManager.h
 *
 * Web server and configuration interface for ESP32 Weather Station
 * Provides HTTP interface with authentication for managing device settings
 */

#ifndef WEB_SERVER_MANAGER_H
#define WEB_SERVER_MANAGER_H

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "ConfigManager.h"
#include "FirmwareUpdater.h"

/**
 * WebSession structure
 * Tracks authenticated user sessions with expiry
 */
struct WebSession {
    uint32_t sessionId;       // Random session identifier
    unsigned long expiry;     // Expiry timestamp (millis)
    bool authenticated;       // Authentication status
};

/**
 * FirmwareUploadState structure
 * Tracks firmware upload progress and validation
 */
struct FirmwareUploadState {
    size_t expectedSize;      // Total firmware size from header
    size_t receivedSize;      // Bytes received so far
    bool authenticated;       // Whether upload is authenticated
    bool hasError;            // Whether an error occurred
    String errorMessage;      // Error message if any
    unsigned long lastLog;    // Last progress log timestamp
};

/**
 * WebServerManager class
 * Manages HTTP server, authentication, and configuration endpoints
 */
class WebServerManager {
public:
    /**
     * Initialize and start the web server
     * @param configMgr Pointer to ConfigManager instance
     * @param port HTTP port (default 80)
     */
    void begin(ConfigManager* configMgr, uint16_t port = 80);

    /**
     * Handle incoming HTTP requests
     * Must be called regularly in main loop
     */
    void handleClient();

    /**
     * Stop the web server
     */
    void stop();

private:
    WebServer server;                     // ESP32 web server instance
    ConfigManager* configMgr;             // Configuration manager reference
    std::vector<WebSession> sessions;     // Active sessions list
    FirmwareUploadState firmwareUpload;   // Firmware upload state tracker

    // Authentication methods
    bool checkAuth();                     // Validate session cookie
    uint32_t createSession();             // Create new authenticated session
    void pruneExpiredSessions();          // Remove expired sessions

    // Endpoint handlers
    void handleRoot();                    // Serve main UI or login page
    void handleStatus();                  // Return current config as JSON
    void handleLogin();                   // Process login request
    void handleLogout();                  // Clear session
    void handleWiFiUpdate();              // Update WiFi settings
    void handleLocationUpdate();          // Update location settings
    void handleUnitsUpdate();             // Update display units
    void handlePasswordUpdate();          // Change admin password
    void handleMDNSUpdate();              // Update mDNS setting
    void handleHostnameUpdate();          // Update mDNS hostname
    void handleReboot();                  // Reboot device
    void handleFactoryReset();            // Factory reset device
    void handleFirmwareUpload();          // Firmware OTA complete handler
    void handleFirmwareUploadData();      // Firmware OTA data streaming handler
    void handleFirmwareStatus();          // Get firmware upload status
    void handleNotFound();                // 404 handler

    // Helper methods
    String getClientIP();                 // Get client IP address
    void sendAuthRequired();              // Send 401 Unauthorized
};

#endif // WEB_SERVER_MANAGER_H
