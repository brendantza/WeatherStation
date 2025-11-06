# Quick Timezone Setup Guide

## 🎯 What's New?

The weather station now has a **simple timezone selector dropdown** instead of confusing numbers!

---

## ⚡ Quick Start (30 seconds)

1. Open web interface at device IP
2. Go to **"Location Settings"** section
3. Click the **"Timezone"** dropdown
4. Find and select your timezone (e.g., `UTC-4:00 New York (EDT)`)
5. Click **"Save Location"**
6. Done! ✅

---

## 🌍 Find Your Timezone

### US Timezones
| Region | Winter (Standard) | Summer (Daylight) |
|--------|-------------------|-------------------|
| **East Coast** | UTC-5:00 (EST) | UTC-4:00 (EDT) |
| **Central** | UTC-6:00 (CST) | UTC-5:00 (CDT) |
| **Mountain** | UTC-7:00 (MST) | UTC-6:00 (MDT) |
| **West Coast** | UTC-8:00 (PST) | UTC-7:00 (PDT) |
| **Alaska** | - | UTC-9:00 (AKDT) |
| **Hawaii** | UTC-10:00 (HST) | UTC-10:00 (HST) |

### Common International Timezones
| Location | Timezone |
|----------|----------|
| **London** | UTC+0:00 (GMT) |
| **Paris/Berlin** | UTC+1:00 (CEST) |
| **Cairo** | UTC+2:00 (EET) |
| **Moscow** | UTC+3:00 (MSK) |
| **Dubai** | UTC+4:00 (GST) |
| **India** | UTC+5:30 (IST) |
| **Bangkok** | UTC+7:00 (ICT) |
| **Singapore** | UTC+8:00 (SGT) |
| **Tokyo** | UTC+9:00 (JST) |
| **Sydney** | UTC+10:00 to UTC+11:00 |
| **Auckland** | UTC+12:00 (NZDT) |

---

## ⚠️ Daylight Saving Time (DST)

### Important!
- **Winter**: Select timezone with "EST" or "ST" (Standard Time)
- **Summer**: Select timezone with "EDT" or "DT" (Daylight Time)

### Example
**New York in December** → Select `UTC-5:00 (New York/EST)`
**New York in July** → Select `UTC-4:00 (New York/EDT)`

---

## ✅ Verification

After saving, verify it worked:
- [ ] Device shows correct time on display
- [ ] Time matches your local clock
- [ ] Web interface still shows selected timezone

If time seems off:
1. Wait 30 seconds for NTP sync
2. Check that correct DST variant is selected
3. Verify latitude/longitude are correct
4. Reboot device

---

## ❓ Troubleshooting

**Q: Time is off by 1 hour**
A: You selected the wrong DST variant (EST vs EDT). Change and save.

**Q: Timezone dropdown is blank**
A: Device has unsupported timezone. Select your timezone again.

**Q: Can't find my timezone**
A: Look for the closest UTC offset to your location in the dropdown list.

---

## 📋 Complete Timezone List

**UTC-11** | American Samoa (SST)
**UTC-10** | Hawaii (HST)
**UTC-9** | Anchorage (AKDT)
**UTC-8** | Los Angeles, San Francisco, Vancouver (PST)
**UTC-7** | Denver, Phoenix (MST/MDT), Los Angeles (PDT)
**UTC-6** | Chicago (CST/CDT), Denver (CST/CDT)
**UTC-5** | New York, Toronto (EST/EDT), Chicago (CDT), Mexico City
**UTC-4** | New York (EDT), Toronto (EDT), Venezuela
**UTC-3** | São Paulo, Buenos Aires
**UTC-1** | Azores
**UTC+0** | London, Dublin, Lisbon, Casablanca
**UTC+1** | Paris, Berlin, Rome, Amsterdam, Vienna
**UTC+2** | Cairo, Athens, Helsinki
**UTC+3** | Moscow, East Africa
**UTC+4** | Dubai, Caucasus
**UTC+5** | Pakistan
**UTC+5:30** | India
**UTC+6** | Dhaka
**UTC+7** | Bangkok, Jakarta
**UTC+8** | Singapore, Hong Kong, Manila
**UTC+9** | Tokyo, Seoul, Shanghai
**UTC+10** | Melbourne, Perth
**UTC+11** | Sydney, Brisbane
**UTC+12** | Fiji, New Zealand

---

## 💡 Tips

1. **Find your UTC offset first** - Look up online or check your system
2. **Look for your city** - Scroll dropdown for familiar names
3. **When in doubt, go +30 min** - If timezone times out, refresh and try again
4. **Save after selecting** - Always click "Save Location" button
5. **Check after reboot** - Verify timezone persisted after restart

---

## That's It! 🎉

No more confusing numbers. Just pick your timezone from the list!

Need help? See **TIMEZONE_SELECTOR_GUIDE.md** for detailed information.
