#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <vl53l8cx.h>

#include "config.h"
#include "distance_tracker.h"

#if ENABLE_STATUS_LED
#include <esp32-hal-rgb-led.h>
#endif

#if ENABLE_DISPLAY
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif

#if TCODE_USE_SERIAL && DEBUG_SERIAL
#error "TCODE_USE_SERIAL=1 and DEBUG_SERIAL=1 would mix TCode and debug text on Serial. Set DEBUG_SERIAL=0, or disable serial TCode and use UDP."
#endif

#if !TCODE_USE_SERIAL && !TCODE_USE_UDP && !DEBUG_SERIAL
#error "No output enabled. Enable TCODE_USE_SERIAL or TCODE_USE_UDP."
#endif

#if !AUTO_ZERO && BUTTON_PIN < 0
#error "No way to capture a zero distance: enable AUTO_ZERO or set BUTTON_PIN >= 0."
#endif

#if DEBUG_SERIAL
#define DBG(...) Serial.printf(__VA_ARGS__)
#define DBGMSG(x) Serial.println(x)
#else
#define DBG(...) ((void)0)
#define DBGMSG(x) ((void)0)
#endif

// ---------------------------------------------------------------------
// Objects
// ---------------------------------------------------------------------
VL53L8CX tof(&Wire, TOF_LPN, -1);
WiFiUDP udp;
IPAddress busIp;

VL53L8CX_ResultsData tofResults;
lsr1::Frame frame;

#if ENABLE_DISPLAY
Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);
#endif

// ---------------------------------------------------------------------
// State
// ---------------------------------------------------------------------
bool tofReady = false;
uint32_t lastTofAttemptMs = 0;
uint32_t lastTofPollMs = 0;
uint8_t tofReadErrors = 0;
int gTofRangingHz = TOF_RANGING_HZ;   // desired 4x4 rate (1..60 Hz), NVS persisted
int gTofAppliedHz = 0;                // rate last successfully started
float gTofMeasuredHz = 0.0f;          // measured frame rate for UI diagnostics
uint32_t tofRateWindowStartMs = 0;
uint32_t tofRateWindowFrames = 0;

bool haveTarget = false;
float fd = 0.0f;  // filtered body distance, mm
uint32_t lastTargetMs = 0;
int lastZones = 0;

bool zeroReady = false;
float zeroDist = DEFAULT_MIN_STROKE_MM;  // minimum-travel distance, mm (L0 = 0 reference)
bool armed = true;

#if AUTO_ZERO
bool autoZeroCandidate = false;
uint32_t autoZeroSinceMs = 0;
float autoZeroRefDist = 0.0f;
#endif

bool wifiReady = false;
bool busIpOk = false;
uint32_t lastWifiAttemptMs = 0;

bool tcodeStarted = false;
uint32_t lastTcodeMs = 0;
int outL0 = 0;

uint32_t lastLedMs = 0;
uint32_t lastUiMs = 0;
uint32_t lastDebugMs = 0;
uint32_t flashUntilMs = 0;
uint8_t flashR = 0;
uint8_t flashG = 0;
uint8_t flashB = 0;

char uiNotice[20] = "";
uint16_t uiNoticeColor = 0xFFFF;
uint32_t uiNoticeUntilMs = 0;

bool buttonRaw = HIGH;
bool buttonStable = HIGH;
uint32_t buttonRawChangeMs = 0;
uint32_t buttonDownMs = 0;
bool buttonLongFired = false;

// ---------------------------------------------------------------------
// Web-tunable runtime parameters (initial values come from config.h;
// values saved from the browser are restored from ESP32 NVS at boot).
// ---------------------------------------------------------------------
float gStrokeMm = DEFAULT_STROKE_MM;
float gDistMinMm = DIST_MIN_MM;
float gDistMaxMm = DIST_MAX_MM;
float gClusterMm = DIST_CLUSTER_MM;
float gEma = DIST_EMA;
int gMinZones = DIST_MIN_ZONES;
uint32_t gTargetLostMs = TARGET_LOST_MS;
bool gAutoZeroEnabled = true;
uint32_t gAutoZeroStableMs = AUTO_ZERO_STABLE_MS;
float gAutoZeroJitterMm = AUTO_ZERO_JITTER_MM;
float gAutoZeroMinMm = AUTO_ZERO_MIN_MM;
float gAutoZeroMaxMm = AUTO_ZERO_MAX_MM;
float gLastRawDistMm = 0.0f;

// Runtime WiFi-UDP / BLE TCode transports (defaults from config.h section 9).
char gUdpHost[40] = WIRELESS_UDP_HOST_DEFAULT;
uint16_t gUdpPort = WIRELESS_UDP_PORT_DEFAULT;
bool gWifiUdpEnabled = (WIRELESS_UDP_ENABLED_DEFAULT != 0);
bool gBleTxEnabled = (BLE_TCODE_ENABLED_DEFAULT != 0);
IPAddress gUdpTargetIp;
bool gUdpTargetOk = false;
bool gUdpBound = false;
uint32_t gUdpPackets = 0;
uint32_t gUdpErrors = 0;
volatile bool gBleReady = false;
volatile bool gBleConnected = false;
volatile bool gBleAdvertising = false;
volatile uint32_t gBleNotifications = 0;

#if WEB_HUB
#include "web_hub.h"
#include "ble_link.h"
#endif

// ---------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------
static constexpr uint16_t kColWhite = 0xFFFF;
static constexpr uint16_t kColCyan = 0x07FF;
static constexpr uint16_t kColGreen = 0x07E0;
static constexpr uint16_t kColRed = 0xF800;
static constexpr uint16_t kColYellow = 0xFFE0;
static constexpr uint16_t kColMagenta = 0xF81F;
static constexpr uint16_t kColBlue = 0x001F;
static constexpr uint16_t kColOrange = 0xFD20;
static constexpr uint16_t kColGray = 0x8410;

static inline int iround(float v) {
  return static_cast<int>(v + (v >= 0.0f ? 0.5f : -0.5f));
}

static int mapUnipolar(float deltaFromZero, float fullSpan) {
  if (fullSpan <= 0.0f) return 0;
  float v = (deltaFromZero / fullSpan) * 9999.0f;
  if (v < 0.0f) v = 0.0f;
  if (v > 9999.0f) v = 9999.0f;
  return iround(v);
}

static void setUiNotice(const char *text, uint16_t color, uint32_t durationMs) {
  strncpy(uiNotice, text, sizeof(uiNotice) - 1);
  uiNotice[sizeof(uiNotice) - 1] = 0;
  uiNoticeColor = color;
  uiNoticeUntilMs = millis() + durationMs;
}

// ---------------------------------------------------------------------
// Status LED
// ---------------------------------------------------------------------
static void flashLed(uint8_t r, uint8_t g, uint8_t b, uint32_t durationMs) {
  flashR = r;
  flashG = g;
  flashB = b;
  flashUntilMs = millis() + durationMs;
}

#if ENABLE_STATUS_LED
static uint8_t ledScale(uint8_t c) {
  return static_cast<uint8_t>((static_cast<uint16_t>(c) * LED_BRIGHTNESS) / 255U);
}

static void updateLed() {
  const uint32_t now = millis();
  if (now - lastLedMs < 25) return;
  lastLedMs = now;

  uint8_t r = 0;
  uint8_t g = 0;
  uint8_t b = 0;

  if (!tofReady) {
    // Sensor missing / no answer: fast red blink.
    if ((now % 500U) < 120U) {
      r = 255;
    }
  } else if (static_cast<int32_t>(flashUntilMs - now) > 0) {
    r = flashR;
    g = flashG;
    b = flashB;
#if TCODE_USE_UDP && !TCODE_USE_SERIAL
  } else if (!wifiReady || !busIpOk) {
    // UDP is the only TCode output and WiFi/IP is not ready: white slow blink.
    if ((now % 1200U) < 600U) {
      r = 255;
      g = 255;
      b = 255;
    }
#endif
  } else if (!zeroReady) {
    // Waiting for a stable body distance: slow blue breathing.
    const float phase = static_cast<float>(now % 2200U) / 2200.0f;
    const float level = 0.25f + 0.75f * (0.5f - 0.5f * cosf(6.2831853f * phase));
    b = static_cast<uint8_t>(255.0f * level);
  } else if (!armed) {
    // Paused: slow magenta blink.
    if ((now % 1100U) < 300U) {
      r = 255;
      b = 255;
    }
  } else if (!haveTarget) {
    // Zeroed, but the body is out of range: amber blink.
    if ((now % 900U) < 220U) {
      r = 255;
      g = 96;
    }
  } else {
    // Zeroed, armed and tracking: green.
    g = 255;
  }

  static uint8_t lastR = 255;
  static uint8_t lastG = 255;
  static uint8_t lastB = 255;
  const uint8_t sr = ledScale(r);
  const uint8_t sg = ledScale(g);
  const uint8_t sb = ledScale(b);
  if (sr != lastR || sg != lastG || sb != lastB) {
    neopixelWrite(STATUS_LED_PIN, sr, sg, sb);
    lastR = sr;
    lastG = sg;
    lastB = sb;
  }
}
#else
static void updateLed() {}
#endif

// ---------------------------------------------------------------------
// 1.54" ST7789 status display
// ---------------------------------------------------------------------
#if ENABLE_DISPLAY
static bool displayZoneOk(int i) {
  if (!tofReady || frame.nb_target_detected[i] == 0) return false;
  const uint8_t s = frame.target_status[i];
  if (s != 5 && s != 6 && s != 9) return false;
  const int d = static_cast<int>(frame.distance_mm[i]);
  return static_cast<float>(d) >= gDistMinMm && static_cast<float>(d) <= gDistMaxMm;
}

static uint16_t distanceColor(float d) {
  float t = (d - gDistMinMm) / (gDistMaxMm - gDistMinMm);
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  const uint8_t r = static_cast<uint8_t>(255.0f * (1.0f - t));
  const uint8_t g = static_cast<uint8_t>(80.0f + 100.0f * t);
  const uint8_t b = static_cast<uint8_t>(255.0f * t);
  return tft.color565(r, g, b);
}

static void drawCentered(const char *text, int16_t y, uint8_t size, uint16_t color) {
  tft.setTextSize(size);
  tft.setTextColor(color, 0x0000);
  int16_t x1 = 0, y1 = 0;
  uint16_t w = 0, h = 0;
  tft.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((240 - static_cast<int>(w)) / 2 - x1, y - y1);
  tft.print(text);
}

static void uiInit() {
  if (TFT_BL >= 0) {
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
  }
  SPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI, TFT_CS);
  tft.init(240, 240, SPI_MODE0);
  tft.setSPISpeed(TFT_SPI_HZ);
  tft.setRotation(TFT_ROTATION);
  tft.setTextWrap(false);
  tft.fillScreen(0x0000);
}

static void uiDraw() {
  const uint32_t now = millis();
  const bool noticeActive =
      uiNotice[0] != 0 && static_cast<int32_t>(uiNoticeUntilMs - now) > 0;

  // Top bar: product name + TCode transport.
  tft.fillRect(0, 0, 240, 24, 0x0000);
  tft.setTextSize(2);
  tft.setTextColor(kColCyan, 0x0000);
  tft.setCursor(4, 4);
  tft.print("LSR1");

  const char *mode;
  uint16_t modeColor;
#if TCODE_USE_UDP && TCODE_USE_SERIAL
  mode = wifiReady ? "USB+UDP" : "USB";
  modeColor = wifiReady ? kColGreen : kColYellow;
#elif TCODE_USE_UDP
  mode = wifiReady ? "UDP OK" : "UDP --";
  modeColor = wifiReady ? kColGreen : kColRed;
#else
  mode = "USB";
  modeColor = kColGreen;
#endif
  tft.setTextSize(1);
  tft.setTextColor(modeColor, 0x0000);
  int16_t mx1 = 0, my1 = 0;
  uint16_t mw = 0, mh = 0;
  tft.getTextBounds(mode, 0, 0, &mx1, &my1, &mw, &mh);
  tft.setCursor(236 - static_cast<int>(mw) - mx1, 7);
  tft.print(mode);

  // State line.
  const char *state;
  uint16_t stateColor;
  if (!tofReady) {
    state = "TOF FAIL";
    stateColor = kColRed;
  } else if (noticeActive) {
    state = uiNotice;
    stateColor = uiNoticeColor;
  } else if (!zeroReady) {
    state = "HOLD STILL";
    stateColor = kColBlue;
  } else if (!armed) {
    state = "PAUSED";
    stateColor = kColMagenta;
  } else if (!haveTarget) {
    state = "BODY LOST";
    stateColor = kColYellow;
  } else {
    state = "TRACKING";
    stateColor = kColGreen;
  }
  tft.fillRect(0, 24, 240, 28, 0x0000);
  drawCentered(state, 29, 2, stateColor);

  // 4x4 depth grid. Zone 0 is the top-right of the scene.
  const int16_t gx = 8;
  const int16_t gy = 56;
  const int16_t cell = 20;
  const int16_t gap = 2;
  tft.fillRect(gx - 2, gy - 2, 4 * cell + 3 * gap + 4, 4 * cell + 3 * gap + 4, 0x0000);
  tft.drawRect(gx - 2, gy - 2, 4 * cell + 3 * gap + 4, 4 * cell + 3 * gap + 4, kColGray);
  for (int i = 0; i < lsr1::kZones; ++i) {
    const int r = i / lsr1::kGrid;
    const int c = i % lsr1::kGrid;
    const int ucol = 3 - c;
    const int16_t x = gx + ucol * (cell + gap);
    const int16_t y = gy + r * (cell + gap);
    uint16_t col = tft.color565(28, 28, 28);
    if (displayZoneOk(i)) col = distanceColor(static_cast<float>(frame.distance_mm[i]));
    tft.fillRect(x, y, cell, cell, col);
  }

  // Body distance and zero.
  tft.fillRect(104, 54, 136, 78, 0x0000);
  tft.setTextSize(1);
  tft.setTextColor(kColGray, 0x0000);
  tft.setCursor(106, 56);
  tft.print("BODY DIST");
  char buf[24];
  if (haveTarget) {
    snprintf(buf, sizeof(buf), "%d", iround(fd));
  } else {
    snprintf(buf, sizeof(buf), "---");
  }
  tft.setTextSize(3);
  tft.setTextColor(kColWhite, 0x0000);
  tft.setCursor(106, 68);
  tft.print(buf);
  tft.setTextSize(1);
  tft.setTextColor(kColGray, 0x0000);
  tft.setCursor(166, 84);
  tft.print("mm");

  if (zeroReady) {
    snprintf(buf, sizeof(buf), "ZERO %d mm", iround(zeroDist));
  } else {
    snprintf(buf, sizeof(buf), "ZERO --");
  }
  tft.setCursor(106, 104);
  tft.print(buf);
  snprintf(buf, sizeof(buf), "zones %d", haveTarget ? lastZones : 0);
  tft.setCursor(106, 116);
  tft.print(buf);

  // L0 value + bar.
  tft.fillRect(0, 146, 240, 46, 0x0000);
  tft.setTextSize(1);
  tft.setTextColor(kColGray, 0x0000);
  tft.setCursor(8, 150);
  tft.print("L0");
  snprintf(buf, sizeof(buf), "%04d", outL0);
  tft.setTextSize(2);
  tft.setTextColor(kColWhite, 0x0000);
  tft.setCursor(28, 147);
  tft.print(buf);
  tft.setTextSize(1);
  tft.setTextColor(kColGray, 0x0000);
  tft.setCursor(194, 150);
  tft.print("R0 OFF");

  const int16_t bx = 8;
  const int16_t by = 170;
  const int16_t bw = 224;
  const int16_t bh = 12;
  tft.fillRect(bx, by, bw, bh, 0x0000);
  tft.drawRect(bx - 1, by - 1, bw + 2, bh + 2, kColGray);
  const bool active = armed && zeroReady && haveTarget;
  const int16_t fillW = static_cast<int16_t>((outL0 * bw) / 9999);
  if (fillW > 0) {
    tft.fillRect(bx, by, fillW, bh, active ? kColCyan : kColGray);
  }
  tft.drawFastVLine(bx + bw / 2, by - 2, bh + 4, kColWhite);

  // Footer.
  tft.fillRect(0, 192, 240, 48, 0x0000);
  tft.setTextSize(1);
  tft.setTextColor(kColGray, 0x0000);
  tft.setCursor(8, 193);
  tft.print("BOOT: short=zero  long=pause");
  tft.setCursor(8, 205);
  tft.print("R0 off (no gyro)  L1/L2: 0.500");
  tft.setCursor(8, 217);
  snprintf(buf, sizeof(buf), "ToF 4x4 %dHz  L0 only", gTofRangingHz);
  tft.print(buf);
  tft.setCursor(8, 229);
#if WEB_HUB
  if (WiFi.status() == WL_CONNECTED) {
    char netInfo[48];
    snprintf(netInfo, sizeof(netInfo), "AP 192.168.4.1 STA %s",
             WiFi.localIP().toString().c_str());
    tft.print(netInfo);
  } else {
    tft.print("Web hub AP 192.168.4.1");
  }
#else
  tft.print("L0 0 = min travel");
#endif
}

// State used to avoid repainting unchanged parts of the screen.
static char uiLastState[20] = "";
static uint16_t uiLastStateColor = 0;
static uint16_t uiLastZoneColor[lsr1::kZones];
static bool uiZoneColorValid[lsr1::kZones] = {};
static char uiLastDistText[8] = "";
static char uiLastL0Text[8] = "";
static int16_t uiLastBarFill = -1;
static bool uiLastBarActive = false;
static bool uiFullDrawDone = false;

// Partial update: only overwrite the digits, cells and bar segments that
// changed. A full-screen clear every 200 ms used to flash the panel and
// block the 30 Hz ToF/TCode loop for tens of milliseconds at a time.
static void uiUpdateDynamic() {
  const uint32_t now = millis();
  const bool noticeActive =
      uiNotice[0] != 0 && static_cast<int32_t>(uiNoticeUntilMs - now) > 0;

  const char *state;
  uint16_t stateColor;
  if (!tofReady) {
    state = "TOF FAIL";
    stateColor = kColRed;
  } else if (noticeActive) {
    state = uiNotice;
    stateColor = uiNoticeColor;
  } else if (!zeroReady) {
    state = "HOLD STILL";
    stateColor = kColBlue;
  } else if (!armed) {
    state = "PAUSED";
    stateColor = kColMagenta;
  } else if (!haveTarget) {
    state = "BODY LOST";
    stateColor = kColYellow;
  } else {
    state = "TRACKING";
    stateColor = kColGreen;
  }
  if (strcmp(state, uiLastState) != 0 || stateColor != uiLastStateColor) {
    tft.fillRect(0, 24, 240, 28, 0x0000);
    drawCentered(state, 29, 2, stateColor);
    strncpy(uiLastState, state, sizeof(uiLastState) - 1);
    uiLastState[sizeof(uiLastState) - 1] = 0;
    uiLastStateColor = stateColor;
  }

  // 4x4 depth grid: repaint only cells whose colour changed.
  const int16_t gx = 8;
  const int16_t gy = 56;
  const int16_t cell = 20;
  const int16_t gap = 2;
  const uint16_t offColor = tft.color565(28, 28, 28);
  for (int i = 0; i < lsr1::kZones; ++i) {
    const int r = i / lsr1::kGrid;
    const int c = i % lsr1::kGrid;
    const int ucol = 3 - c;
    const int16_t x = gx + ucol * (cell + gap);
    const int16_t y = gy + r * (cell + gap);
    const uint16_t col =
        displayZoneOk(i) ? distanceColor(static_cast<float>(frame.distance_mm[i])) : offColor;
    if (!uiZoneColorValid[i] || uiLastZoneColor[i] != col) {
      tft.fillRect(x, y, cell, cell, col);
      uiLastZoneColor[i] = col;
      uiZoneColorValid[i] = true;
    }
  }

  char tmp[24];
  char buf[24];

  // Body distance (three fixed-width characters overwrite the old value).
  if (haveTarget) {
    snprintf(tmp, sizeof(tmp), "%d", iround(fd));
  } else {
    snprintf(tmp, sizeof(tmp), "---");
  }
  snprintf(buf, sizeof(buf), "%3s", tmp);
  if (strcmp(buf, uiLastDistText) != 0) {
    tft.setTextSize(3);
    tft.setTextColor(kColWhite, 0x0000);
    tft.setCursor(106, 68);
    tft.print(buf);
    strncpy(uiLastDistText, buf, sizeof(uiLastDistText) - 1);
    uiLastDistText[sizeof(uiLastDistText) - 1] = 0;
  }

  // ZERO and zones lines: fixed-width padded strings clear old characters
  // in place without clearing the surrounding black rectangle.
  tft.setTextSize(1);
  tft.setTextColor(kColGray, 0x0000);
  if (zeroReady) {
    snprintf(tmp, sizeof(tmp), "ZERO %d mm", iround(zeroDist));
  } else {
    snprintf(tmp, sizeof(tmp), "ZERO --");
  }
  snprintf(buf, sizeof(buf), "%-18s", tmp);
  tft.setCursor(106, 104);
  tft.print(buf);
  snprintf(tmp, sizeof(tmp), "zones %d", haveTarget ? lastZones : 0);
  snprintf(buf, sizeof(buf), "%-18s", tmp);
  tft.setCursor(106, 116);
  tft.print(buf);

  // L0 digits.
  snprintf(buf, sizeof(buf), "%04d", outL0);
  if (strcmp(buf, uiLastL0Text) != 0) {
    tft.setTextSize(2);
    tft.setTextColor(kColWhite, 0x0000);
    tft.setCursor(28, 147);
    tft.print(buf);
    strncpy(uiLastL0Text, buf, sizeof(uiLastL0Text) - 1);
    uiLastL0Text[sizeof(uiLastL0Text) - 1] = 0;
  }

  // L0 bar: clear/repaint its interior only when value or active state
  // changes, then restore the static centre mark.
  const int16_t bx = 8;
  const int16_t by = 170;
  const int16_t bw = 224;
  const int16_t bh = 12;
  const bool active = armed && zeroReady && haveTarget;
  const int16_t fillW = static_cast<int16_t>((outL0 * bw) / 9999);
  if (fillW != uiLastBarFill || active != uiLastBarActive) {
    tft.fillRect(bx, by, bw, bh, 0x0000);
    if (fillW > 0) {
      tft.fillRect(bx, by, fillW, bh, active ? kColCyan : kColGray);
    }
    tft.drawFastVLine(bx + bw / 2, by - 2, bh + 4, kColWhite);
    uiLastBarFill = fillW;
    uiLastBarActive = active;
  }
}

static void updateDisplay() {
  const uint32_t now = millis();
  if (!uiFullDrawDone) {
    uiFullDrawDone = true;
    lastUiMs = now;
    uiDraw();
    return;
  }
  if (now - lastUiMs < TFT_UPDATE_MS) return;
  lastUiMs = now;
  uiUpdateDynamic();
}

// Run the display on core 0 so SPI painting never delays the 30 Hz ToF /
// TCode loop on the Arduino core.
static void displayTask(void *) {
  for (;;) {
    updateDisplay();
#if WEB_HUB
    webHubLoop();
#endif
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}
#else
static void uiInit() {}
static void updateDisplay() {}
#endif

// ---------------------------------------------------------------------
// I2C diagnostics
// ---------------------------------------------------------------------
#if DEBUG_SERIAL
static void i2cScan() {
  DBGMSG("I2C scan (7-bit addresses):");
  for (uint8_t address = 1; address < 127; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      DBG("  0x%02X\n", address);
    }
  }
}
#endif

// ---------------------------------------------------------------------
// VL53L8CX
// ---------------------------------------------------------------------
static bool tofProbe(uint8_t attempts = 1, uint32_t gapMs = 0) {
  for (uint8_t i = 0; i < attempts; ++i) {
    Wire.beginTransmission(0x29);
    if (Wire.endTransmission() == 0) return true;
    if (gapMs) delay(gapMs);
  }
  return false;
}

static bool initTof() {
  // The STM32duino driver's I2C read helper retries a NACK forever. Probe
  // the sensor first so a missing board fails cleanly instead of hanging.
  tof.begin();  // pulses LPn low/high, which resets the sensor (if LPn is wired)
  delay(20);

  if (!tofProbe(10, 10)) {
    DBGMSG("VL53L8CX not found at I2C 0x29");
    return false;
  }

  // With LPn tied high (TOF_LPN == -1), begin() could not reset the sensor.
  // Stop a previous ranging session before re-initialising. Only do this
  // after the probe above, because the driver's read path can block on a
  // missing sensor.
  if (TOF_LPN < 0) {
    tof.stop_ranging();
    delay(5);
  }

  uint8_t st = tof.init();
  if (st != 0) {
    DBG("ToF init failed: %u\n", st);
    return false;
  }

  // 4x4 + 30 Hz: only one distance is needed, so prefer the faster mode.
  st = tof.set_resolution(VL53L8CX_RESOLUTION_4X4);
  if (st != 0) {
    DBG("ToF set_resolution failed: %u\n", st);
    return false;
  }

  st = tof.set_ranging_frequency_hz(static_cast<uint8_t>(gTofRangingHz));
  if (st != 0) {
    DBG("ToF set_frequency failed: %u\n", st);
    return false;
  }

  // Prefer the closest target in each zone, so the body beats the room
  // background.
  st = tof.set_target_order(VL53L8CX_TARGET_ORDER_CLOSEST);
  if (st != 0) {
    DBG("ToF set_target_order failed: %u (continuing)\n", st);
  }

  st = tof.start_ranging();
  if (st != 0) {
    DBG("ToF start_ranging failed: %u\n", st);
    return false;
  }

  tofReadErrors = 0;
  gTofAppliedHz = gTofRangingHz;
  gTofMeasuredHz = 0.0f;
  tofRateWindowStartMs = 0;
  tofRateWindowFrames = 0;
  return true;
}

#if WEB_HUB
static bool applyTofRangingRate() {
  if (!tofReady) return false;
  uint8_t st = tof.stop_ranging();
  if (st == 0) st = tof.set_ranging_frequency_hz(static_cast<uint8_t>(gTofRangingHz));
  if (st == 0) st = tof.start_ranging();
  if (st != 0) {
    DBG("ToF rate change failed: %u (wanted %d Hz)\n", st, gTofRangingHz);
    tofReady = false;
    lastTofAttemptMs = millis();
    return false;
  }
  tofReadErrors = 0;
  lastTofPollMs = 0;
  gTofAppliedHz = gTofRangingHz;
  gTofMeasuredHz = 0.0f;
  tofRateWindowStartMs = 0;
  tofRateWindowFrames = 0;
  DBG("ToF rate applied: %d Hz (4x4)\n", gTofAppliedHz);
  return true;
}
#endif

static bool readTofFrame() {
  if (!tofReady) return false;

  if (!tofProbe()) {
    tofReady = false;
    lastTofAttemptMs = millis();
    DBGMSG("VL53L8CX lost from the I2C bus");
    return false;
  }

  uint8_t ready = 0;
  uint8_t st = tof.check_data_ready(&ready);
  if (st != 0) {
    if (++tofReadErrors >= 5) {
      tofReady = false;
      lastTofAttemptMs = millis();
      DBG("ToF data-ready error %u; reinitialising\n", st);
    }
    return false;
  }
  if (!ready) return false;

  st = tof.get_ranging_data(&tofResults);
  if (st != 0) {
    if (++tofReadErrors >= 5) {
      tofReady = false;
      lastTofAttemptMs = millis();
      DBG("ToF data read error %u; reinitialising\n", st);
    }
    return false;
  }

  tofReadErrors = 0;

  for (int i = 0; i < lsr1::kZones; ++i) {
    frame.distance_mm[i] = tofResults.distance_mm[i];
    frame.target_status[i] = tofResults.target_status[i];
    frame.nb_target_detected[i] = tofResults.nb_target_detected[i];
  }
  return true;
}

// ---------------------------------------------------------------------
// Body-distance tracking
// ---------------------------------------------------------------------
static bool updateTarget() {
  const lsr1::DistanceConfig cfg = {
      static_cast<int>(lroundf(gDistMinMm)),
      static_cast<int>(lroundf(gDistMaxMm)),
      gClusterMm,
      gMinZones,
  };

  const lsr1::DistanceEstimate estimate = lsr1::extractDistance(frame, cfg);
  if (!estimate.valid) return false;

  gLastRawDistMm = estimate.distance_mm;
  if (!haveTarget) {
    fd = estimate.distance_mm;
    haveTarget = true;
  } else {
    fd += gEma * (estimate.distance_mm - fd);
  }

  lastZones = estimate.zones;
  lastTargetMs = millis();
  return true;
}

// ---------------------------------------------------------------------
// Zeroing / pause / TCode output
// ---------------------------------------------------------------------
static bool captureZero(bool persist = true) {
  if (!haveTarget || (millis() - lastTargetMs > gTargetLostMs)) {
    flashLed(255, 0, 0, 300);
    setUiNotice("ZERO FAIL", kColRed, 1000);
    DBGMSG("Zero failed: no target");
    return false;
  }

  zeroDist = fd;
  zeroReady = true;
  armed = true;
  lastTcodeMs = 0;  // force an immediate L0 update

  flashLed(0, 255, 255, 350);
  setUiNotice("ZERO OK", kColCyan, 1200);
  DBG("Zero captured (minimum travel): %d mm\n", iround(zeroDist));
#if WEB_HUB
  // Minimum travel is now a persistent, editable parameter.
  // Auto-zero stays RAM-only on first boot (avoid a flash write right at
  // startup); the Web Hub "立即归零" and the BOOT button persist it.
  if (persist) hubSavePrefs();
#endif
  return true;
}

static void toggleArmed() {
  armed = !armed;
  lastTcodeMs = 0;
  setUiNotice(armed ? "RUNNING" : "PAUSED",
              armed ? kColGreen : kColMagenta, 1000);
  DBG("armed=%d\n", armed ? 1 : 0);
}

static void updateOutputs() {
  if (!armed || !zeroReady) {
    outL0 = 0;
    return;
  }
  // Outside the detection window: hold the last L0 value. Once the target is
  // back inside the window, resume mapping from the stored minimum travel.
  if (!haveTarget) return;

  // Unipolar mapping: minimum travel = 0, minimum + full stroke = 9999.
  // Moving closer than the minimum clamps to 0.
  outL0 = mapUnipolar(fd - zeroDist, gStrokeMm);
}

static void sendTCode() {
  char line[24];
  // VaM runs on Unity's Mono, whose SerialPort.NewLine defaults to
  // Environment.NewLine ("\r\n" on Windows). ReadLine() waits for it.
  const int n = snprintf(line, sizeof(line), "L0%04d\r\n", outL0);
  if (n <= 0 || n >= static_cast<int>(sizeof(line))) return;

#if TCODE_USE_UDP
  if (wifiReady && busIpOk) {
    udp.beginPacket(busIp, BUSDRIVER_PORT);
    udp.write(reinterpret_cast<const uint8_t *>(line), static_cast<size_t>(n));
    udp.endPacket();
  }
#endif

#if TCODE_USE_SERIAL
#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
  // Send the same TCode stream to the CH343 UART (COM port) and, when a
  // host is attached, to the native USB-C CDC port as well.
  Serial0.write(reinterpret_cast<const uint8_t *>(line), static_cast<size_t>(n));
  if (Serial && Serial.availableForWrite() >= n) {
    Serial.write(reinterpret_cast<const uint8_t *>(line), static_cast<size_t>(n));
  }
#else
  Serial.write(reinterpret_cast<const uint8_t *>(line), static_cast<size_t>(n));
#endif
#endif

#if WEB_HUB
  // Runtime WiFi-UDP transport (default off; enabled from Web Hub).
#if !TCODE_USE_UDP
  if (gWifiUdpEnabled && gUdpBound && gUdpTargetOk) {
    if (udp.beginPacket(gUdpTargetIp, gUdpPort)) {
      udp.write(reinterpret_cast<const uint8_t *>(line), static_cast<size_t>(n));
      if (udp.endPacket() == 1) gUdpPackets++;
      else gUdpErrors++;
    } else {
      gUdpErrors++;
    }
  }
#endif
  // Bluetooth LE notifications: same line over the Nordic UART TX characteristic.
  bleLinkSendTCode(line, static_cast<size_t>(n));
#endif
}

// ---------------------------------------------------------------------
// Button: short = zero, long = pause/resume
// ---------------------------------------------------------------------
static void handleButton() {
  if (BUTTON_PIN < 0) return;

  const bool raw = digitalRead(BUTTON_PIN);
  const uint32_t now = millis();

  if (raw != buttonRaw) {
    buttonRaw = raw;
    buttonRawChangeMs = now;
  }

  if (now - buttonRawChangeMs > BUTTON_DEBOUNCE_MS) {
    if (buttonRaw != buttonStable) {
      buttonStable = buttonRaw;
      if (buttonStable == LOW) {
        buttonDownMs = now;
        buttonLongFired = false;
      } else if (!buttonLongFired) {
        captureZero();
      }
    }
  }

  if (buttonStable == LOW && !buttonLongFired && (now - buttonDownMs) >= BUTTON_LONG_MS) {
    buttonLongFired = true;
    toggleArmed();
  }
}

// ---------------------------------------------------------------------
// WiFi / UDP
// ---------------------------------------------------------------------
static void wifiLoop() {
#if TCODE_USE_UDP
  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiReady) {
      wifiReady = true;
      const bool udpOk = udp.begin(UDP_LOCAL_PORT);
      const IPAddress ip = WiFi.localIP();
      DBG("WiFi connected: %d.%d.%d.%d, UDP local port %d, bind=%d\n",
          ip[0], ip[1], ip[2], ip[3], UDP_LOCAL_PORT, udpOk ? 1 : 0);
    }
  } else {
    if (wifiReady) {
      wifiReady = false;
      udp.stop();
      DBGMSG("WiFi lost");
    }

    if (millis() - lastWifiAttemptMs >= WIFI_RETRY_MS) {
      lastWifiAttemptMs = millis();
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
      DBGMSG("WiFi reconnect attempt");
    }
  }
#endif
}

#if WEB_HUB && !TCODE_USE_UDP
// WiFi transport runs over the 2.4 GHz router STA connection. Bind lazily once
// STA is connected; drop the socket on disconnect. "auto" follows the router
// subnet broadcast address. The old compile-time TCODE_USE_UDP path above
// remains mutually exclusive.
static void wifiUdpRuntimeTick() {
  const bool staUp = (WiFi.status() == WL_CONNECTED);
  if (!gWifiUdpEnabled || !staUp) {
    if (gUdpBound) {
      udp.stop();
      gUdpBound = false;
    }
    return;
  }
  if (strcasecmp(gUdpHost, "auto") == 0) {
    gUdpTargetIp = WiFi.broadcastIP();
    gUdpTargetOk = true;
  }
  if (!gUdpTargetOk) return;
  if (gUdpBound) return;
  static uint32_t lastBindAttemptMs = 0;
  const uint32_t now = millis();
  if (lastBindAttemptMs != 0 && now - lastBindAttemptMs < 1000) return;
  lastBindAttemptMs = now;
  gUdpBound = udp.begin(UDP_LOCAL_PORT);
  DBG("WiFi UDP transport: bound=%d target=%s:%u local=%d\n",
      gUdpBound ? 1 : 0, gUdpTargetIp.toString().c_str(),
      (unsigned)gUdpPort, UDP_LOCAL_PORT);
}
#endif

// ---------------------------------------------------------------------
// setup
// ---------------------------------------------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD);
#if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
  Serial0.begin(SERIAL_BAUD);
#endif
  delay(200);

  DBG("\nLSR1 boot (ESP32-S3 + VL53L8CX distance -> L0, no gyro)\n");
  DBG("I2C: SDA=%d SCL=%d @ %d Hz, LPn=%d\n", TOF_SDA, TOF_SCL, TOF_I2C_HZ, TOF_LPN);
  DBG("ToF: 4x4 @ %d Hz; distance window %d..%d mm\n",
      TOF_RANGING_HZ, (int)gDistMinMm, (int)gDistMaxMm);
  DBG("TCode: serial=%d udp=%d debug=%d\n", TCODE_USE_SERIAL, TCODE_USE_UDP, DEBUG_SERIAL);

  if (BUTTON_PIN >= 0) {
    pinMode(BUTTON_PIN, INPUT_PULLUP);
  }

  Wire.begin(TOF_SDA, TOF_SCL);
  Wire.setClock(TOF_I2C_HZ);

#if WEB_HUB
  webHubBegin();
  bleLinkBegin();
#endif

#if ENABLE_DISPLAY
  uiInit();
  lastUiMs = millis();
#endif

#if TCODE_USE_UDP
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  busIpOk = busIp.fromString(BUSDRIVER_IP);
  if (!busIpOk) {
    DBGMSG("Invalid BUSDRIVER_IP in config.h");
  }
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiAttemptMs = millis();
#endif

  tofReady = initTof();
  lastTofAttemptMs = millis();
  lastTofPollMs = 0;

  if (!tofReady) {
    DBGMSG("ToF: FAIL");
#if DEBUG_SERIAL
    i2cScan();
#endif
  } else {
    DBGMSG("ToF: OK");
  }

  lastDebugMs = millis();
  updateDisplay();
#if ENABLE_DISPLAY
  xTaskCreatePinnedToCore(displayTask, "ui_display", 16384, nullptr, 1, nullptr, 0);
#endif
}

// ---------------------------------------------------------------------
// loop
// ---------------------------------------------------------------------
void loop() {
  wifiLoop();
#if WEB_HUB
  bleLinkLoop();
#if !TCODE_USE_UDP
  wifiUdpRuntimeTick();
#endif
#endif
  handleButton();

#if WEB_HUB
  if (webWantZero) {
    webWantZero = false;
    captureZero();
  }
  if (webWantToggleArmed) {
    webWantToggleArmed = false;
    toggleArmed();
  }
  if (webWantApplyTofRate) {
    webWantApplyTofRate = false;
    if (tofReady) applyTofRangingRate();
  }
#endif

  // Retry the sensor after a failure. With a removed sensor, initTof()
  // fails at the probe step and never enters the driver's blocking path.
  if (!tofReady && (millis() - lastTofAttemptMs >= TOF_RETRY_MS)) {
    lastTofAttemptMs = millis();
    tofReady = initTof();
    if (tofReady) {
      DBGMSG("ToF retry: OK");
      lastTofPollMs = 0;
    } else {
      DBGMSG("ToF retry: FAIL");
    }
  }

  bool newFrame = false;
  if (tofReady && (millis() - lastTofPollMs >= TOF_POLL_MS)) {
    lastTofPollMs = millis();
    newFrame = readTofFrame();
  }

  if (newFrame) {
    updateTarget();
    const uint32_t rateNow = millis();
    if (tofRateWindowStartMs == 0) tofRateWindowStartMs = rateNow;
    tofRateWindowFrames++;
    const uint32_t rateElapsed = rateNow - tofRateWindowStartMs;
    if (rateElapsed >= 1000) {
      gTofMeasuredHz = (tofRateWindowFrames * 1000.0f) / rateElapsed;
      tofRateWindowStartMs = rateNow;
      tofRateWindowFrames = 0;
    }
  }

  if (haveTarget && (millis() - lastTargetMs > gTargetLostMs)) {
    haveTarget = false;
    DBGMSG("Target lost");
  }

#if AUTO_ZERO
  // First-time only: capture a stable body distance as the minimum travel
  // (zero point). Once stored, auto-zero never overwrites it automatically.
  if (gAutoZeroEnabled && !zeroReady && armed) {
    const bool inZeroWindow =
        tofReady && haveTarget &&
        fd >= gAutoZeroMinMm &&
        fd <= gAutoZeroMaxMm;

    if (inZeroWindow) {
      if (!autoZeroCandidate) {
        autoZeroCandidate = true;
        autoZeroSinceMs = millis();
        autoZeroRefDist = fd;
      } else if (fabsf(fd - autoZeroRefDist) > gAutoZeroJitterMm) {
        autoZeroSinceMs = millis();
        autoZeroRefDist = fd;
      } else if (millis() - autoZeroSinceMs >= gAutoZeroStableMs) {
        captureZero(false);
        autoZeroCandidate = false;
      }
    } else {
      autoZeroCandidate = false;
    }
  } else {
    autoZeroCandidate = false;
  }
#endif

  // Send once per new ToF frame (30 Hz). If frames stop, refresh at
  // TCODE_KEEPALIVE_MS. After the target is lost the last L0 is held until
  // the target re-enters the detection window.
  if ((tofReady || tcodeStarted) &&
      (newFrame || (millis() - lastTcodeMs >= TCODE_KEEPALIVE_MS))) {
    updateOutputs();
    sendTCode();
    lastTcodeMs = millis();
    tcodeStarted = true;
  }

  updateLed();

#if DEBUG_SERIAL
  if (millis() - lastDebugMs >= 1000) {
    lastDebugMs = millis();
    DBG("tof=%d zero=%d armed=%d tgt=%d d=%d zones=%d L0=%d\n",
        tofReady ? 1 : 0,
        zeroReady ? 1 : 0,
        armed ? 1 : 0,
        haveTarget ? 1 : 0,
        iround(fd), lastZones, outL0);
#if TCODE_USE_UDP
    DBG("wifi=%d ip=%d.%d.%d.%d\n", wifiReady ? 1 : 0,
        WiFi.localIP()[0], WiFi.localIP()[1], WiFi.localIP()[2], WiFi.localIP()[3]);
#endif
  }
#endif

  delay(1);
}
