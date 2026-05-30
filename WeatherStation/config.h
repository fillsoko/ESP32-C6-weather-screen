// ─────────────────────────────────────────────────────────────────────────────
//  WeatherStation — User Configuration
//  Edit this file, then flash. Everything else is automatic.
// ─────────────────────────────────────────────────────────────────────────────
#pragma once

// ── WiFi ─────────────────────────────────────────────────────────────────────
#define WIFI_SSID  "your-network-name"
#define WIFI_PASS  "your-password"

// ── Location ─────────────────────────────────────────────────────────────────
// Find coordinates: https://www.latlong.net/
#define LATITUDE   "50.1109"    // e.g. "40.7128"  (positive = North)
#define LONGITUDE  "8.6821"     // e.g. "-74.0060" (positive = East)

// ── Timezone ─────────────────────────────────────────────────────────────────
// POSIX string (for NTP clock sync)
//   → find yours: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
#define TIMEZONE_NTP  "CET-1CEST,M3.5.0,M10.5.0/3"

// IANA name, URL-encoded — slashes become %2F  (for Open-Meteo weather API)
//   → examples: "Europe%2FBerlin"  "America%2FNew_York"  "Asia%2FTokyo"
#define TIMEZONE_OWM  "Europe%2FBerlin"
