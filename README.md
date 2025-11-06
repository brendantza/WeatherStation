# ESP32 Weather Station with Web Configuration

A comprehensive weather station built for Heltec ESP32 boards with E-ink displays. Features a modern web interface for configuration, automatic WiFi management with AP fallback, and mDNS discovery.

## Features

### Core Functionality
- **Real-time Weather Display**: Fetches weather data from Open-Meteo API
- **7-Day Forecast**: Shows current conditions plus 6-day forecast
- **E-ink Display**: 296x128 pixel display with weather icons
- **Battery Monitoring**: Shows battery level on display

### Web Configuration Interface
- **Modern Responsive UI**: Clean, mobile-friendly web interface
- **Cookie-based Authentication**: Secure password protection
- **Real-time Status**: Shows device mode, IP address, and uptime
- **Configurable Settings**:
  - WiFi credentials (SSID & password)
  - Location (latitude, longitude, timezone)
  - Display units (Celsius/Fahrenheit, km/h/mph)
  - Admin password
  - mDNS hostname
  - mDNS enable/disable

### Network Features
- **Automatic WiFi Connection**: 5 retry attempts with exponential backoff
- **AP Mode Fallback**: Automatically creates setup network if WiFi fails
- **mDNS Discovery**: Access device at `http://[hostname].local/` (configurable)
- **Reconnection Monitoring**: Automatic reconnection every 30 seconds

### Physical Controls
- **Factory Reset Button**: GPIO 21 long-press (5 seconds) with progress bar
- **Web-based Reboot**: Restart device from web interface

### Advanced Features
- **Timezone Management**: IANA timezone names with automatic DST detection
- **OTA Firmware Updates**: Update firmware directly from web interface
- **AP Mode Auto-Reboot**: Automatically reboot from AP mode after 5 minutes to reconnect to WiFi
- **DST Automatic Detection**: Intelligently handles daylight saving time transitions

## Hardware Requirements

- **Heltec ESP32 Board**: WiFi LoRa 32 (V3) or compatible VME290 series
- **E-ink Display**: DEPG0290BxS800FxX_BW (296x128 pixels)
- **Button**: Connected to GPIO 21 for factory reset (short press) and firmware upload trigger
- **USB Cable**: For programming and power

## Software Requirements

### Arduino IDE Libraries
- Heltec ESP32 Dev-Boards (v2.1.4+)
- ArduinoJson
- WiFi (built-in ESP32)
- HTTPClient (built-in ESP32)
- ESPmDNS (built-in ESP32)

### Installation

1. **Install Arduino IDE** (1.8.x or 2.x)
2. **Add ESP32 Board Support**:
   - File → Preferences
   - Add to Additional Board Manager URLs:
     ```
     https://github.com/Heltec-Aaron-Lee/WiFi_Kit_series/releases/download/x.x.x/package_heltec_esp32_index.json
     ```
3. **Install Libraries**:
   - Tools → Manage Libraries
   - Search and install: ArduinoJson

4. **Select Board**:
   - Tools → Board → ESP32 Arduino → Heltec WiFi LoRa 32 (V3)

## Getting Started

### First-Time Setup

1. **Upload the Code**:
   ```bash
   arduino-cli upload -p <PORT> --fqbn esp32:esp32:heltec_wifi_lora_32_V3 weather_station.ino
   ```

2. **Connect to AP Mode**:
   - On first boot, device creates WiFi network: "WeatherStation-Setup"
   - Connect your phone/laptop to this network
   - Open browser to: `http://192.168.4.1/`

3. **Configure WiFi**:
   - Login with password: `admin` (change immediately!)
   - Enter your WiFi credentials
   - Save and device will reboot

4. **Access Device**:
   - After reboot, access at: `http://weatherstation.local/` (if mDNS enabled)
   - Or use the IP address shown on the display

### Default Configuration

```
SSID: "weather"
Password: "password"
Location: 39.10, -78.25 (Winchester, VA)
Timezone: "America/New_York" (with automatic DST detection)
Temp Unit: Fahrenheit
Wind Unit: mph
Admin Password: "admin"
mDNS Hostname: "weatherstation"
mDNS Enabled: true
AP Mode Auto-Reboot: Enabled (5 minutes)
```

**⚠️ IMPORTANT**: Change default WiFi credentials and admin password before deployment!

## Web Interface

### Access Methods
- **Station Mode**: `http://[device-ip]/` or `http://[hostname].local/`
- **AP Mode**: `http://192.168.4.1/`
- **Login**: Default password is `admin`

### Configuration Sections

1. **WiFi Settings**: Configure network credentials
2. **Location Settings**: Set latitude, longitude, and timezone (with automatic DST detection)
3. **Display Units**: Choose temperature and wind speed units
4. **Admin Password**: Change web interface password
5. **Network Discovery**: Configure mDNS hostname and enable/disable
6. **Firmware Update**: Upload `.bin` files for over-the-air (OTA) updates
7. **System Control**: Reboot device from web interface
8. **Danger Zone**: Factory reset (requires confirmation)

## Architecture

```
┌────────────────────────────────────────────┐
│       ESP32 Weather Station                │
├────────────────────────────────────────────┤
│  ┌──────────┐  ┌──────────┐  ┌──────────┐ │
│  │  Button  │  │   WiFi   │  │   Web    │ │
│  │ Handler  │  │ Manager  │  │  Server  │ │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘ │
│       │             │              │        │
│       └─────────────┼──────────────┘        │
│                     │                        │
│            ┌────────▼────────┐              │
│            │  ConfigManager  │              │
│            │   (NVS Storage) │              │
│            └─────────────────┘              │
└────────────────────────────────────────────┘
```

### File Structure

```
weather_station/
├── weather_station.ino       # Main sketch
├── ConfigManager.h           # Configuration management interface
├── ConfigManager.cpp         # Persistent NVS storage
├── WiFiManager.h            # WiFi connection interface
├── WiFiManager.cpp          # Retry logic and AP fallback
├── ButtonHandler.h          # Factory reset button interface
├── ButtonHandler.cpp        # Long-press detection with serial logging
├── WebServerManager.h       # Web server interface
├── WebServerManager.cpp     # HTTP endpoints and authentication
├── FirmwareUpdater.h        # OTA firmware update interface
├── FirmwareUpdater.cpp      # Firmware flashing wrapper
├── DSTRules.h              # DST rule definitions for timezones
├── DSTRules.cpp            # Automatic DST detection logic
├── web_ui.h                # Embedded HTML/CSS/JS web interface
├── images.h                # Weather icon bitmaps (XBM format)
└── README.md               # This file
```

## Memory Usage

| Component | SRAM | Flash |
|-----------|------|-------|
| WiFi Stack | ~120KB | ~200KB |
| E-ink Display | ~80KB | ~50KB |
| ConfigManager | ~2KB | ~5KB |
| WiFiManager | ~30 bytes | ~4KB |
| WebServer | ~25KB | ~15KB |
| ButtonHandler | ~20 bytes | ~2KB |
| Web UI (HTML) | 0KB | ~15KB |
| **Total** | **~227KB** | **~291KB** |
| **Available** | **293KB (56%)** | **3805KB (93%)** |

## API Endpoints

All endpoints except `/` and `/api/login` require authentication.

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/` | Main UI or login page |
| GET | `/status` | Current configuration (JSON) |
| POST | `/api/login` | Authenticate user |
| GET | `/api/logout` | Clear session |
| POST | `/api/wifi` | Update WiFi settings |
| POST | `/api/location` | Update location and timezone |
| POST | `/api/units` | Update display units |
| POST | `/api/password` | Change admin password |
| POST | `/api/mdns` | Enable/disable mDNS |
| POST | `/api/hostname` | Change mDNS hostname |
| POST | `/api/firmware` | Upload firmware file (multipart/form-data) |
| GET | `/api/firmware/status` | Get firmware upload status |
| POST | `/api/reboot` | Reboot device |
| POST | `/api/reset` | Factory reset |

## Troubleshooting

### Web Interface Not Accessible
- Check Serial Monitor (115200 baud) for IP address
- Ensure device is on same network
- Try AP mode: connect to "WeatherStation-Setup" → `http://192.168.4.1/`
- Check firewall settings

### WiFi Won't Connect
- Verify SSID/password in configuration
- Check signal strength
- Try factory reset (hold button for 5 seconds)
- Use AP mode to reconfigure

### Button Not Working
- Verify GPIO 21 is available on your board
- Check button wiring (connect between GPIO 21 and GND)
- Hold button for full 5 seconds (factory reset)
- Check Serial Monitor (115200 baud) for button press messages
- Firmware upload requires active web interface and proper authentication

### Display Issues
- Try power cycle
- Check display connections (SPI: rst=5, dc=4, cs=3, busy=6, sck=2, mosi=1)
- Verify display library version

### Firmware Update Issues
- **Upload Failed**: Check serial monitor (115200 baud) for "OTA:" messages
- **Size Mismatch**: Ensure uploading a `.bin` file (not `.hex` or `.elf`)
- **Connection Reset**: Device may have rebooted during upload - check if new firmware is running
- **File Not Found**: Verify file path and extension is `.bin`
- **Authentication Required**: Ensure you're logged in to the web interface before uploading
- **Monitor Progress**: Open browser console (F12) and serial monitor to see upload progress

**Serial Output During Successful Firmware Update**:
```
OTA: Firmware upload request received
OTA: Upload started, filename: weather_station.ino.bin
OTA: Firmware update started
OTA: Received XXXX bytes
OTA: Upload complete, received XXXXX bytes
OTA: All data received, finalizing update...
OTA: Update successful, rebooting in 1 second...
```

## Security Considerations

⚠️ **Important Security Notes**:

- Web interface uses HTTP (not HTTPS)
- **Use on trusted networks only**
- Change default admin password immediately
- Session cookies expire after 24 hours
- No rate limiting on login attempts
- Suitable for home/private network use
- **Not recommended for public internet exposure**

## Recent Updates

**v2.0.0** (Current):
- ✅ OTA firmware updates via web interface
- ✅ Automatic DST detection with IANA timezone support
- ✅ AP mode auto-reboot after 5 minutes
- ✅ Button GPIO changed to GPIO 21 with factory reset support
- ✅ Current timezone display in status bar
- ✅ Improved web UI with progress indicators

## Future Enhancements

Potential features for future development:
- HTTPS support with self-signed certificates
- Weather history and graphing
- Deep sleep mode for battery operation
- Captive portal for AP mode
- Multi-language support
- Multiple weather API sources
- Alert notifications
- Home automation integration (MQTT)
- Rollback functionality for firmware updates
- Update scheduling and automatic updates

## License

This project is provided as-is for educational and personal use.

## Credits

- **Open-Meteo API**: Free weather data (https://open-meteo.com/)
- **Heltec Automation**: ESP32 boards and display libraries
- **ArduinoJson**: JSON parsing library

## Support

For issues, questions, or contributions, please open an issue on the GitHub repository.

---

**Version**: 2.0.0
**Last Updated**: 2025-11-06
**Hardware**: Heltec ESP32 VME290 with E-ink display
**Status**: Production Ready
