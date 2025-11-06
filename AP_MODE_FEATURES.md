# Weather Station - AP Mode and Configuration Features

## Summary of Implementation

This document details the features implemented for improved AP mode management and configuration handling.

---

## Feature 1: AP Mode Auto-Reboot (5 Minutes)

### What was added:
The device will automatically reboot after 5 minutes in AP mode to prevent indefinite operation in setup mode.

### Implementation Details:

#### WiFiManager.h Changes:
- Added `AP_MODE_TIMEOUT_MS` constant: 300,000 milliseconds (5 minutes)
- Added `apModeStartTime` private variable to track when AP mode started
- Added two new public methods:
  - `bool isAPTimeoutElapsed()` - Checks if 5 minutes have passed in AP mode
  - `unsigned long getAPModeElapsedTime()` - Returns milliseconds elapsed in AP mode

#### WiFiManager.cpp Changes:
- Modified `begin()`: Initialize `apModeStartTime = 0`
- Modified `startAPMode()`: Set `apModeStartTime = millis()` when AP mode starts
- Added `isAPTimeoutElapsed()` implementation: Returns true if in AP mode AND elapsed time >= 300000ms
- Added `getAPModeElapsedTime()` implementation: Returns elapsed time in AP mode or 0 if not in AP mode

#### weather_station.ino Changes:
- Added `apTimeoutWarningShown` flag to track warning display status
- Added AP timeout check in main loop:
  - **At 5 minutes**: Triggers reboot with "REBOOTING..." display
  - **At 4 minutes**: Shows timeout warning with "1 MINUTE remaining" message
  - **On reboot**: Saves current configuration to NVS before restart

#### New Display Functions:
```cpp
displayAPTimeoutWarning()  // Shows "TIMEOUT WARNING" with 1 minute countdown
displayAPTimeout()         // Shows "REBOOTING..." message
```

### Behavior:
1. When device enters AP mode, timer starts
2. At 4 minutes: Display shows warning about 1 minute remaining
3. At 5 minutes: Device automatically reboots (configuration is preserved in NVS)
4. After reboot: Device attempts to reconnect using saved WiFi credentials

---

## Feature 2: Persistent Configuration (Already Implemented)

### Details:
Configuration is automatically saved to ESP32 NVS (Non-Volatile Storage) via `ConfigManager`:

**Saved Settings:**
- WiFi SSID and password
- Location (latitude, longitude, timezone)
- Display units (temperature: C/F, wind: mph/kmh/kn/ms)
- NTP server
- Admin password
- mDNS settings (enabled/disabled, hostname)

**Behavior:**
- Configuration persists across power cycles
- Configuration persists when device enters AP mode
- Configuration persists across factory resets (if user doesn't explicitly reset)
- Configuration is only reset when:
  1. Web interface "Factory Reset" button is clicked
  2. Serial command `reset` is sent
  3. Button is held for 5 seconds (GPIO 17)

**Files Involved:**
- `ConfigManager.h` (137 lines) - Configuration struct and interface
- `ConfigManager.cpp` (265 lines) - NVS storage implementation

---

## Feature 3: Clear Configuration Button (Already Implemented)

### Location:
Web Interface accessible at: `192.168.4.1` (in AP mode) or device IP address (when connected)

### Details:
**Web Interface has:**
- "Factory Reset" button in the configuration panel
- Located in the settings section
- Requires confirmation with password

**API Endpoint:**
- `POST /api/reset` - Triggers factory reset with admin password confirmation

**What It Does:**
1. Clears all NVS configuration
2. Restores device to default settings
3. Automatically reboots device
4. After reboot: Device enters AP mode for reconfiguration

**Code Location:**
- Handler: `WebServerManager.cpp:588` - `handleFactoryReset()`
- UI: `web_ui.h:810-836` - Factory reset button and confirmation dialog

---

## Feature 4: Limited Reset Options (Already Implemented)

### Reset Methods Available:

#### Method 1: Web Interface Button
- **Location**: Configuration settings panel
- **Access**: At `192.168.4.1` (AP mode) or device IP (when connected)
- **Authentication**: Admin password required
- **Effect**: Factory reset with confirmation

#### Method 2: Serial Command
- **Command**: Type `reset` in Serial Monitor (115200 baud)
- **Effect**: Factory reset and reboot
- **Code**: `weather_station.ino:640-646`

#### Method 3: Physical Button Press
- **GPIO**: GPIO 17
- **Duration**: Hold for 5 seconds
- **Visual Feedback**: Progress bar on display
- **Effect**: Factory reset and reboot

### What is NOT Reset:
- Configuration is NOT reset when WiFi connection fails
- Configuration is NOT reset when device enters AP mode due to WiFi loss
- Configuration is NOT reset on low battery or power cycles
- Only explicit reset actions clear the configuration

---

## Testing Guide

### Test 1: AP Mode Timeout
1. Flash the device
2. Don't configure WiFi (device enters AP mode automatically)
3. Do NOT connect to the WiFi or configure anything
4. At 4 minutes: Device should display "TIMEOUT WARNING"
5. At 5 minutes: Device should display "REBOOTING..." and restart
6. After reboot: Device should attempt to reconnect to previous WiFi (if any) or re-enter AP mode

### Test 2: Configuration Persistence
1. Configure WiFi via web interface
2. Power cycle the device
3. Device should retain WiFi configuration and attempt to connect
4. Check Serial Monitor for: "Found credentials for SSID: [your_ssid]"

### Test 3: Factory Reset via Web
1. Access web interface at device IP or `192.168.4.1`
2. Scroll to bottom - locate "Factory Reset" button
3. Click button and confirm with admin password
4. Device should reboot and return to AP mode ("SETUP MODE")
5. Original WiFi configuration should be cleared

### Test 4: Factory Reset via Serial
1. Open Serial Monitor (115200 baud)
2. Type: `reset`
3. Device should reboot
4. Check for message: "Performing factory reset..."

### Test 5: Factory Reset via Button
1. Locate GPIO 17 button on device
2. Hold button for 5 seconds
3. Display should show progress bar
4. At 5 seconds: Device reboots
5. After reboot: Device enters AP mode

### Test 6: AP Mode Exits When WiFi Connected
1. Device in AP mode (4-minute warning showing)
2. Configure WiFi credentials via web interface
3. Device should reconnect and exit AP mode
4. Timeout counter should reset
5. Display should show weather information

---

## Code Changes Summary

### Files Modified:
1. **WiFiManager.h** (+17 lines)
   - Added timeout constant and tracking variable
   - Added new public methods for timeout checking

2. **WiFiManager.cpp** (+48 lines)
   - Implemented timeout checking logic
   - Record AP mode start time

3. **weather_station.ino** (+89 lines)
   - Added AP timeout check in main loop
   - Added warning display at 4 minutes
   - Added timeout/reboot display at 5 minutes
   - Added helper functions for timeout messages

### Total Changes: ~154 lines of new code

---

## Default Configuration

When device boots without any saved configuration:

```
WiFi SSID: weather
WiFi Password: password
Latitude: 39.10
Longitude: -78.25
Timezone: -14400 seconds (EDT)
Temperature Unit: Fahrenheit (F)
Wind Unit: mph
NTP Server: pool.ntp.org
Admin Password: admin
mDNS: Enabled
mDNS Hostname: weatherstation
```

---

## Important Notes

1. **Configuration is Not Lost**: Configuration survives AP mode timeouts and reboots
2. **AP Timeout Trigger**: Only when in AP mode for 5+ minutes
3. **Early Exit**: Connecting to WiFi within 5 minutes prevents reboot
4. **Serial Baud Rate**: 115200 for all serial communication
5. **Button Press Duration**: Must hold for exactly 5 seconds for factory reset
6. **Web Interface Password**: Default is "admin" - change on first login

---

## Troubleshooting

### Device Reboots Every 5 Minutes
- **Cause**: Device cannot connect to configured WiFi
- **Fix**: Reconfigure WiFi via web interface with correct credentials

### Configuration Lost After Reboot
- **Cause**: Factory reset triggered
- **Fix**: Check if button was pressed or reset command was sent

### AP Mode Not Showing Warning
- **Cause**: Device connected within 4 minutes
- **Fix**: Wait in AP mode past 4 minutes or force disconnect from configured WiFi

### Cannot Access Web Interface
- **Cause**: Device may have successfully connected
- **Fix**: Access at device's local IP (shown on display) instead of 192.168.4.1

---

## Future Enhancements

Potential improvements for future versions:
1. Configurable AP timeout duration (currently fixed at 5 minutes)
2. Countdown timer display in AP mode
3. WiFi signal strength monitoring during connection attempts
4. Scheduled AP mode for periodic updates
5. Multiple WiFi network support (fallback to secondary SSID)

---

## References

- **WiFiManager**: Handles all WiFi connection logic and AP mode
- **ConfigManager**: Handles NVS storage and configuration persistence
- **WebServerManager**: Provides REST API and web interface
- **ButtonHandler**: Handles physical reset button
- **E-ink Display**: Shows user-friendly messages and status

---

Generated: 2025-11-06
Device: Heltec ESP32 VME290 (DEPG0290BxS800FxX_BW)
