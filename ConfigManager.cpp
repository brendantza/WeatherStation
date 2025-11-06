/**
 * ConfigManager.cpp
 *
 * Implementation of configuration management for ESP32 Weather Station
 */

#include "ConfigManager.h"

/**
 * Initialize the configuration manager
 */
bool ConfigManager::begin() {
    // Open preferences in read-write mode
    // Namespace: "weather", Read-only: false
    bool success = preferences.begin(NAMESPACE, false);

    if (success) {
        Serial.println("ConfigManager: Initialized successfully");
    } else {
        Serial.println("ConfigManager: Failed to initialize");
    }

    return success;
}

/**
 * Load configuration from NVS
 */
bool ConfigManager::loadConfig(WeatherConfig& config) {
    // Check if device has been configured
    config.configured = preferences.getBool("configured", false);

    if (!config.configured) {
        Serial.println("ConfigManager: No configuration found (first boot)");
        return false;
    }

    // Load WiFi settings
    preferences.getString("wifi_ssid", config.wifi_ssid, sizeof(config.wifi_ssid));
    preferences.getString("wifi_pass", config.wifi_password, sizeof(config.wifi_password));

    // Load location settings
    config.latitude = preferences.getFloat("lat", 0.0);
    config.longitude = preferences.getFloat("lon", 0.0);
    config.timezone_offset = preferences.getInt("tz_offset", 0);
    preferences.getString("tz_name", config.timezone_name, sizeof(config.timezone_name));

    // Load display units
    config.temp_unit = preferences.getChar("temp_unit", 'C');
    config.wind_unit = preferences.getChar("wind_unit", 'K');

    // Load NTP settings
    preferences.getString("ntp_server", config.ntp_server, sizeof(config.ntp_server));

    // Load security settings
    preferences.getString("admin_pass", config.admin_password, sizeof(config.admin_password));

    // Load network discovery settings
    config.mdns_enabled = preferences.getBool("mdns_enabled", true);  // Default to enabled
    preferences.getString("mdns_host", config.mdns_hostname, sizeof(config.mdns_hostname));
    if (strlen(config.mdns_hostname) == 0) {
        strcpy(config.mdns_hostname, "weatherstation");  // Default hostname
    }

    // Load DST settings
    config.dst_enabled = preferences.getBool("dst_enabled", true);  // Default to enabled
    config.is_currently_dst = preferences.getBool("is_dst", false);

    // Load system flags
    config.wifi_failures = preferences.getUChar("wifi_fail", 0);

    Serial.println("ConfigManager: Configuration loaded successfully");
    Serial.printf("  SSID: %s\n", config.wifi_ssid);
    Serial.printf("  Latitude: %.4f, Longitude: %.4f\n", config.latitude, config.longitude);
    Serial.printf("  Temp Unit: %c, Wind Unit: %c\n", config.temp_unit, config.wind_unit);
    Serial.printf("  Timezone Offset: %d seconds\n", config.timezone_offset);
    Serial.printf("  NTP Server: %s\n", config.ntp_server);

    return true;
}

/**
 * Save configuration to NVS
 */
bool ConfigManager::saveConfig(const WeatherConfig& config) {
    Serial.println("ConfigManager: Saving configuration...");

    // Save WiFi settings
    preferences.putString("wifi_ssid", config.wifi_ssid);
    preferences.putString("wifi_pass", config.wifi_password);

    // Save location settings
    preferences.putFloat("lat", config.latitude);
    preferences.putFloat("lon", config.longitude);
    preferences.putInt("tz_offset", config.timezone_offset);
    preferences.putString("tz_name", config.timezone_name);

    // Save display units
    preferences.putChar("temp_unit", config.temp_unit);
    preferences.putChar("wind_unit", config.wind_unit);

    // Save NTP settings
    preferences.putString("ntp_server", config.ntp_server);

    // Save security settings
    preferences.putString("admin_pass", config.admin_password);

    // Save network discovery settings
    preferences.putBool("mdns_enabled", config.mdns_enabled);
    preferences.putString("mdns_host", config.mdns_hostname);

    // Save DST settings
    preferences.putBool("dst_enabled", config.dst_enabled);
    preferences.putBool("is_dst", config.is_currently_dst);

    // Save system flags
    preferences.putUChar("wifi_fail", config.wifi_failures);
    preferences.putBool("configured", true);

    Serial.println("ConfigManager: Configuration saved successfully");

    return true;
}

/**
 * Check if device has been configured
 */
bool ConfigManager::isConfigured() {
    return preferences.getBool("configured", false);
}

/**
 * Reset all settings to factory defaults
 */
void ConfigManager::resetToDefaults() {
    Serial.println("ConfigManager: Resetting to factory defaults...");

    // Clear all preferences
    preferences.clear();

    // Set default admin password
    preferences.putString("admin_pass", "admin");
    preferences.putBool("configured", false);

    Serial.println("ConfigManager: Reset complete");
}

/**
 * Update WiFi settings
 */
bool ConfigManager::updateWiFi(const char* ssid, const char* pass) {
    if (strlen(ssid) == 0 || strlen(ssid) > 31) {
        Serial.println("ConfigManager: Invalid SSID length");
        return false;
    }

    if (strlen(pass) > 63) {
        Serial.println("ConfigManager: Invalid password length");
        return false;
    }

    preferences.putString("wifi_ssid", ssid);
    preferences.putString("wifi_pass", pass);

    Serial.printf("ConfigManager: WiFi updated - SSID: %s\n", ssid);

    return true;
}

/**
 * Update display units
 */
bool ConfigManager::updateUnits(char temp, char wind) {
    // Validate temperature unit
    if (temp != 'C' && temp != 'F') {
        Serial.println("ConfigManager: Invalid temperature unit (must be 'C' or 'F')");
        return false;
    }

    // Validate wind unit
    if (wind != 'K' && wind != 'M') {
        Serial.println("ConfigManager: Invalid wind unit (must be 'K' or 'M')");
        return false;
    }

    preferences.putChar("temp_unit", temp);
    preferences.putChar("wind_unit", wind);

    Serial.printf("ConfigManager: Units updated - Temp: %c, Wind: %c\n", temp, wind);

    return true;
}

/**
 * Update location settings
 */
bool ConfigManager::updateLocation(float lat, float lon, int tz) {
    // Validate latitude
    if (lat < -90.0 || lat > 90.0) {
        Serial.println("ConfigManager: Invalid latitude (must be -90 to 90)");
        return false;
    }

    // Validate longitude
    if (lon < -180.0 || lon > 180.0) {
        Serial.println("ConfigManager: Invalid longitude (must be -180 to 180)");
        return false;
    }

    // Validate timezone offset (reasonable range: -12 to +14 hours)
    if (tz < -43200 || tz > 50400) {
        Serial.println("ConfigManager: Invalid timezone offset (must be -12 to +14 hours)");
        return false;
    }

    preferences.putFloat("lat", lat);
    preferences.putFloat("lon", lon);
    preferences.putInt("tz_offset", tz);

    Serial.printf("ConfigManager: Location updated - Lat: %.4f, Lon: %.4f, TZ: %d\n", lat, lon, tz);

    return true;
}

/**
 * Update admin password
 */
bool ConfigManager::updatePassword(const char* newPass) {
    if (strlen(newPass) == 0 || strlen(newPass) > 31) {
        Serial.println("ConfigManager: Invalid password length (1-31 characters)");
        return false;
    }

    preferences.putString("admin_pass", newPass);

    Serial.println("ConfigManager: Admin password updated");

    return true;
}

/**
 * Update mDNS enabled/disabled setting
 */
bool ConfigManager::updateMDNS(bool enabled) {
    preferences.putBool("mdns_enabled", enabled);

    Serial.printf("ConfigManager: mDNS %s\n", enabled ? "enabled" : "disabled");

    return true;
}

/**
 * Update mDNS hostname
 */
bool ConfigManager::updateHostname(const char* hostname) {
    if (strlen(hostname) == 0 || strlen(hostname) > 31) {
        Serial.println("ConfigManager: Invalid hostname length (1-31 characters)");
        return false;
    }

    // Validate hostname format (alphanumeric and hyphens only, no spaces)
    for (int i = 0; i < strlen(hostname); i++) {
        char c = hostname[i];
        if (!isalnum(c) && c != '-') {
            Serial.println("ConfigManager: Invalid hostname characters (use alphanumeric and hyphens only)");
            return false;
        }
    }

    preferences.putString("mdns_host", hostname);

    Serial.printf("ConfigManager: Hostname updated to '%s'\n", hostname);

    return true;
}

/**
 * Update timezone with DST support
 */
bool ConfigManager::updateTimezone(const char* timezone_name, bool dst_enabled) {
    if (strlen(timezone_name) == 0 || strlen(timezone_name) > 63) {
        Serial.println("ConfigManager: Invalid timezone name length (1-63 characters)");
        return false;
    }

    // Store timezone name for DST detection
    preferences.putString("tz_name", timezone_name);
    preferences.putBool("dst_enabled", dst_enabled);

    Serial.printf("ConfigManager: Timezone updated to '%s' (DST: %s)\n",
                  timezone_name,
                  dst_enabled ? "enabled" : "disabled");

    return true;
}

/**
 * Enable/disable automatic DST detection
 */
bool ConfigManager::setDSTEnabled(bool enabled) {
    preferences.putBool("dst_enabled", enabled);

    Serial.printf("ConfigManager: DST detection %s\n", enabled ? "enabled" : "disabled");

    return true;
}

/**
 * Update current DST status (cached)
 */
bool ConfigManager::setCurrentDSTStatus(bool is_dst) {
    preferences.putBool("is_dst", is_dst);

    Serial.printf("ConfigManager: DST status updated to %s\n", is_dst ? "active" : "inactive");

    return true;
}
