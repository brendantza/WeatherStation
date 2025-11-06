# Timezone Selector - User-Friendly Interface

## Overview

The weather station web interface now features a user-friendly **timezone dropdown selector** instead of requiring users to manually enter timezone offsets in seconds. This makes configuring the device much easier and less error-prone.

---

## What Changed

### Before
- Users had to manually enter timezone offset in seconds
- Example values: `-14400`, `-18000`, `0`, `3600`, `28800`
- Confusing for most users who think in terms of timezone names
- Error-prone (easy to get the math wrong)

### After
- Users simply select their timezone from a dropdown list
- Organized by UTC offset (UTC-11 to UTC+12)
- Clear city/region names with timezone abbreviations
- No manual calculation needed

---

## How to Use

### 1. Accessing the Timezone Selector

1. Open the web interface at device IP or `192.168.4.1`
2. Navigate to **"Location Settings"** section
3. Look for the **"Timezone"** dropdown (replaces the old text input)

### 2. Selecting Your Timezone

**Simple Steps:**
1. Click the timezone dropdown
2. Find your timezone in the list
   - Organized by UTC offset (easiest way to find it)
   - City/region names with timezone abbreviations
3. Click to select

**Example: New York Area Users**
- For **Eastern Standard Time (EST)**: Select `UTC-5:00 (New York/EST)`
- For **Eastern Daylight Time (EDT)**: Select `UTC-4:00 (New York/EDT)`

### 3. Saving Your Changes

1. Confirm Latitude and Longitude are correct
2. Click **"Save Location"** button
3. Device will confirm: "Location saved. Reboot required."
4. You may need to reboot the device for changes to take effect

---

## Available Timezones

The timezone selector includes 60+ timezone options covering the entire world:

### UTC+12 to UTC+11 (Eastern Hemisphere)
- Fiji Time
- New Zealand (NZDT)
- Sydney (AEDT)
- Brisbane (AEST)
- Melbourne (AEDT)
- Perth (AWST)

### UTC+9 to UTC+8
- Tokyo, Seoul, Shanghai
- Singapore, Hong Kong, Manila
- Bangkok, Jakarta

### UTC+7 to UTC+4
- Dhaka, India
- Pakistan, UAE, Caucasus

### UTC+3 to UTC+0
- Moscow, East Africa
- Cairo, Athens, Helsinki
- Paris, Berlin, Rome, Amsterdam
- London, Dublin, Lisbon

### UTC-1 to UTC-6
- Azores
- São Paulo, Buenos Aires
- New York, Toronto, Venezuela
- Chicago, Mexico City, Denver

### UTC-7 to UTC-11
- Phoenix, Los Angeles
- San Francisco, Vancouver
- Anchorage, Hawaii
- American Samoa

---

## Technical Details

### How It Works

The timezone selector uses two JavaScript mappings:

1. **TIMEZONE_TO_OFFSET** - Converts timezone name to seconds
   - Key: Timezone name (e.g., "UTC-4:00 (New York/EDT)")
   - Value: Offset in seconds (e.g., -14400)

2. **getTimezoneNameFromOffset()** - Converts offset back to name
   - Used when loading saved configuration
   - Displays the correct timezone when device boots

### Data Flow

```
User selects timezone name from dropdown
        ↓
JavaScript converts to offset (seconds)
        ↓
Sends to /api/location endpoint
        ↓
Server stores offset in NVS
        ↓
On reload, converts offset back to timezone name
        ↓
Displays in dropdown for user
```

### Supported Timezone Offsets

- **Full hours**: UTC-11 to UTC+12 (1-hour increments)
- **Half-hour**: UTC+5:30 (India Standard Time)

**Note**: Half-hour and quarter-hour offsets (like Nepal's UTC+5:45) are not currently included. If you need these, additional timezones can be added.

---

## Daylight Saving Time (DST)

### Important!

The timezone selector includes **both DST and standard time versions** for regions that observe daylight saving:

**Example - New York:**
- `UTC-5:00 (New York/EST)` - Winter (standard time)
- `UTC-4:00 (New York/EDT)` - Summer (daylight time)

### What You Need to Do

1. **Check current date** - Is daylight saving time currently active?
2. **Select appropriate timezone**:
   - During winter months → Select "EST" (Eastern Standard Time)
   - During summer months → Select "EDT" (Eastern Daylight Time)
3. **Update when DST changes** - Switch timezone when DST starts/ends

### Automatic vs Manual

The ESP32 **cannot automatically detect DST changes** because:
- ESP32 hardware doesn't track calendar years/rules
- Different regions have different DST rules
- Requires manual update when DST transitions occur

**Future Enhancement:** Consider implementing a monthly/seasonal DST switcher for automatic updates.

---

## Timezone List Reference

### Quick Lookup by Region

**North America (UTC-8 to UTC-5)**
- Los Angeles: UTC-8:00 (PST/PDT)
- Denver: UTC-7:00 (MST/MDT)
- Chicago: UTC-6:00 (CST/CDT)
- New York: UTC-5:00 (EST/EDT)

**South America (UTC-3 to UTC-5)**
- São Paulo: UTC-3:00 (BRT)
- Buenos Aires: UTC-3:00 (ART)
- Lima: UTC-5:00 (PET)

**Europe (UTC+0 to UTC+2)**
- London: UTC+0:00 (GMT/BST)
- Paris/Berlin: UTC+1:00 (CET/CEST)
- Athens/Cairo: UTC+2:00 (EET/EEST)

**Africa (UTC+2 to UTC+3)**
- Cairo: UTC+2:00 (EET)
- East Africa: UTC+3:00 (EAT)

**Asia (UTC+5:30 to UTC+9)**
- India: UTC+5:30 (IST)
- Thailand: UTC+7:00 (ICT)
- Hong Kong/Singapore: UTC+8:00 (HKT/SGT)
- Japan/Korea: UTC+9:00 (JST/KST)

**Oceania (UTC+10 to UTC+12)**
- Australia: UTC+10:00 to UTC+11:00 (AEST/AEDT)
- New Zealand: UTC+12:00 (NZDT)

---

## Troubleshooting

### Issue: Timezone dropdown shows blank after loading

**Solution:**
- Device may be using an unsupported timezone offset
- Select your timezone again and save
- Restart the device

### Issue: Time on device seems incorrect

**Cause 1: Wrong DST Selection**
- Device is set to summer time but it's winter (or vice versa)
- Select the correct timezone (EST vs EDT, PST vs PDT, etc.)

**Cause 2: Not Synced Yet**
- Device needs time to sync via NTP
- Wait 30 seconds and check again
- Verify NTP server is accessible

**Cause 3: Location Coordinates Wrong**
- Check that latitude/longitude are correct
- Some timezones depend on geography too

### Issue: Device shows different time than expected

**Steps to Verify:**
1. Check web interface for current timezone selection
2. Confirm device latitude/longitude match your location
3. Note current DST status in your region
4. Select correct DST variant (EDT vs EST, etc.)
5. Reboot device and wait for NTP sync

---

## Migration from Old Format

If you previously configured timezone by seconds offset:

**Old Method Example:**
- Input: `-14400` (seconds)
- Represents: UTC-4:00

**New Method:**
1. Click timezone dropdown
2. Find matching UTC offset
3. Select city/region variant
4. Save

**Conversion Reference:**
- Every 3600 seconds = 1 hour difference from UTC
- Negative values = West of UTC (Americas, some Africa)
- Positive values = East of UTC (Europe, Asia, Oceania)

---

## For Developers

### Adding New Timezones

To add more timezone options:

1. **Edit web_ui.h**, find timezone dropdown (around line 416)
2. **Add new `<option>` tag:**
   ```html
   <option value="UTC+5:45 (Nepal)">UTC+5:45 Nepal (NPT)</option>
   ```

3. **Add to TIMEZONE_TO_OFFSET mapping** (around line 637):
   ```javascript
   "UTC+5:45 (Nepal)": 20700  // 5*3600 + 45*60 = 20700 seconds
   ```

4. **Test:**
   - Save and reload interface
   - Verify dropdown shows new timezone
   - Confirm it saves correctly

### Testing Timezone Changes

**Test Procedure:**
1. Save different timezone option
2. Reload page - confirm timezone selection is preserved
3. Reboot device
4. Check web interface - timezone still selected correctly
5. Verify device shows time with new timezone applied

---

## Features Summary

✅ **User-Friendly** - Dropdown instead of confusing offsets
✅ **Organized** - Grouped by UTC offset for easy finding
✅ **DST-Aware** - Separate entries for standard and daylight time
✅ **Global** - 60+ timezones covering all regions
✅ **Validated** - Error messages if timezone not selected
✅ **Persistent** - Timezone selection survives reboots
✅ **Backward-Compatible** - Existing devices can still use old format

---

## Future Enhancements

Potential improvements for future versions:

1. **Automatic DST Detection** - Detect DST transition dates automatically
2. **Geolocation Preset** - Auto-select timezone based on coordinates
3. **Search Function** - Search by city name
4. **Custom Offsets** - Allow manual input for unsupported offsets
5. **Quarter-Hour Zones** - Add Nepal (UTC+5:45) and other quarter-hour zones
6. **Favorites** - Save multiple timezone presets
7. **DST Scheduler** - Automatic DST switching on known dates

---

## Questions & Support

### Common Questions

**Q: Why are there two New York entries (EST and EDT)?**
A: Because New York uses daylight saving time. Select EST in winter, EDT in summer.

**Q: Can I set a custom timezone?**
A: Currently, only listed timezones are supported. Contact the developer to add new ones.

**Q: What if my timezone isn't listed?**
A: Find the closest matching UTC offset in the list, or contact to request addition.

**Q: Do I need to change timezone twice a year?**
A: Yes, when DST starts and ends. Set a reminder to switch on known DST dates.

**Q: Can the device auto-detect DST?**
A: Not currently. This is a potential future enhancement.

---

Generated: 2025-11-06
Device: Heltec ESP32 VME290
Feature: User-Friendly Timezone Selector
