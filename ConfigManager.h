/**
 * ConfigManager.h
 *
 * Configuration management for ESP32 Weather Station
 * Handles persistent storage of settings using ESP32 Preferences (NVS)
 */

#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>

/**
 * WeatherConfig structure
 * Contains all configurable settings for the weather station
 */
struct WeatherConfig {
    // WiFi Settings
    char wifi_ssid[32];           // WiFi network name
    char wifi_password[64];       // WiFi password

    // Location Settings
    float latitude;               // Location latitude
    float longitude;              // Location longitude
    int timezone_offset;          // Timezone offset in seconds from UTC (legacy, for backward compat)
    char timezone_name[64];       // Timezone name for DST detection (e.g., "America/New_York")

    // Display Units
    char temp_unit;               // Temperature unit: 'C' or 'F'
    char wind_unit;               // Wind speed unit: 'K' (km/h) or 'M' (mph)

    // NTP Settings
    char ntp_server[64];          // NTP server URL

    // Security
    char admin_password[32];      // Web interface admin password

    // Network Discovery
    bool mdns_enabled;            // Enable/disable mDNS (Avahi/Bonjour)
    char mdns_hostname[32];       // mDNS hostname (device.local)

    // DST Settings
    bool dst_enabled;             // Enable automatic DST detection
    bool is_currently_dst;        // Current DST status (cached)

    // System Flags
    bool configured;              // True if device has been configured
    uint8_t wifi_failures;        // WiFi connection failure counter
};

/**
 * ConfigManager class
 * Manages loading, saving, and updating configuration settings
 */
class ConfigManager {
public:
    /**
     * Initialize the configuration manager
     * Must be called before any other methods
     * @return true if initialization successful, false otherwise
     */
    bool begin();

    /**
     * Load configuration from NVS
     * @param config Reference to WeatherConfig struct to populate
     * @return true if config loaded successfully, false if no config exists
     */
    bool loadConfig(WeatherConfig& config);

    /**
     * Save configuration to NVS
     * @param config Reference to WeatherConfig struct to save
     * @return true if save successful, false otherwise
     */
    bool saveConfig(const WeatherConfig& config);

    /**
     * Check if device has been configured
     * @return true if configured, false if first boot or reset
     */
    bool isConfigured();

    /**
     * Reset all settings to factory defaults
     * Clears all NVS data
     */
    void resetToDefaults();

    /**
     * Update WiFi settings
     * @param ssid WiFi network name
     * @param pass WiFi password
     * @return true if update successful
     */
    bool updateWiFi(const char* ssid, const char* pass);

    /**
     * Update display units
     * @param temp Temperature unit ('C' or 'F')
     * @param wind Wind unit ('K' for km/h or 'M' for mph)
     * @return true if update successful
     */
    bool updateUnits(char temp, char wind);

    /**
     * Update location settings
     * @param lat Latitude
     * @param lon Longitude
     * @param tz Timezone offset in seconds
     * @return true if update successful
     */
    bool updateLocation(float lat, float lon, int tz);

    /**
     * Update admin password
     * @param newPass New password
     * @return true if update successful
     */
    bool updatePassword(const char* newPass);

    /**
     * Update mDNS setting
     * @param enabled Enable or disable mDNS
     * @return true if update successful
     */
    bool updateMDNS(bool enabled);

    /**
     * Update mDNS hostname
     * @param hostname New hostname (without .local suffix)
     * @return true if update successful
     */
    bool updateHostname(const char* hostname);

    /**
     * Update timezone with DST support
     * @param timezone_name Timezone name (e.g., "America/New_York")
     * @param dst_enabled Enable automatic DST detection
     * @return true if update successful
     */
    bool updateTimezone(const char* timezone_name, bool dst_enabled = true);

    /**
     * Enable/disable automatic DST detection
     * @param enabled True to enable, false to disable
     * @return true if update successful
     */
    bool setDSTEnabled(bool enabled);

    /**
     * Update current DST status (cached)
     * @param is_dst True if currently in DST
     * @return true if update successful
     */
    bool setCurrentDSTStatus(bool is_dst);

private:
    Preferences preferences;      // ESP32 Preferences object
    const char* NAMESPACE = "weather";  // NVS namespace
};

#endif // CONFIG_MANAGER_H
