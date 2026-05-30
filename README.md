# ESP32-C6 Weather Screen

A clean, three-screen weather station for the **Waveshare ESP32-C6-LCD-1.47** (320×172 px ST7789 TFT). Pulls real-time weather data from [Open-Meteo](https://open-meteo.com/) — no API key required.

<table>
  <tr>
    <td align="center"><img src="Preview_01.jpg" width="320"/><br/><sub>Clock</sub></td>
    <td align="center"><img src="Preview_02.jpg" width="320"/><br/><sub>Current weather</sub></td>
    <td align="center"><img src="Preview_03.jpg" width="320"/><br/><sub>Today's forecast</sub></td>
  </tr>
</table>

---

## Screens

| # | Screen | What you see |
|---|--------|-------------|
| 0 | **Clock** | Large HH:MM with blinking colon, date below |
| 1 | **Now** | Weather icon + current temperature + "feels like" |
| 2 | **Today** | Hourly temperature curve, precipitation probability bars, hi/lo |

Screens cycle every 10 seconds. Press **BOOT** to skip to the next one.

---

## Hardware

| Part | Notes |
|------|-------|
| [Waveshare ESP32-C6-LCD-1.47](https://www.waveshare.com/esp32-c6-lcd-1.47.htm) | Includes the ST7789 display and NeoPixel LED |
| USB-C cable | For flashing and power |

---

## Arduino Libraries

Install these via **Arduino IDE → Library Manager** (or `arduino-cli lib install`):

| Library | Version tested |
|---------|---------------|
| `Adafruit ST7735 and ST7789 Library` | ≥ 1.10 |
| `Adafruit GFX Library` | ≥ 1.11 |
| `Adafruit NeoPixel` | ≥ 1.12 |
| `ArduinoJson` | ≥ 7.x |

Also add the **ESP32 board package** via Boards Manager:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```
Select board: **ESP32C6 Dev Module**.

---

## Quick Start

### 1. Clone the repo

```bash
git clone https://github.com/fillsoko/ESP32-C6-weather-screen.git
cd ESP32-C6-weather-screen
```

### 2. Configure WiFi and location

Open **`WeatherStation/config.h`** and fill in your details:

```cpp
// WiFi credentials
#define WIFI_SSID  "your-network-name"
#define WIFI_PASS  "your-password"

// Location — find coordinates at https://www.latlong.net/
#define LATITUDE   "50.1109"    // positive = North
#define LONGITUDE  "8.6821"     // positive = East

// Timezone (POSIX string for NTP clock sync)
// Find yours: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
#define TIMEZONE_NTP  "CET-1CEST,M3.5.0,M10.5.0/3"

// Timezone (IANA name, URL-encoded — slashes → %2F)
// Used for Open-Meteo API. Examples: "America%2FNew_York", "Asia%2FTokyo"
#define TIMEZONE_OWM  "Europe%2FBerlin"
```

That's the only file you need to edit. Everything else is automatic.

### 3. Copy the display driver header

Copy `WeatherStation/User_Setup_Waveshare_C6.h` into your Arduino libraries folder:

```
~/Documents/Arduino/libraries/TFT_eSPI/User_Setups/
```

(or wherever your `Adafruit_ST7789` setup lives — the file sets pin assignments for this specific board).

### 4. Flash

Open `WeatherStation/WeatherStation.ino` in Arduino IDE, select the correct port, and click **Upload**.

---

## Changing the Location

1. Find your coordinates at [latlong.net](https://www.latlong.net/)
2. Find your POSIX timezone string in the [timezone database](https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv)
3. Find your IANA timezone name at [timeapi.io/timezone](https://timeapi.io/swagger/index.html) or simply Google it — then URL-encode the `/` as `%2F` (e.g. `America/Chicago` → `America%2FChicago`)
4. Edit the four lines in `WeatherStation/config.h`
5. Re-flash

**Example — Chicago:**
```cpp
#define LATITUDE      "41.8781"
#define LONGITUDE     "-87.6298"
#define TIMEZONE_NTP  "CST6CDT,M3.2.0,M11.1.0"
#define TIMEZONE_OWM  "America%2FChicago"
```

**Example — Tokyo:**
```cpp
#define LATITUDE      "35.6762"
#define LONGITUDE     "139.6503"
#define TIMEZONE_NTP  "JST-9"
#define TIMEZONE_OWM  "Asia%2FTokyo"
```

---

## Weather Icons

Icons are from [Meteocons](https://github.com/basmilius/weather-icons) by Bas Milius (MIT license). They are pre-converted to RGB565 bitmaps and stored in `WeatherStation/weather_icons.h`.

To regenerate the icons (e.g. after changing icon size):

```bash
pip install Pillow
python WeatherStation/gen_icons.py
```

This downloads the latest PNGs from GitHub and writes a fresh `weather_icons.h`.

---

## Project Structure

```
ESP32-C6-weather-screen/
├── WeatherStation/
│   ├── WeatherStation.ino      # Main firmware
│   ├── config.h                # Edit this — WiFi, location, timezone
│   ├── weather_icons.h         # Auto-generated RGB565 icon bitmaps
│   ├── gen_icons.py            # Script to regenerate icons
│   ├── User_Setup_Waveshare_C6.h  # Display driver pin config
│   └── preview.html            # Browser preview of all screens
├── Preview_01.jpg              # Clock screen — real hardware photo
├── Preview_02.jpg              # Current weather screen — real hardware photo
├── Preview_03.jpg              # Today's forecast screen — real hardware photo
├── preview.png                 # Simulated screen layout
└── README.md
```

---

## Credits

- Weather data: [Open-Meteo](https://open-meteo.com/) (free, no API key)
- Weather icons: [Meteocons](https://github.com/basmilius/weather-icons) by Bas Milius (MIT)
- Display library: [Adafruit ST7789](https://github.com/adafruit/Adafruit-ST7735-Library)

---

## License

MIT — do whatever you want, attribution appreciated.
