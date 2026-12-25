#pragma once

// =====================================================================
//  LSR1 -- body-distance -> BusDriver L0 (no gyro rotation)
//  Board: ESP32-S3 N16R8 (YD-ESP32-S3 / ESP32-S3-DevKitC-1 compatible)
//  Sensor: VL53L8CX 8x8 ToF, used in 4x4 mode at 30 Hz
//  Display: 1.54" ST7789 240x240 SPI status LCD
//  Output: TCode v0.3 L0 only (L1/L2/R axes are left at BusDriver default)
//
//  The ToF measures body-to-device distance. This firmware maps that
//  distance to the single TCode L0 axis; R0 / gyro rotation is omitted.
// =====================================================================

// ---------------------------------------------------------------------
// 1. VL53L8CX wiring (I2C mode)
//
// Module silkscreen may be:
//   VIN  GND  SDA/MOSI  SCL/CLK  LPn  NCS  SPI_I2C_N  INT  MISO
//
//   VIN        -> 3V3
//   GND        -> GND
//   SDA/MOSI   -> GPIO4
//   SCL/CLK    -> GPIO5
//   LPn        -> GPIO2  (or 3V3 and set TOF_LPN to -1)
//   NCS        -> leave open if the module has a 47k pull-down, else 47k to GND.
//                 Do NOT tie NCS to 3V3 in I2C mode.
//   SPI_I2C_N  -> GND (selects I2C mode)
//   INT, MISO  -> not connected
//
// Most red VL53L8CX breakout boards already have I2C pull-ups and a level
// shifter. Use 3.3 V for VIN unless the module explicitly accepts 5 V.
// Mount the module on the moving sleeve/prop with the lens facing the body.
// ---------------------------------------------------------------------
#define TOF_SDA       4
#define TOF_SCL       5
#define TOF_LPN       2

#define TOF_I2C_HZ    400000
// 4x4 mode is used so the TCode stream can run at 30 Hz. (8x8 is limited
// to 15 Hz; 4x4 supports up to 60 Hz.) The ToF also supports 1..60 Hz.
#define TOF_RANGING_HZ 30

// ---------------------------------------------------------------------
// 2. Body-distance measurement
//
// Valid zones are filtered to [DIST_MIN_MM, DIST_MAX_MM]. The firmware
// finds the closest connected cluster of valid zones (the body), takes the
// median distance of that cluster, and smooths it with an EMA.
//
// Detection range is limited to 13 cm: only objects closer than DIST_MAX_MM
// count as a target. When the object approaches into this window, the
// firmware waits for it to be stable, captures the zero, and starts
// recording the travel from that position.
// ---------------------------------------------------------------------
#define DIST_MIN_MM     30
#define DIST_MAX_MM     130
#define DIST_CLUSTER_MM 80.0f   // zones within this depth difference join the body cluster
#define DIST_MIN_ZONES  2       // require at least 2 zones; rejects single-zone glitches
#define DIST_EMA        0.35f   // 0..1; lower = smoother but slower

// ---------------------------------------------------------------------
// 3. Distance -> TCode L0
//
// L0 is unipolar: the minimum-travel distance is the zero point (L0=0),
// and (minimum + DEFAULT_STROKE_MM) is L0=9999. Moving farther increases
// L0; moving closer than the minimum clamps to 0.
//
// DEFAULT_STROKE_MM is the full 0..9999 travel span, 75 mm = 7.5 cm.
// The minimum-travel distance is an editable parameter stored in NVS
// (Web Hub: "最小行程距离"). It is also captured by BOOT short press or
// the first auto-zero; changing it moves the zero point.
// ---------------------------------------------------------------------
#define DEFAULT_STROKE_MM     75.0f
#define DEFAULT_MIN_STROKE_MM 40.0f

// If no valid body cluster is seen for this long, the last L0 is held.
#define TARGET_LOST_MS   300

// ---------------------------------------------------------------------
// 4. Zeroing / initialization button
//
// Use the ESP32-S3 board's onboard BOOT button (GPIO0) plus optional
// auto-zero:
//   - Short press BOOT: capture the current distance as minimum travel
//     (zero = L0 0) and save it to NVS.
//   - Long press BOOT (~1.3 s): pause/resume; L0=0 is sent while paused.
//   - AUTO_ZERO=1: only while no minimum travel is set yet; after the
//     device is held still for ~1 s, current distance becomes min travel
//     and is saved. Once set (including across reboot), auto-zero does not
//     overwrite it. Edit "最小行程距离" in Web Hub or capture again with
//     BOOT short press to change the zero point.
//
// Do NOT hold BOOT while applying power or pressing RESET: GPIO0 low at
// boot selects the ROM download mode. After boot it is safe to press.
// Set BUTTON_PIN to 6 for an external button to GND, or -1 to disable.
// ---------------------------------------------------------------------
#define BUTTON_PIN          0
#define BUTTON_DEBOUNCE_MS  30
#define BUTTON_LONG_MS      1300

#define AUTO_ZERO           1
#define AUTO_ZERO_MIN_MM    40
#define AUTO_ZERO_MAX_MM    130
#define AUTO_ZERO_STABLE_MS 1000
#define AUTO_ZERO_JITTER_MM 20.0f

// ---------------------------------------------------------------------
// 5. Status RGB LED
//
// The YD-ESP32-S3 board has a WS2812 RGB LED on GPIO48. It replaces the
// LCD in this no-screen build:
//   blue breathing   = waiting for a stable body distance to zero
//   green solid      = zeroed, armed, tracking
//   amber blink      = zeroed but body out of range / no target
//   magenta blink    = paused (long press BOOT)
//   red fast blink   = VL53L8CX not found / not responding
//   cyan flash       = zero captured
//   white slow blink = UDP-only build, WiFi or BUSDRIVER_IP not ready
//
// Set ENABLE_STATUS_LED to 0 if your board has no WS2812 or uses GPIO48
// for something else.
// ---------------------------------------------------------------------
#define ENABLE_STATUS_LED  1
#define STATUS_LED_PIN     48
#define LED_BRIGHTNESS     40     // 0..255; 40 is already quite visible

// ---------------------------------------------------------------------
// 6. 1.54" ST7789 240x240 status display (SPI)
//
// The screen's SCL/SDA labels are SPI clock/data, NOT I2C. It shares the
// board's FSPI pins and does not conflict with the ToF's I2C pins.
//
//   GND -> GND        VCC -> 3V3
//   SCL -> GPIO12     SDA -> GPIO11
//   RST -> GPIO8      DC  -> GPIO9
//   CS  -> GPIO10     BL  -> GPIO7 (or 3V3)
//
// TFT_MISO is not connected on the 8-pin display header; GPIO13 is only
// passed to SPI.begin() as a dummy MISO and is not wired to the screen.
// Set ENABLE_DISPLAY to 0 if you do not fit the screen.
// ---------------------------------------------------------------------
#define ENABLE_DISPLAY     1
#define TFT_SCK            12
#define TFT_MISO           13   // not connected on the display; dummy for SPI.begin
#define TFT_MOSI           11
#define TFT_CS             10
#define TFT_DC             9
#define TFT_RST            8
#define TFT_BL             7    // -1 if the backlight is tied to 3V3
#define TFT_ROTATION       0    // 0..3; adjust if the screen is upside down
#define TFT_SPI_HZ         20000000
#define TFT_UPDATE_MS      66

// ---------------------------------------------------------------------
// 7. Communication with BusDriver
//
// Default: USB serial TCode. Connect the board's USB-UART ("COM") port to
// the PC. In BusDriver choose Values source = Serial, the COM port, and
// 115200 baud.
//
// NOTE: TCODE_USE_UDP below is the older fixed-station build path. With
// WEB_HUB enabled, use the runtime WiFi UDP / Bluetooth options in section 9
// instead (configured in the browser and stored in NVS).
//
// DEBUG_SERIAL=1 prints logs on the same USB serial port. It cannot be
// combined with TCODE_USE_SERIAL=1; use it with UDP or for diagnostics.
// ---------------------------------------------------------------------
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASS       "YOUR_WIFI_PASSWORD"
#define BUSDRIVER_IP    "192.168.1.100"
#define BUSDRIVER_PORT  8889
#define UDP_LOCAL_PORT  8888
#define WIFI_RETRY_MS   5000

#define TCODE_USE_SERIAL 1
#define TCODE_USE_UDP    0
#define DEBUG_SERIAL     0
#define SERIAL_BAUD      115200

#define TCODE_KEEPALIVE_MS 100
#define TOF_POLL_MS        1
#define TOF_RETRY_MS       1000

// ---------------------------------------------------------------------
// 8. WiFi Web Hub (AP setup fallback + router STA + browser control panel)
//
// LSR1 always keeps a setup AP. Join LSR1-Hub (open, no password by default)
// and open http://192.168.4.1. In the Web Hub "路由器 WiFi" panel, scan and pick a
// 2.4 GHz router network + password. LSR1 then joins that router as a STA
// and also serves the same Web Hub at its new DHCP address (shown in the UI).
// ESP32-S3 is 2.4 GHz only; 5 GHz SSIDs are intentionally not supported.
// Router credentials are stored in NVS by the Web Hub, never compiled here.
// To secure the setup AP, set WEB_HUB_PASS to a WPA2 passphrase (>= 8 chars).
// The USB serial TCode output (COM port -> BusDriver) keeps working.
// Set WEB_HUB to 0 to build a smaller firmware without WiFi.
// ---------------------------------------------------------------------
#define WEB_HUB            1
#define WEB_HUB_SSID       "LSR1-Hub"
#define WEB_HUB_PASS       ""   // empty = open setup AP; set >= 8 chars for WPA2
#define WIFI_STA_CONNECT_TIMEOUT_MS 15000
#define WIFI_STA_RETRY_MS           20000
#define WIFI_STA_HOSTNAME           "LSR1"

// ---------------------------------------------------------------------
// 9. Runtime wireless TCode output (configured in Web Hub)
//
// WiFi UDP: once LSR1 is connected to the 2.4 GHz router as a STA, frames go
//   to the router LAN. The default host "auto" resolves to the station
//   subnet broadcast (WiFi.broadcastIP()) each time STA connects; a phone/PC
//   on the same router can listen on port WIRELESS_UDP_PORT. Set a concrete
//   PC IP in the browser if broadcast is blocked. Router mode is required
//   for WiFi UDP transport; the LSR1-Hub setup AP remains only as fallback.
// Bluetooth LE: ESP32-S3 has BLE (not classic SPP). It advertises as LSR1
//   and sends each TCode line through the Nordic UART Service TX notify
//   characteristic. Use tools/ble_bridge.py on a PC to receive BLE and
//   forward the lines to BusDriver's UDP source.
//
// These macros are only power-on defaults; the Web Hub page writes changes
// to NVS namespace lsr1cfg. The original USB serial TCode output stays on.
// ---------------------------------------------------------------------
#define WIRELESS_UDP_ENABLED_DEFAULT 0
#define WIRELESS_UDP_HOST_DEFAULT "auto"
#define WIRELESS_UDP_PORT_DEFAULT 8889
#define BLE_TCODE_ENABLED_DEFAULT 1
#define BLE_DEVICE_NAME           "LSR1"
