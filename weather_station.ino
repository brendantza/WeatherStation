/*
 * Heltec Automation weather_station example - Modified for Open-Meteo
 *
 * Function:
 * 1. Obtains weather and time from the Open-Meteo API and displays it on an E-ink weatherDisplay.
 * 2. Uses the free Open-Meteo API, which does not require an API key.
 *
 * Description:
 * 1. Requires the `ArduinoJson` library.
 * 2. Fetches weather information via HTTP using the robust HTTPClient library.
 *
 */
#include "HT_DEPG0290BxS800FxX_BW.h"
#include "images.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include "time.h"
#include <HTTPClient.h>
#include <ESPmDNS.h>           // mDNS for network discovery
#include "ConfigManager.h"     // Configuration management
#include "WiFiManager.h"       // WiFi connection with retry and AP fallback
#include "ButtonHandler.h"     // Factory reset button handler
#include "WebServerManager.h"  // Web server for configuration UI
#include "DSTRules.h"          // DST detection and timezone rules

DEPG0290BxS800FxX_BW weatherDisplay(5, 4, 3, 6, 2, 1, -1, 6000000); // rst,dc,cs,busy,sck,mosi,miso,frequency

// =======================================================================
// === CONFIGURATION (Now managed by ConfigManager) =====================
// =======================================================================

// Configuration manager and config structure
ConfigManager configManager;
WeatherConfig config;

// WiFi and Button management
WiFiManager wifiManager;
ButtonHandler buttonHandler;
WiFiState currentWiFiState = WIFI_UNINITIALIZED;

// Web server for configuration
WebServerManager webServer;

// State tracking
unsigned long lastWeatherUpdate = 0;
const unsigned long WEATHER_UPDATE_INTERVAL = 600000;  // 10 minutes
unsigned long lastWiFiCheck = 0;
const unsigned long WIFI_CHECK_INTERVAL = 30000;  // 30 seconds
unsigned long lastDSTCheck = 0;
const unsigned long DST_CHECK_INTERVAL = 3600000;  // 1 hour (3600000 ms)
bool apTimeoutWarningShown = false;  // Track if we've shown the timeout warning

// =======================================================================

/* screen rotation */
#define DIRECTION ANGLE_0_DEGREE
#define Resolution 0.000244140625
#define battary_in 3.3
#define coefficient 1.03


// Struct to hold weather data, simplified for the new API
struct WetherData {
  char city[32];
  char temp[32]; // Renamed from 'high' for clarity but used the same
  char humi[32];
  char wind_direction[32];
  char wind_speed[32];
};

WetherData weatherdata = {0};
int forecast_codes[7];

// Helper to convert degrees to a cardinal direction
const char *convertDegToCardinal(float deg) {
  if (deg > 337.5 || deg <= 22.5) return "N";
  if (deg > 22.5 && deg <= 67.5) return "NE";
  if (deg > 67.5 && deg <= 112.5) return "E";
  if (deg > 112.5 && deg <= 157.5) return "SE";
  if (deg > 157.5 && deg <= 202.5) return "S";
  if (deg > 202.5 && deg <= 247.5) return "SW";
  if (deg > 247.5 && deg <= 292.5) return "W";
  if (deg > 292.5 && deg <= 337.5) return "NW";
  return "N/A";
}


void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== Weather Station Starting ===");

  // Initialize display
  VextON();
  delay(100);
  weatherDisplay.init();
  weatherDisplay.screenRotate(DIRECTION);
  weatherDisplay.clear();
  weatherDisplay.drawString(0, 0, "Initializing...");
  weatherDisplay.display();

  // Initialize configuration manager
  if (!configManager.begin()) {
    Serial.println("FATAL: Config manager init failed");
    weatherDisplay.clear();
    weatherDisplay.drawString(0, 0, "Config Error!");
    weatherDisplay.display();
    while(1) delay(1000);
  }

  // Load or create default configuration
  if (!configManager.loadConfig(config)) {
    Serial.println("No config found - creating defaults");
    setDefaultConfig();
    configManager.saveConfig(config);
  }

  Serial.printf("Config loaded - SSID: %s\n", config.wifi_ssid);

  // Initialize button handler
  buttonHandler.begin(21);  // GPIO 21 for factory reset button

  // Initialize WiFi using WiFiManager with retry logic and AP fallback
  weatherDisplay.clear();
  weatherDisplay.drawString(0, 0, "Connecting WiFi...");
  weatherDisplay.drawString(0, 20, config.wifi_ssid);
  weatherDisplay.display();

  currentWiFiState = wifiManager.begin(config);

  if (currentWiFiState == WIFI_AP_MODE) {
    Serial.println("Started in AP mode");
    displayAPMode();

    // Start mDNS responder if enabled
    if (config.mdns_enabled) {
      if (MDNS.begin(config.mdns_hostname)) {
        Serial.printf("mDNS responder started: http://%s.local/\n", config.mdns_hostname);
        MDNS.addService("http", "tcp", 80);
      } else {
        Serial.println("Error starting mDNS");
      }
    } else {
      Serial.println("mDNS disabled in configuration");
    }

    // Start web server in AP mode
    webServer.begin(&configManager, 80);
    Serial.println("Web server started on port 80 (AP mode)");
  }
  else if (currentWiFiState == WIFI_CONNECTED) {
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(wifiManager.getIPAddress());

    weatherDisplay.clear();
    weatherDisplay.drawString(0, 0, "WiFi Connected!");
    weatherDisplay.drawString(0, 20, "IP: ");
    weatherDisplay.drawString(30, 20, wifiManager.getIPAddress().toString().c_str());
    weatherDisplay.display();
    delay(2000);

    // Start mDNS responder if enabled
    if (config.mdns_enabled) {
      if (MDNS.begin(config.mdns_hostname)) {
        Serial.printf("mDNS responder started: http://%s.local/\n", config.mdns_hostname);
        MDNS.addService("http", "tcp", 80);
      } else {
        Serial.println("Error starting mDNS");
      }
    } else {
      Serial.println("mDNS disabled in configuration");
    }

    // Configure time with timezone offset
    configTime(config.timezone_offset, 0, config.ntp_server);

    // Wait a moment for NTP to sync, then check/update DST
    delay(2000);
    updateDSTStatus();

    // Start web server in station mode
    webServer.begin(&configManager, 80);
    Serial.println("Web server started on port 80");
  }
  else {
    // WIFI_FAILED - enter AP recovery mode
    Serial.println("WiFi connection failed, entering AP recovery mode");
    wifiManager.startAPMode("WeatherStation-Setup", nullptr);
    currentWiFiState = WIFI_AP_MODE;
    displayAPMode();

    // Configure time with timezone offset (for AP mode)
    configTime(config.timezone_offset, 0, config.ntp_server);

    // Start mDNS responder if enabled
    if (config.mdns_enabled) {
      if (MDNS.begin(config.mdns_hostname)) {
        Serial.printf("mDNS responder started: http://%s.local/\n", config.mdns_hostname);
        MDNS.addService("http", "tcp", 80);
      } else {
        Serial.println("Error starting mDNS");
      }
    } else {
      Serial.println("mDNS disabled in configuration");
    }

    // Start web server in recovery mode
    webServer.begin(&configManager, 80);
    Serial.println("Web server started on port 80 (recovery mode)");
  }

  Serial.println("=== Setup Complete ===\n");
}

void Navigation_bar() {
  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawLine(0, 15, 296, 15);

  // WiFi icon and SSID on the left
  weatherDisplay.drawXbm(5, -3, 20, 20, wifix_bitfis);
  weatherDisplay.drawString(25, 0, config.wifi_ssid);

  // IP address in the middle
  String ipAddress = WiFi.localIP().toString();
  int ipWidth = weatherDisplay.getStringWidth(ipAddress);
  int ipX = (296 - ipWidth) / 2;  // Center horizontally
  // Adjust if it overlaps with SSID or battery
  if (ipX < 100) ipX = 100;  // Don't overlap with SSID
  if (ipX > 230) ipX = 230;  // Don't overlap with battery
  weatherDisplay.drawString(ipX, 0, ipAddress);

  // Battery on the right
  battery();
}

void battery() {
  // This function remains unchanged
  analogReadResolution(12);
  int battery_levl = analogRead(7) * Resolution * battary_in * coefficient;
  float battery_one = 0.4125;
  Serial.printf("ADC analog value = %.2f\n", battery_levl);
  if (battery_levl < battery_one) {
    weatherDisplay.drawString(230, 0, "N/A");
    weatherDisplay.drawXbm(255, 0, battery_w, battery_h, battery0);
  } else if (battery_levl < 2 * battery_one) {
    weatherDisplay.drawXbm(270, 0, battery_w, battery_h, battery1);
  } else if (battery_levl < 3 * battery_one) {
    weatherDisplay.drawXbm(270, 0, battery_w, battery_h, battery2);
  } else if (battery_levl < 4 * battery_one) {
    weatherDisplay.drawXbm(270, 0, battery_w, battery_h, battery3);
  } else if (battery_levl < 5 * battery_one) {
    weatherDisplay.drawXbm(270, 0, battery_w, battery_h, battery4);
  } else if (battery_levl < 6 * battery_one) {
    weatherDisplay.drawXbm(270, 0, battery_w, battery_h, battery5);
  } else {
    weatherDisplay.drawXbm(270, 0, battery_w, battery_h, batteryfull);
  }
}

void drawImageDemo() {
  weatherDisplay.setFont(ArialMT_Plain_16);
  GetWeather(); // This will fetch data and draw the weather part
  weatherDisplay.drawLine(165, 15, 165, 80);
  GetNetTime(); // This will fetch time and draw the time/forecast part
  weatherDisplay.drawLine(0, 80, 296, 80);
  weatherDisplay.drawLine(0, 94, 296, 94);
}

void weatherdata_select64(int code_day) {
  // WMO Weather interpretation codes (from open-meteo.com/en/docs)
  if (code_day == 0) { // 0: Clear sky
    weatherDisplay.drawXbm(5, 10, 64, 64, sunny6464);
  } else if (code_day >= 1 && code_day <= 3) { // 1, 2, 3: Mainly clear, partly cloudy, and overcast
    weatherDisplay.drawXbm(5, 10, 64, 64, cloudy6464);
  } else if (code_day == 45 || code_day == 48) { // 45, 48: Fog and depositing rime fog
    weatherDisplay.drawXbm(5, 10, 64, 64, cloudy6464);
  } else if ((code_day >= 51 && code_day <= 67) || (code_day >= 80 && code_day <= 82) || (code_day >= 95)) { // Drizzle, Rain, Showers, Thunderstorm
    weatherDisplay.drawXbm(5, 10, 64, 64, rain6464xbm);
  } else if ((code_day >= 71 && code_day <= 77) || (code_day >= 85 && code_day <= 86)) { // Snowfall, Snow grains, Snow showers
    weatherDisplay.setFont(ArialMT_Plain_24);
    weatherDisplay.drawString(5, 30, "Snow");
  } else {
    weatherDisplay.setFont(ArialMT_Plain_24);
    weatherDisplay.drawString(5, 30, "N/A");
  }
  
}

void weatherdata_select30(uint16_t x, uint16_t y, int code_day) {
  // This function draws the small 30x30 forecast icons.
  // Mapping is based on WMO codes from Open-Meteo.
  if (code_day == 0) { // 0: Clear sky
    weatherDisplay.drawXbm(x, y, 30, 30, sun1616);
  } else if ((code_day >= 1 && code_day <= 3) || code_day == 45 || code_day == 48) { // Clouds or Fog
    weatherDisplay.drawXbm(x, y + 4, 30, 22, cloud1616);
  } else if ((code_day >= 51 && code_day <= 67) || (code_day >= 80 && code_day <= 99)) { // Drizzle, Rain, Showers, Thunderstorm
    weatherDisplay.drawXbm(x, y, 30, 29, rain1616);
  }
  // Note: There is no small snow icon in the original assets, so snow days will show no icon.
}

void GetWeather() {
  WiFiClient client;
  HTTPClient http;

  // Build URL using config values
  String tempUnit = (config.temp_unit == 'C') ? "celsius" : "fahrenheit";
  String windUnit = (config.wind_unit == 'K') ? "kmh" : "mph";

  String url = "http://api.open-meteo.com/v1/forecast?latitude=" + String(config.latitude, 2) +
               "&longitude=" + String(config.longitude, 2) +
               "&current=temperature_2m,relative_humidity_2m,weather_code,wind_speed_10m,wind_direction_10m" +
               "&daily=weather_code&forecast_days=7" +
               "&temperature_unit=" + tempUnit +
               "&wind_speed_unit=" + windUnit +
               "&timezone=auto";  // Use auto timezone based on lat/lon

  Serial.println("Requesting URL: " + url);

  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode > 0) {
      String payload = http.getString();
      DynamicJsonDocument doc(4096); // Increased size for forecast data
      DeserializationError error = deserializeJson(doc, payload);

      if (error) {
        Serial.print("deserializeJson() failed: ");
        Serial.println(error.c_str());
        return;
      }

      // --- PARSE CURRENT WEATHER (No changes here) ---
      JsonObject current = doc["current"];
      float temp_val = current["temperature_2m"];
      int humi_val = current["relative_humidity_2m"];
      int code_day = current["weather_code"];
      float wind_speed_val = current["wind_speed_10m"];
      float wind_deg_val = current["wind_direction_10m"];

      // --- PARSE DAILY FORECAST ---
      JsonArray daily_codes = doc["daily"]["weather_code"];
      for (int i = 0; i < daily_codes.size() && i < 7; i++) {
        forecast_codes[i] = daily_codes[i].as<int>();
      }

      // Populate data struct and draw current weather (No changes here)
      strcpy(weatherdata.city, "Lake Holiday");
      dtostrf(temp_val, 2, 0, weatherdata.temp);
      itoa(humi_val, weatherdata.humi, 10);
      dtostrf(wind_speed_val, 2, 0, weatherdata.wind_speed);
      strcpy(weatherdata.wind_direction, convertDegToCardinal(wind_deg_val));
      
      weatherdata_select64(code_day);
      weatherDisplay.drawXbm(70, 25, 10, 17, temp);
      weatherDisplay.drawString(85, 25, weatherdata.temp);
      weatherDisplay.drawString(105, 25, (config.temp_unit == 'C') ? "C" : "F");  // Use config
      weatherDisplay.drawXbm(70, 50, 11, 16, hum);
      weatherDisplay.drawString(85, 50, weatherdata.humi);
      weatherDisplay.drawString(105, 50, "%");
      weatherDisplay.drawLine(120, 15, 120, 80);
      weatherDisplay.setFont(ArialMT_Plain_10);
      weatherDisplay.drawString(123, 25, weatherdata.wind_direction);
      weatherDisplay.drawString(148, 25, weatherdata.wind_speed);
      weatherDisplay.drawXbm(125, 35, 40, 40, wind_bits);

    } else {
      Serial.printf("HTTP GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
  } else {
    Serial.println("Unable to connect to host");
  }
}

void printLocalTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    return;
  }

  char buffer[16];
  uint8_t tm_mon_x = 170;
  
  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(tm_mon_x, 60, "Open-Meteo"); // Source name

  // Display Month and Day
  strftime(buffer, sizeof(buffer), "%b %d", &timeinfo); // e.g., "Jul 20"
  weatherDisplay.drawString(tm_mon_x, 22, buffer);

  // Display Time
  weatherDisplay.setFont(ArialMT_Plain_24);
  strftime(buffer, sizeof(buffer), "%H:%M", &timeinfo); // e.g., "16:23"
  weatherDisplay.drawString(190, 33, buffer);
  
  week(timeinfo.tm_wday);
}

void GetNetTime() {
  // Time is already configured in setup() with config.timezone_offset
  printLocalTime();
}

void week(uint8_t day) {
  const char *next_week[7] = {"Sun", "Mon", "Tues", "Wed", "Thur", "Fri", "Sat"};
  weatherDisplay.setFont(ArialMT_Plain_10);

  // Define x-coordinates for the day labels and icons
  int day_x[] = {21, 70, 115, 160, 210, 253};
  int icon_x[] = {16, 63, 109, 155, 201, 247};

  // Loop to display the next 6 days
  for (int i = 0; i < 6; i++) {
    // Display the day name (e.g., "Mon", "Tues")
    weatherDisplay.drawString(day_x[i], 80, next_week[(day + i + 1) % 7]);
    
    // Display the forecast icon for that day
    // forecast_codes[0] is today, so we start with forecast_codes[i + 1] for tomorrow
    weatherdata_select30(icon_x[i], 98, forecast_codes[i + 1]);
  }
}

void VextON(void) {
  pinMode(18, OUTPUT);
  digitalWrite(18, HIGH);
}

void VextOFF(void) {
  pinMode(18, OUTPUT);
  digitalWrite(18, LOW);
}

void loop() {
  // Update button state and check for factory reset
  buttonHandler.update();

  if (buttonHandler.isResetTriggered()) {
    performFactoryReset();
  }

  // Show progress bar during button press
  unsigned long pressDuration = buttonHandler.getPressDuration();
  if (pressDuration > 0 && pressDuration < 5000) {
    uint8_t progress = (pressDuration * 100) / 5000;
    displayFactoryReset(progress);
  }

  // Check AP mode timeout and reboot if exceeded
  if (currentWiFiState == WIFI_AP_MODE) {
    if (wifiManager.isAPTimeoutElapsed()) {
      Serial.println("AP mode timeout reached - rebooting device");
      displayAPTimeout();
      delay(2000);
      ESP.restart();
    }

    // Show timeout warning at 4 minutes (240000 ms)
    unsigned long apElapsed = wifiManager.getAPModeElapsedTime();
    if (apElapsed > 240000 && !apTimeoutWarningShown) {
      Serial.println("AP mode timeout warning - 1 minute remaining");
      apTimeoutWarningShown = true;
      displayAPTimeoutWarning();
    }
  } else {
    // Reset warning flag when leaving AP mode
    apTimeoutWarningShown = false;
  }

  // Monitor WiFi connection (every 30 seconds)
  if (millis() - lastWiFiCheck > WIFI_CHECK_INTERVAL) {
    if (currentWiFiState == WIFI_CONNECTED) {
      wifiManager.handleReconnection();

      // If connection lost, switch to AP mode
      if (!wifiManager.isConnected()) {
        Serial.println("Lost WiFi connection, switching to AP mode");
        wifiManager.startAPMode("WeatherStation-Setup", nullptr);
        currentWiFiState = WIFI_AP_MODE;
        apTimeoutWarningShown = false;
        displayAPMode();
      }
    }
    lastWiFiCheck = millis();
  }

  // Check DST status periodically (every 1 hour)
  if (millis() - lastDSTCheck > DST_CHECK_INTERVAL) {
    updateDSTStatus();
    lastDSTCheck = millis();
  }

  // Handle web server requests
  webServer.handleClient();

  // Note: ESP32 mDNS runs automatically in background, no update() needed

  // Only update weather if connected to WiFi
  if (currentWiFiState == WIFI_CONNECTED) {
    if (millis() - lastWeatherUpdate >= WEATHER_UPDATE_INTERVAL || lastWeatherUpdate == 0) {
      Serial.println("Updating weather weatherDisplay...");

      weatherDisplay.clear();
      Navigation_bar();
      drawImageDemo();
      weatherDisplay.display();

      lastWeatherUpdate = millis();
      Serial.println("Display updated. Next update in 10 minutes...");
    }
  }

  // Check for serial commands (for testing)
  handleSerialCommands();

  delay(10);  // Small delay to prevent watchdog issues
}

// =======================================================================
// === HELPER FUNCTIONS ==================================================
// =======================================================================

/**
 * Display AP mode message on e-ink
 */
void displayAPMode() {
  weatherDisplay.clear();
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(10, 10, "SETUP MODE");

  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(10, 40, "Connect WiFi to:");
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(10, 55, "WeatherStation-Setup");

  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(10, 85, "Open browser:");
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(10, 100, "192.168.4.1");

  weatherDisplay.display();
}

/**
 * Display AP mode timeout warning (1 minute remaining)
 */
void displayAPTimeoutWarning() {
  weatherDisplay.clear();
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(20, 20, "TIMEOUT WARNING");

  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(20, 50, "AP Mode will reboot in");
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(40, 70, "1 MINUTE");

  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(20, 100, "Configure WiFi to continue");

  weatherDisplay.display();
}

/**
 * Display AP mode timeout message
 */
void displayAPTimeout() {
  weatherDisplay.clear();
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(40, 30, "REBOOTING...");

  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(20, 70, "AP timeout reached.");
  weatherDisplay.drawString(20, 90, "Please reconfigure WiFi.");

  weatherDisplay.display();
}

/**
 * Display factory reset progress
 */
void displayFactoryReset(uint8_t progress) {
  weatherDisplay.clear();
  weatherDisplay.setFont(ArialMT_Plain_16);
  weatherDisplay.drawString(30, 20, "FACTORY RESET");

  weatherDisplay.setFont(ArialMT_Plain_10);
  weatherDisplay.drawString(30, 50, "Hold button...");

  // Progress bar
  int barWidth = 200;
  int barHeight = 20;
  int barX = (296 - barWidth) / 2;
  int barY = 80;

  // Draw border
  weatherDisplay.drawRect(barX, barY, barWidth, barHeight);

  // Draw fill
  int fillWidth = (barWidth - 4) * progress / 100;
  weatherDisplay.fillRect(barX + 2, barY + 2, fillWidth, barHeight - 4);

  weatherDisplay.display();
}

/**
 * Perform factory reset
 */
void performFactoryReset() {
  Serial.println("=== FACTORY RESET ===");

  weatherDisplay.clear();
  weatherDisplay.setFont(ArialMT_Plain_24);
  weatherDisplay.drawString(50, 60, "RESETTING...");
  weatherDisplay.display();

  // Clear configuration
  configManager.resetToDefaults();

  delay(2000);

  Serial.println("Rebooting...");
  ESP.restart();
}

/**
 * Check and update DST status based on current date
 * Automatically adjusts timezone offset if DST is active
 */
void updateDSTStatus() {
  if (!config.dst_enabled) {
    Serial.println("DST: Auto-detection disabled");
    return;
  }

  // Get current date from system
  time_t now = time(nullptr);
  struct tm timeinfo = *localtime(&now);

  // Get DST rule for this timezone
  const DSTRule* rule = DSTDetector::findDSTRule(config.timezone_name);

  if (rule == nullptr) {
    Serial.printf("DST: No rule found for timezone '%s'\n", config.timezone_name);
    return;
  }

  // Check if currently in DST period
  bool was_dst = config.is_currently_dst;
  bool is_now_dst = DSTDetector::isInDST(*rule,
                                          timeinfo.tm_year + 1900,
                                          timeinfo.tm_mon + 1,
                                          timeinfo.tm_mday);

  // Update timezone offset if DST status changed
  if (is_now_dst != was_dst) {
    config.is_currently_dst = is_now_dst;
    config.timezone_offset = DSTDetector::getEffectiveOffset(*rule,
                                                              timeinfo.tm_year + 1900,
                                                              timeinfo.tm_mon + 1,
                                                              timeinfo.tm_mday);

    // Apply new timezone offset to system
    configTime(config.timezone_offset, 0, config.ntp_server);

    // Save updated DST status
    configManager.setCurrentDSTStatus(is_now_dst);

    Serial.printf("DST: Status changed - now %s (offset: %d seconds)\n",
                  is_now_dst ? "ACTIVE" : "INACTIVE",
                  config.timezone_offset);
  } else {
    Serial.printf("DST: Currently %s (offset: %d seconds)\n",
                  is_now_dst ? "ACTIVE" : "INACTIVE",
                  config.timezone_offset);
  }
}

/**
 * Set default configuration values
 * Called on first boot or after factory reset
 */
void setDefaultConfig() {
  // Copy the existing hardcoded values as defaults
  // NOTE: Don't set a default SSID - device should start in AP mode on factory reset
  strcpy(config.wifi_ssid, "");
  strcpy(config.wifi_password, "");

  config.latitude = 39.10;
  config.longitude = -78.25;
  config.timezone_offset = -14400;  // EDT (-4 hours)
  strcpy(config.timezone_name, "America/New_York");  // Default timezone name

  config.temp_unit = 'F';  // Fahrenheit
  config.wind_unit = 'M';  // mph

  strcpy(config.ntp_server, "pool.ntp.org");
  strcpy(config.admin_password, "admin");

  config.mdns_enabled = true;  // Enable mDNS by default
  strcpy(config.mdns_hostname, "weatherstation");  // Default hostname

  config.dst_enabled = true;  // Enable automatic DST by default
  config.is_currently_dst = false;

  config.configured = true;
  config.wifi_failures = 0;

  Serial.println("Default configuration set");
}

/**
 * Handle serial commands for testing
 * Commands:
 *   help - Show available commands
 *   status - Show current configuration
 *   save_test - Save test configuration
 *   load_test - Load configuration
 *   reset - Factory reset
 *   update - Force weather update
 */
void handleSerialCommands() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "help") {
      Serial.println("\n=== Available Commands ===");
      Serial.println("  help      - Show this help");
      Serial.println("  status    - Show current configuration");
      Serial.println("  save      - Save current config to NVS");
      Serial.println("  load      - Reload config from NVS");
      Serial.println("  reset     - Factory reset (clear all config)");
      Serial.println("  update    - Force weather update now");
      Serial.println("  wifi      - Test WiFi update");
      Serial.println("  units     - Test units update");
      Serial.println("========================\n");
    }
    else if (cmd == "status") {
      Serial.println("\n=== Current Configuration ===");
      Serial.printf("  WiFi SSID: %s\n", config.wifi_ssid);
      Serial.printf("  WiFi Password: %s\n", config.wifi_password);
      Serial.printf("  Latitude: %.4f\n", config.latitude);
      Serial.printf("  Longitude: %.4f\n", config.longitude);
      Serial.printf("  Timezone Offset: %d seconds\n", config.timezone_offset);
      Serial.printf("  Temp Unit: %c (%s)\n", config.temp_unit,
                    config.temp_unit == 'C' ? "Celsius" : "Fahrenheit");
      Serial.printf("  Wind Unit: %c (%s)\n", config.wind_unit,
                    config.wind_unit == 'K' ? "km/h" : "mph");
      Serial.printf("  NTP Server: %s\n", config.ntp_server);
      Serial.printf("  Admin Password: %s\n", config.admin_password);
      Serial.printf("  Configured: %s\n", config.configured ? "Yes" : "No");
      Serial.printf("  WiFi Failures: %d\n", config.wifi_failures);
      Serial.println("============================\n");
    }
    else if (cmd == "save") {
      if (configManager.saveConfig(config)) {
        Serial.println("Configuration saved successfully!");
      } else {
        Serial.println("Failed to save configuration!");
      }
    }
    else if (cmd == "load") {
      if (configManager.loadConfig(config)) {
        Serial.println("Configuration loaded successfully!");
      } else {
        Serial.println("Failed to load configuration!");
      }
    }
    else if (cmd == "reset") {
      Serial.println("Performing factory reset...");
      configManager.resetToDefaults();
      Serial.println("Reset complete! Rebooting in 3 seconds...");
      delay(3000);
      ESP.restart();
    }
    else if (cmd == "update") {
      Serial.println("Forcing weather update...");
      lastWeatherUpdate = 0;  // Trigger immediate update
    }
    else if (cmd == "wifi") {
      Serial.println("Testing WiFi update...");
      if (configManager.updateWiFi("TestSSID", "TestPassword123")) {
        Serial.println("WiFi config updated!");
        configManager.loadConfig(config);  // Reload to verify
        Serial.printf("New SSID: %s\n", config.wifi_ssid);
      }
    }
    else if (cmd == "units") {
      Serial.println("Testing units update...");
      char newTemp = (config.temp_unit == 'C') ? 'F' : 'C';
      char newWind = (config.wind_unit == 'K') ? 'M' : 'K';
      if (configManager.updateUnits(newTemp, newWind)) {
        Serial.println("Units updated!");
        configManager.loadConfig(config);  // Reload to verify
        Serial.printf("New temp unit: %c, New wind unit: %c\n",
                      config.temp_unit, config.wind_unit);
      }
    }
    else if (cmd.length() > 0) {
      Serial.println("Unknown command. Type 'help' for available commands.");
    }
  }
}