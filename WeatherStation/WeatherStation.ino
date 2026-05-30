/*
 * ESP32-C6 Weather Screen
 * Board:    Waveshare ESP32-C6-LCD-1.47 (landscape 320×172)
 * Weather:  Open-Meteo — no API key needed
 * Libraries: Adafruit ST7789 + GFX, Adafruit NeoPixel, ArduinoJson
 *
 * Screens (10 s each, BOOT button skips forward):
 *   0  Clock
 *   1  Current weather: icon + temperature
 *   2  Today: temperature curve + precipitation
 *
 * Edit config.h to set WiFi credentials and location.
 */

#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "weather_icons.h"

const char* OWM_URL =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=" LATITUDE "&longitude=" LONGITUDE
    "&current=temperature_2m,apparent_temperature,weather_code"
    "&daily=temperature_2m_max,temperature_2m_min"
    "&hourly=temperature_2m,precipitation_probability,precipitation"
    "&timezone=" TIMEZONE_OWM "&forecast_days=1";

// ── Pins ──────────────────────────────────────────────────────────────────────
#define TFT_MOSI  6
#define TFT_SCLK  7
#define TFT_CS   14
#define TFT_DC   15
#define TFT_RST  21
#define TFT_BL   22
#define NEO_PIN   8
#define BTN_NEXT  9

#define W 320
#define H 172

Adafruit_ST7789   tft(&SPI, TFT_CS, TFT_DC, TFT_RST);
Adafruit_NeoPixel neo(1, NEO_PIN, NEO_GRB + NEO_KHZ800);

// ── Colours ───────────────────────────────────────────────────────────────────
#define C_BG      0x0000
#define C_WHITE   0xFFFF
#define C_CYAN    0x07FF
#define C_YELLOW  0xFFE0
#define C_ORANGE  0xFBE0
#define C_GRAY    0x8410
#define C_DKGRAY  0x2104
#define C_GREEN   0x07E0
#define C_BLUE    0x3B9F
#define C_RED     0xF800
#define C_FILL    0x0252   // dark teal for temp-curve area fill
#define C_RAIN    0x025F   // deep blue for precipitation bars

// ── Timing ────────────────────────────────────────────────────────────────────
#define SCREEN_COUNT 3
#define SCREEN_MS    10000
#define WEATHER_MS   600000

// ── State ─────────────────────────────────────────────────────────────────────
int           screen      = 0;
unsigned long screenStart = 0;
unsigned long lastFetch   = 0;
unsigned long lastBtnMs   = 0;
int           lastMin     = -1;
int           lastSec     = -1;
bool          colonOn     = true;
uint8_t       iconFrame   = 0;
unsigned long lastFrameMs = 0;

// ── Data ──────────────────────────────────────────────────────────────────────
struct Current {
    float  temp, feels, temp_min, temp_max;
    int    weather_code;
    String condition;
};

Current cur;
float   hourlyTemp[24];
int     hourlyPrecipProb[24];
float   hourlyPrecip[24];
bool    dataReady = false;

// ── Helpers ───────────────────────────────────────────────────────────────────

String wmoDesc(int c) {
    if (c == 0)  return "Clear sky";
    if (c <= 2)  return "Partly cloudy";
    if (c == 3)  return "Overcast";
    if (c <= 48) return "Foggy";
    if (c <= 55) return "Drizzle";
    if (c <= 65) return "Rain";
    if (c <= 75) return "Snow";
    if (c <= 82) return "Rain showers";
    if (c <= 86) return "Snow showers";
    if (c == 95) return "Thunderstorm";
    return "Storm";
}

uint16_t tempColor(float t) {
    if (t >= 30) return C_ORANGE;
    if (t >= 20) return C_YELLOW;
    if (t >= 10) return C_GREEN;
    return C_BLUE;
}

// ── NeoPixel ─────────────────────────────────────────────────────────────────

void setWeatherLED(int code) {
    uint32_t col;
    if (code == 0)       col = neo.Color(100,75,0);
    else if (code <= 2)  col = neo.Color(70,60,5);
    else if (code == 3)  col = neo.Color(35,35,50);
    else if (code <= 48) col = neo.Color(50,50,50);
    else if (code <= 55) col = neo.Color(8,35,100);
    else if (code <= 65) col = neo.Color(0,15,150);
    else if (code <= 86) col = neo.Color(50,85,150);
    else                 col = neo.Color(65,0,100);
    neo.setPixelColor(0, col);
    neo.show();
}

// ── Text helpers ──────────────────────────────────────────────────────────────

void drawCenter(const String& s, int cx, int y, uint8_t sz, uint16_t fg, uint16_t bg = C_BG) {
    tft.setCursor(cx - (int)s.length() * 6 * sz / 2, y);
    tft.setTextSize(sz);
    tft.setTextColor(fg, bg);
    tft.print(s);
}

// ── Fetch ─────────────────────────────────────────────────────────────────────

bool fetchWeather() {
    HTTPClient http;
    http.begin(OWM_URL);
    if (http.GET() != 200) { http.end(); return false; }
    DynamicJsonDocument doc(12288);
    if (deserializeJson(doc, http.getString())) { http.end(); return false; }
    http.end();

    JsonObject c    = doc["current"];
    JsonObject day  = doc["daily"];
    JsonObject hour = doc["hourly"];

    cur.weather_code = c["weather_code"].as<int>();
    cur.temp         = c["temperature_2m"];
    cur.feels        = c["apparent_temperature"];
    cur.condition    = wmoDesc(cur.weather_code);
    cur.temp_min     = day["temperature_2m_min"][0];
    cur.temp_max     = day["temperature_2m_max"][0];

    for (int h = 0; h < 24; h++) {
        hourlyTemp[h]       = hour["temperature_2m"][h].as<float>();
        hourlyPrecipProb[h] = hour["precipitation_probability"][h].as<int>();
        hourlyPrecip[h]     = hour["precipitation"][h].as<float>();
    }

    setWeatherLED(cur.weather_code);
    return true;
}

// ── Screen drawers ────────────────────────────────────────────────────────────

// 0 – Clock
#define CLK_SZ 10
#define CLK_X  10
#define CLK_Y  44

void drawColonOnly(bool show) {
    tft.setCursor(CLK_X + 2*60, CLK_Y);
    tft.setTextSize(CLK_SZ);
    tft.setTextColor(show ? C_CYAN : C_BG, C_BG);
    tft.print(":");
}

void drawClock() {
    tft.fillScreen(C_BG);
    struct tm ti;
    if (getLocalTime(&ti)) {
        char hh[3], mm[3];
        sprintf(hh, "%02d", ti.tm_hour);
        sprintf(mm, "%02d", ti.tm_min);
        tft.setCursor(CLK_X, CLK_Y);
        tft.setTextSize(CLK_SZ); tft.setTextColor(C_CYAN, C_BG); tft.print(hh);
        drawColonOnly(colonOn);
        tft.setCursor(CLK_X + 3*60, CLK_Y);
        tft.setTextSize(CLK_SZ); tft.setTextColor(C_CYAN, C_BG); tft.print(mm);
        const char* wdays[] = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
        const char* mons[]  = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
        char dbuf[20];
        sprintf(dbuf, "%s %d %s", wdays[ti.tm_wday], ti.tm_mday, mons[ti.tm_mon]);
        drawCenter(String(dbuf), W/2, CLK_Y + 84, 2, C_GRAY);
    } else {
        drawCenter("--:--", W/2, CLK_Y, CLK_SZ, C_GRAY);
    }
}

// 1 – Current weather: icon (left) + temperature (right)
void drawWeatherNow() {
    tft.fillScreen(C_BG);

    // Left half (0–143): weather icon + condition label
    const int ICX = 72;
    int iy = (H - ICON_H) / 2 - 10;
    const IconAnim* anim = wmoIcon(cur.weather_code);
    tft.drawRGBBitmap(ICX - ICON_W/2, iy, anim->frames[0], ICON_W, ICON_H);
    drawCenter(cur.condition, ICX, iy + ICON_H + 4, 1, C_GRAY);

    // Subtle vertical divider
    tft.drawFastVLine(148, 6, H - 20, C_DKGRAY);

    // Right half (148–320, cx=234): temperature large, color-coded
    char buf[8];
    sprintf(buf, "%d\xF7", (int)roundf(cur.temp));
    String tStr = String(buf);
    uint8_t tSz = (tStr.length() >= 4) ? 6 : 7;   // shrink for 3-digit temps
    int tx = 234 - (int)(tStr.length() * 6 * tSz) / 2;
    int ty = (H - tSz * 8) / 2 - 8;
    tft.setCursor(tx, ty);
    tft.setTextSize(tSz);
    tft.setTextColor(tempColor(cur.temp), C_BG);
    tft.print(tStr);

    // Feels like in small gray below the number
    sprintf(buf, "feels %d\xF7", (int)roundf(cur.feels));
    drawCenter(String(buf), 234, ty + tSz * 8 + 6, 2, C_GRAY);

}

// 2 – Today: temperature curve + precipitation bars
void drawForecastToday() {
    tft.fillScreen(C_BG);

    // Chart geometry
    const int CL = 28;    // left edge (after y-labels)
    const int CR = 318;   // right edge
    const int CW = CR - CL;

    const int TT = 14;    // temp area top
    const int TB = 106;   // temp area bottom
    const int TH = TB - TT;

    const int RT = 110;   // rain area top
    const int RB = 144;   // rain area bottom
    const int RH = RB - RT;

    // Temperature range from hourly data + padding
    float hMin = hourlyTemp[0], hMax = hourlyTemp[0];
    for (int h = 1; h < 24; h++) {
        if (hourlyTemp[h] < hMin) hMin = hourlyTemp[h];
        if (hourlyTemp[h] > hMax) hMax = hourlyTemp[h];
    }
    float pad   = max(1.0f, (hMax - hMin) * 0.12f);
    float tMin  = hMin - pad;
    float tMax  = hMax + pad;
    float tRange = tMax - tMin;

    // Rain bars (drawn first, behind temp curve)
    for (int h = 0; h < 24; h++) {
        int x1  = CL + h * CW / 23;
        int x2  = (h < 23) ? (CL + (h+1) * CW / 23 - 1) : CR;
        int barH = hourlyPrecipProb[h] * RH / 100;
        if (barH > 0 && x2 > x1)
            tft.fillRect(x1, RB - barH, x2 - x1, barH, C_RAIN);
    }

    // Divider between temp and rain
    tft.drawFastHLine(CL, RT - 1, CW, C_DKGRAY);

    // Filled area under temperature curve
    for (int h = 0; h < 23; h++) {
        int x1 = CL + h * CW / 23;
        int x2 = CL + (h+1) * CW / 23;
        int y1 = constrain((int)(TT + (tMax - hourlyTemp[h])   * TH / tRange), TT, TB);
        int y2 = constrain((int)(TT + (tMax - hourlyTemp[h+1]) * TH / tRange), TT, TB);
        tft.fillTriangle(x1, y1, x2, y2, x2, TB, C_FILL);
        tft.fillTriangle(x1, y1, x1, TB, x2, TB, C_FILL);
    }

    // Temperature line on top (2px for visibility)
    for (int h = 0; h < 23; h++) {
        int x1 = CL + h * CW / 23;
        int x2 = CL + (h+1) * CW / 23;
        int y1 = constrain((int)(TT + (tMax - hourlyTemp[h])   * TH / tRange), TT, TB);
        int y2 = constrain((int)(TT + (tMax - hourlyTemp[h+1]) * TH / tRange), TT, TB);
        tft.drawLine(x1, y1,   x2, y2,   C_CYAN);
        tft.drawLine(x1, y1+1, x2, y2+1, C_CYAN);
    }

    // Y-axis: min/max temp labels
    char buf[10];
    tft.setTextSize(1); tft.setTextColor(C_GRAY, C_BG);
    sprintf(buf, "%d\xF7", (int)roundf(hMax));
    tft.setCursor(0, TT); tft.print(buf);
    sprintf(buf, "%d\xF7", (int)roundf(hMin));
    tft.setCursor(0, TB - 8); tft.print(buf);

    // X-axis: hour labels at 0, 6, 12, 18
    const int   lhrs[] = {0, 6, 12, 18};
    const char* lstr[] = {"0", "6", "12", "18"};
    tft.setTextColor(C_GRAY, C_BG);
    for (int i = 0; i < 4; i++) {
        int lx = CL + lhrs[i] * CW / 23 - (int)(strlen(lstr[i]) * 6 / 2);
        tft.setCursor(lx, RB + 3);
        tft.print(lstr[i]);
    }

    // Current-hour marker (white vertical line through temp area)
    struct tm ti;
    if (getLocalTime(&ti)) {
        int cx = CL + ti.tm_hour * CW / 23;
        tft.drawFastVLine(cx, TT, TH, C_WHITE);
    }

    // Title: hi / lo for today
    sprintf(buf, "H:%d\xF7  L:%d\xF7", (int)roundf(cur.temp_max), (int)roundf(cur.temp_min));
    drawCenter(String(buf), W/2, 2, 1, C_GRAY);

}

// ── Main draw dispatcher ──────────────────────────────────────────────────────

void drawScreen(int s) {
    switch (s) {
        case 0: drawClock();          break;
        case 1: iconFrame = 0; lastFrameMs = millis(); drawWeatherNow(); break;
        case 2: drawForecastToday();  break;
    }
}

void showSplash(const String& msg, uint16_t col = C_WHITE) {
    tft.fillScreen(C_BG);
    drawCenter("FRANKFURT",       W/2,  34, 4, C_CYAN);
    drawCenter("WEATHER STATION", W/2,  76, 2, C_GRAY);
    tft.drawFastHLine(40, 100, W-80, C_GRAY);
    drawCenter(msg,               W/2, 114, 2, col);
}

// ── Setup ─────────────────────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    pinMode(BTN_NEXT, INPUT_PULLUP);

    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);

    neo.begin();
    neo.setBrightness(40);
    neo.setPixelColor(0, neo.Color(15,15,15));
    neo.show();

    SPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
    tft.init(172, 320);
    tft.setSPISpeed(40000000);
    tft.setRotation(1);
    tft.fillScreen(C_BG);

    showSplash("Connecting to WiFi...");
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    for (int t = 0; WiFi.status() != WL_CONNECTED && t < 20; t++) delay(500);
    if (WiFi.status() != WL_CONNECTED) {
        showSplash("WiFi failed!", C_RED);
        while (true) delay(1000);
    }

    configTzTime(TIMEZONE_NTP, "pool.ntp.org", "time.google.com");

    showSplash("Syncing time...");
    struct tm ti;
    for (int t = 0; !getLocalTime(&ti) && t < 10; t++) delay(1000);

    showSplash("Fetching weather...");
    if (!fetchWeather()) {
        showSplash("Fetch failed!", C_RED);
        while (true) delay(1000);
    }
    dataReady   = true;
    lastFetch   = millis();
    screen      = 0;
    screenStart = millis();
    drawScreen(0);
}

// ── Loop ──────────────────────────────────────────────────────────────────────

void loop() {
    unsigned long now = millis();

    // BOOT button — skip forward
    if (digitalRead(BTN_NEXT) == LOW && now - lastBtnMs > 300) {
        lastBtnMs   = now;
        screen      = (screen + 1) % SCREEN_COUNT;
        screenStart = now;
        drawScreen(screen);
    }

    // Auto-advance every 10 s
    if (now - screenStart >= SCREEN_MS) {
        screen      = (screen + 1) % SCREEN_COUNT;
        screenStart = now;
        drawScreen(screen);
    }

    // Clock: blink colon every second, full redraw every minute
    if (screen == 0) {
        struct tm ti;
        if (getLocalTime(&ti)) {
            if (ti.tm_sec != lastSec) {
                lastSec = ti.tm_sec;
                colonOn = !colonOn;
                if (ti.tm_min != lastMin) {
                    lastMin = ti.tm_min;
                    drawClock();
                } else {
                    drawColonOnly(colonOn);
                }
            }
        }
    }

    // Animate weather icon while on screen 1
    if (screen == 1 && dataReady) {
        const IconAnim* anim = wmoIcon(cur.weather_code);
        if (anim->count > 1 && now - lastFrameMs >= anim->delay_ms) {
            lastFrameMs = now;
            iconFrame   = (iconFrame + 1) % anim->count;
            int ix = 72 - ICON_W/2;
            int iy = (H - ICON_H) / 2 - 10;
            tft.drawRGBBitmap(ix, iy, anim->frames[iconFrame], ICON_W, ICON_H);
        }
    }

    // Weather refresh every 10 min
    if (now - lastFetch >= WEATHER_MS) {
        if (fetchWeather()) drawScreen(screen);
        lastFetch = millis();
    }
}
