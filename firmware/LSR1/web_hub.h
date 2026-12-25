#pragma once
// WiFi setup AP + router STA + HTTP telemetry / control for LSR1.
// Included from LSR1.ino after the runtime state globals.

#include <WebServer.h>
#include <Preferences.h>
#include "web_ui_html.h"

static WebServer hubServer(80);
static Preferences hubPrefs;
static bool hubStarted = false;
static volatile bool webWantZero = false;
static volatile bool webWantToggleArmed = false;
static volatile bool webWantApplyTofRate = false;

// Router STA credentials are configured from the Web Hub and stored in NVS.
// They are deliberately NOT compiled into the repository.
static char gStaSsid[33] = "";
static char gStaPass[65] = "";
enum HubStaPhase : uint8_t {
  HUB_STA_UNCONFIGURED = 0,
  HUB_STA_CONNECTING,
  HUB_STA_CONNECTED,
  HUB_STA_FAILED,
  HUB_STA_DISABLED
};
static HubStaPhase gHubStaPhase = HUB_STA_UNCONFIGURED;
static bool gStaEnabled = true;  // router WiFi mode on/off (persisted as "staOn")
static uint32_t gHubStaAttemptMs = 0;
static uint32_t gHubStaRetryAtMs = 0;
static uint8_t gHubStaFailures = 0;

// Non-blocking scan state (Web Hub task only).
static bool gWifiScanRunning = false;
static bool gWifiScanFailed = false;
static uint32_t gWifiScanStartMs = 0;
static String gWifiScanJson = "[]";

static float clampTune(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static void hubSanitize() {
  gStrokeMm = clampTune(gStrokeMm, 5.0f, 300.0f);  // 0.5..30 cm full-span travel
  zeroDist = clampTune(zeroDist, 0.0f, 4000.0f);   // minimum travel = L0 0 reference
  gDistMinMm = clampTune(gDistMinMm, 10.0f, 1000.0f);
  gDistMaxMm = clampTune(gDistMaxMm, gDistMinMm + 5.0f, 4000.0f);
  gClusterMm = clampTune(gClusterMm, 5.0f, 1000.0f);
  gEma = clampTune(gEma, 0.02f, 1.0f);
  gMinZones = gMinZones < 1 ? 1 : (gMinZones > 16 ? 16 : gMinZones);
  gTargetLostMs = static_cast<uint32_t>(constrain(static_cast<long>(gTargetLostMs), 50L, 2000L));
  gAutoZeroStableMs = static_cast<uint32_t>(constrain(static_cast<long>(gAutoZeroStableMs), 200L, 5000L));
  gAutoZeroJitterMm = clampTune(gAutoZeroJitterMm, 2.0f, 200.0f);
  gAutoZeroMinMm = clampTune(gAutoZeroMinMm, gDistMinMm, gDistMaxMm);
  gAutoZeroMaxMm = clampTune(gAutoZeroMaxMm, gAutoZeroMinMm, gDistMaxMm);
  gTofRangingHz = constrain(gTofRangingHz, 1, 60);  // fixed 4x4: 1..60 Hz
  gUdpPort = static_cast<uint16_t>(constrain(static_cast<long>(gUdpPort), 1L, 65535L));
  gUdpHost[sizeof(gUdpHost) - 1] = '\0';
  gStaSsid[sizeof(gStaSsid) - 1] = '\0';
  gStaPass[sizeof(gStaPass) - 1] = '\0';
  IPAddress parsed;
  if (strcasecmp(gUdpHost, "auto") == 0) {
    strlcpy(gUdpHost, "auto", sizeof(gUdpHost));
    gUdpTargetOk = false;  // resolved from WiFi.broadcastIP() after STA connects
  } else if (parsed.fromString(gUdpHost)) {
    gUdpTargetIp = parsed;
    gUdpTargetOk = true;
  } else {
    strlcpy(gUdpHost, WIRELESS_UDP_HOST_DEFAULT, sizeof(gUdpHost));
    if (strcasecmp(gUdpHost, "auto") == 0) {
      gUdpTargetOk = false;
    } else {
      gUdpTargetIp.fromString(gUdpHost);
      gUdpTargetOk = true;
    }
  }
  gBleTxEnabled = gBleTxEnabled ? true : false;
}

static void hubLoadPrefs() {
  if (!hubPrefs.begin("lsr1cfg", true)) return;
  // "stroke" is the full 0..9999 span in mm (new unipolar semantics).
  // The legacy "half" key from the old centered mapping is intentionally ignored.
  gStrokeMm = hubPrefs.getFloat("stroke", gStrokeMm);
  zeroDist = hubPrefs.getFloat("minStroke", zeroDist);
  zeroReady = hubPrefs.getBool("zeroSet", zeroReady);
  gDistMinMm = hubPrefs.getFloat("distMin", gDistMinMm);
  gDistMaxMm = hubPrefs.getFloat("distMax", gDistMaxMm);
  gClusterMm = hubPrefs.getFloat("cluster", gClusterMm);
  gEma = hubPrefs.getFloat("ema", gEma);
  gMinZones = hubPrefs.getInt("minZones", gMinZones);
  gTargetLostMs = hubPrefs.getUInt("lostMs", gTargetLostMs);
  gAutoZeroEnabled = hubPrefs.getBool("azOn", gAutoZeroEnabled);
  gAutoZeroStableMs = hubPrefs.getUInt("azStable", gAutoZeroStableMs);
  gAutoZeroJitterMm = hubPrefs.getFloat("azJitter", gAutoZeroJitterMm);
  gAutoZeroMinMm = hubPrefs.getFloat("azMin", gAutoZeroMinMm);
  gAutoZeroMaxMm = hubPrefs.getFloat("azMax", gAutoZeroMaxMm);
  gWifiUdpEnabled = hubPrefs.getBool("udpOn", gWifiUdpEnabled);
  String savedHost = hubPrefs.getString("udpHost", String(gUdpHost));
  strlcpy(gUdpHost, savedHost.c_str(), sizeof(gUdpHost));
  gUdpPort = static_cast<uint16_t>(hubPrefs.getUInt("udpPort", gUdpPort));
  gBleTxEnabled = hubPrefs.getBool("bleOn", gBleTxEnabled);
  gTofRangingHz = hubPrefs.getInt("tofHz", gTofRangingHz);
  String savedSsid = hubPrefs.getString("wifiSsid", String(gStaSsid));
  strlcpy(gStaSsid, savedSsid.c_str(), sizeof(gStaSsid));
  String savedPass = hubPrefs.getString("wifiPass", String(gStaPass));
  strlcpy(gStaPass, savedPass.c_str(), sizeof(gStaPass));
  gStaEnabled = hubPrefs.getBool("staOn", gStaEnabled);
  hubPrefs.end();
  hubSanitize();
}

static bool hubSavePrefs() {
  if (!hubPrefs.begin("lsr1cfg", false)) return false;
  hubPrefs.putFloat("stroke", gStrokeMm);
  hubPrefs.putFloat("minStroke", zeroDist);
  hubPrefs.putBool("zeroSet", zeroReady);
  hubPrefs.putFloat("distMin", gDistMinMm);
  hubPrefs.putFloat("distMax", gDistMaxMm);
  hubPrefs.putFloat("cluster", gClusterMm);
  hubPrefs.putFloat("ema", gEma);
  hubPrefs.putInt("minZones", gMinZones);
  hubPrefs.putUInt("lostMs", gTargetLostMs);
  hubPrefs.putBool("azOn", gAutoZeroEnabled);
  hubPrefs.putUInt("azStable", gAutoZeroStableMs);
  hubPrefs.putFloat("azJitter", gAutoZeroJitterMm);
  hubPrefs.putFloat("azMin", gAutoZeroMinMm);
  hubPrefs.putFloat("azMax", gAutoZeroMaxMm);
  hubPrefs.putBool("udpOn", gWifiUdpEnabled);
  hubPrefs.putString("udpHost", gUdpHost);
  hubPrefs.putUInt("udpPort", gUdpPort);
  hubPrefs.putBool("bleOn", gBleTxEnabled);
  hubPrefs.putInt("tofHz", gTofRangingHz);
  hubPrefs.putString("wifiSsid", gStaSsid);
  hubPrefs.putString("wifiPass", gStaPass);
  hubPrefs.putBool("staOn", gStaEnabled);
  hubPrefs.end();
  return true;
}

static void hubResetDefaults() {
  gStrokeMm = DEFAULT_STROKE_MM;
  gDistMinMm = DIST_MIN_MM;
  gDistMaxMm = DIST_MAX_MM;
  gClusterMm = DIST_CLUSTER_MM;
  gEma = DIST_EMA;
  gMinZones = DIST_MIN_ZONES;
  gTargetLostMs = TARGET_LOST_MS;
  gAutoZeroEnabled = true;
  gAutoZeroStableMs = AUTO_ZERO_STABLE_MS;
  gAutoZeroJitterMm = AUTO_ZERO_JITTER_MM;
  gAutoZeroMinMm = AUTO_ZERO_MIN_MM;
  gAutoZeroMaxMm = AUTO_ZERO_MAX_MM;
  gWifiUdpEnabled = (WIRELESS_UDP_ENABLED_DEFAULT != 0);
  strlcpy(gUdpHost, WIRELESS_UDP_HOST_DEFAULT, sizeof(gUdpHost));
  gUdpPort = WIRELESS_UDP_PORT_DEFAULT;
  gBleTxEnabled = (BLE_TCODE_ENABLED_DEFAULT != 0);
  gTofRangingHz = TOF_RANGING_HZ;
  webWantApplyTofRate = true;
  hubSanitize();
}

static const char *hubStateName() {
  if (!tofReady) return "TOF_FAIL";
  if (!zeroReady) return "HOLD_STILL";
  if (!armed) return "PAUSED";
  if (!haveTarget) return "OUT_OF_RANGE";
  return "TRACKING";
}

static bool hubFloatArg(const char *key, float &v) {
  if (!hubServer.hasArg(key)) return false;
  const String s = hubServer.arg(key);
  if (s.length() == 0) return false;
  v = s.toFloat();
  return true;
}

// SSIDs and passwords are user supplied. Escape SSIDs before embedding them in
// JSON; passwords never leave the device (not even in /api/status).
static String hubJsonEsc(const char *s) {
  String out;
  if (!s) return out;
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); *p; ++p) {
    const unsigned char c = *p;
    if (c == '"' || c == '\\') {
      out += '\\';
      out += static_cast<char>(c);
    } else if (c == '\n') {
      out += "\\n";
    } else if (c == '\r') {
      out += "\\r";
    } else if (c == '\t') {
      out += "\\t";
    } else if (c < 0x20) {
      char buf[8];
      snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(c));
      out += buf;
    } else {
      out += static_cast<char>(c);
    }
  }
  return out;
}

static const char *hubStaStateName() {
  switch (gHubStaPhase) {
    case HUB_STA_CONNECTING: return "connecting";
    case HUB_STA_CONNECTED:  return "connected";
    case HUB_STA_FAILED:     return "failed";
    case HUB_STA_DISABLED:   return "disabled";
    default:                 return "unconfigured";
  }
}

static void hubSendStatus() {
  char json[2048];
  const unsigned long nowMs = millis();
  const unsigned long age = haveTarget ? (nowMs - lastTargetMs) : 0UL;
  const String staSsidEsc = hubJsonEsc(gStaSsid);
  const String staIp = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : String("");
  const String udpTarget = gUdpTargetOk ? gUdpTargetIp.toString() : String("");
  const int n = snprintf(
      json, sizeof(json),
      "{\"ok\":1,\"uptime\":%lu,\"tof\":%d,\"target\":%d,\"zero\":%d,\"armed\":%d,"
      "\"distance\":%.1f,\"raw\":%.1f,\"zeroDist\":%.1f,\"zones\":%d,\"l0\":%d,"
      "\"state\":\"%s\",\"targetAgeMs\":%lu,\"clients\":%d,"
      "\"tofMeasuredHz\":%.1f,\"tofAppliedHz\":%d,"
      "\"staState\":\"%s\",\"staEnabled\":%d,\"staConfigured\":%d,\"staSsid\":\"%s\",\"staIp\":\"%s\",\"staRssi\":%d,"
      "\"udpBound\":%d,\"udpPackets\":%lu,\"udpErrors\":%lu,\"udpTarget\":\"%s\","
      "\"bleConnected\":%d,\"bleNotifications\":%lu,\"bleAdvertising\":%d,"
      "\"cfg\":{\"strokeCm\":%.2f,\"minStrokeCm\":%.2f,\"detectMinCm\":%.2f,\"detectMaxCm\":%.2f,"
      "\"ema\":%.2f,\"minZones\":%d,\"clusterMm\":%.1f,"
      "\"lostMs\":%lu,\"autoZero\":%d,\"zeroStableMs\":%lu,\"zeroJitterMm\":%.1f,"
      "\"zeroMinCm\":%.2f,\"zeroMaxCm\":%.2f,"
      "\"udpEnabled\":%d,\"udpHost\":\"%s\",\"udpPort\":%u,\"bleEnabled\":%d,"
      "\"tofHz\":%d}}",
      (unsigned long)(nowMs / 1000UL), tofReady ? 1 : 0, haveTarget ? 1 : 0,
      zeroReady ? 1 : 0, armed ? 1 : 0,
      haveTarget ? fd : 0.0f, haveTarget ? gLastRawDistMm : 0.0f,
      zeroReady ? zeroDist : 0.0f, haveTarget ? lastZones : 0, outL0,
      hubStateName(), age, (int)WiFi.softAPgetStationNum(),
      gTofMeasuredHz, gTofAppliedHz,
      hubStaStateName(), gStaEnabled ? 1 : 0, gStaSsid[0] ? 1 : 0, staSsidEsc.c_str(), staIp.c_str(),
      (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0,
      gUdpBound ? 1 : 0, (unsigned long)gUdpPackets, (unsigned long)gUdpErrors,
      udpTarget.c_str(),
      gBleConnected ? 1 : 0, (unsigned long)gBleNotifications,
      gBleAdvertising ? 1 : 0,
      gStrokeMm / 10.0f, zeroDist / 10.0f, gDistMinMm / 10.0f, gDistMaxMm / 10.0f,
      gEma, gMinZones, gClusterMm,
      (unsigned long)gTargetLostMs, gAutoZeroEnabled ? 1 : 0,
      (unsigned long)gAutoZeroStableMs, gAutoZeroJitterMm,
      gAutoZeroMinMm / 10.0f, gAutoZeroMaxMm / 10.0f,
      gWifiUdpEnabled ? 1 : 0, gUdpHost, (unsigned)gUdpPort,
      gBleTxEnabled ? 1 : 0, gTofRangingHz);
  if (n <= 0 || n >= (int)sizeof(json)) {
    hubServer.send(500, "application/json", "{\"ok\":0,\"error\":\"status buffer overflow\"}");
    return;
  }
  hubServer.sendHeader("Cache-Control", "no-store");
  hubServer.send(200, "application/json; charset=utf-8", json);
}

static void hubHandleConfig() {
  float v = 0.0f;
  const int previousTofHz = gTofRangingHz;
  if (hubFloatArg("strokeCm", v)) gStrokeMm = v * 10.0f;
  if (hubFloatArg("minStrokeCm", v)) {
    zeroDist = v * 10.0f;
    zeroReady = true;
  }
  if (hubFloatArg("detectMinCm", v)) gDistMinMm = v * 10.0f;
  if (hubFloatArg("detectMaxCm", v)) gDistMaxMm = v * 10.0f;
  if (hubFloatArg("ema", v)) gEma = v;
  if (hubFloatArg("minZones", v)) gMinZones = (int)lroundf(v);
  if (hubFloatArg("clusterMm", v)) gClusterMm = v;
  if (hubFloatArg("lostMs", v)) gTargetLostMs = (uint32_t)lroundf(v);
  if (hubFloatArg("autoZero", v)) gAutoZeroEnabled = (v != 0.0f);
  if (hubFloatArg("zeroStableMs", v)) gAutoZeroStableMs = (uint32_t)lroundf(v);
  if (hubFloatArg("zeroJitterMm", v)) gAutoZeroJitterMm = v;
  if (hubFloatArg("zeroMinCm", v)) gAutoZeroMinMm = v * 10.0f;
  if (hubFloatArg("zeroMaxCm", v)) gAutoZeroMaxMm = v * 10.0f;
  if (hubFloatArg("udpEnabled", v)) gWifiUdpEnabled = (v != 0.0f);
  if (hubServer.hasArg("udpHost")) {
    String host = hubServer.arg("udpHost");
    host.trim();
    if (host.length() > 0) strlcpy(gUdpHost, host.c_str(), sizeof(gUdpHost));
  }
  if (hubFloatArg("udpPort", v)) gUdpPort = (uint16_t)lroundf(v);
  if (hubFloatArg("bleEnabled", v)) gBleTxEnabled = (v != 0.0f);
  if (hubFloatArg("tofHz", v)) gTofRangingHz = (int)lroundf(v);

  hubSanitize();
  if (gTofRangingHz != previousTofHz) webWantApplyTofRate = true;
  const bool saved = hubSavePrefs();
  hubServer.sendHeader("Cache-Control", "no-store");
  if (saved) {
    hubServer.send(200, "application/json; charset=utf-8", "{\"ok\":1}");
  } else {
    hubServer.send(500, "application/json; charset=utf-8",
                   "{\"ok\":0,\"error\":\"NVS save failed\"}");
  }
}

static void hubHandleAction() {
  const String act = hubServer.arg("do");
  hubServer.sendHeader("Cache-Control", "no-store");
  if (act == "zero") {
    webWantZero = true;
    hubServer.send(200, "application/json; charset=utf-8",
                   "{\"ok\":1,\"msg\":\"已请求归零\"}");
  } else if (act == "toggle") {
    webWantToggleArmed = true;
    hubServer.send(200, "application/json; charset=utf-8",
                   "{\"ok\":1,\"msg\":\"已请求暂停/继续\"}");
  } else if (act == "defaults") {
    hubResetDefaults();
    hubSavePrefs();
    hubServer.send(200, "application/json; charset=utf-8",
                   "{\"ok\":1,\"msg\":\"已恢复默认参数\"}");
  } else {
    hubServer.send(400, "application/json; charset=utf-8",
                   "{\"ok\":0,\"error\":\"unknown action\"}");
  }
}

static void hubHandleRoot() {
  hubServer.sendHeader("Cache-Control", "no-store");
  hubServer.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
}

static void hubHandleNotFound() {
  if (hubServer.uri() == "/favicon.ico") {
    hubServer.send(204, "text/plain", "");
  } else {
    hubServer.send(404, "application/json; charset=utf-8",
                   "{\"ok\":0,\"error\":\"not found\"}");
  }
}

// ---------------------------------------------------------------------
// Router STA connection + non-blocking WiFi scan
// ---------------------------------------------------------------------
static void hubStaStartAttempt() {
  if (!gStaEnabled) {
    gHubStaPhase = HUB_STA_DISABLED;
    return;
  }
  if (gStaSsid[0] == '\0') {
    gHubStaPhase = HUB_STA_UNCONFIGURED;
    return;
  }
  WiFi.disconnect(false, false, 100);
  WiFi.begin(gStaSsid, gStaPass);
  gHubStaAttemptMs = millis();
  gHubStaRetryAtMs = 0;
  gHubStaPhase = HUB_STA_CONNECTING;
  DBG("STA connecting to ssid=%s (2.4 GHz only)\n", gStaSsid);
}

static void hubWifiService() {
  if (!gStaEnabled) {
    if (gHubStaPhase != HUB_STA_DISABLED) {
      WiFi.disconnect(false, false, 100);
    }
    gHubStaPhase = HUB_STA_DISABLED;
    return;
  }
  if (gStaSsid[0] == '\0') {
    gHubStaPhase = HUB_STA_UNCONFIGURED;
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (gHubStaPhase != HUB_STA_CONNECTED) {
      gHubStaPhase = HUB_STA_CONNECTED;
      gHubStaFailures = 0;
      DBG("STA connected: ssid=%s ip=%s rssi=%d\n", gStaSsid,
          WiFi.localIP().toString().c_str(), WiFi.RSSI());
    }
    return;
  }

  if (gHubStaPhase == HUB_STA_CONNECTED) {
    // Router rebooted / signal lost: reconnect immediately, then back off.
    hubStaStartAttempt();
    return;
  }

  if (gHubStaPhase == HUB_STA_UNCONFIGURED) {
    hubStaStartAttempt();
    return;
  }

  if (gHubStaPhase == HUB_STA_CONNECTING) {
    if (millis() - gHubStaAttemptMs >= WIFI_STA_CONNECT_TIMEOUT_MS) {
      gHubStaFailures++;
      WiFi.disconnect(false, false, 100);
      gHubStaPhase = HUB_STA_FAILED;
      gHubStaRetryAtMs = millis() + WIFI_STA_RETRY_MS;
      DBG("STA connect failed (ssid=%s); retry in %d ms\n",
          gStaSsid, (int)WIFI_STA_RETRY_MS);
    }
    return;
  }

  if (gHubStaPhase == HUB_STA_FAILED &&
      static_cast<int32_t>(millis() - gHubStaRetryAtMs) >= 0) {
    hubStaStartAttempt();
  }
}

static void hubWifiScanStart() {
  WiFi.scanDelete();
  gWifiScanJson = "[]";
  gWifiScanFailed = false;
  const int16_t n = WiFi.scanNetworks(true, false, false, 300);
  if (n == WIFI_SCAN_FAILED) {
    gWifiScanRunning = false;
    gWifiScanFailed = true;
  } else {
    gWifiScanRunning = true;
    gWifiScanStartMs = millis();
  }
}

static void hubWifiScanTick() {
  if (!gWifiScanRunning) return;
  const int16_t n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    if (millis() - gWifiScanStartMs > 15000UL) {
      WiFi.scanDelete();
      gWifiScanRunning = false;
      gWifiScanFailed = true;
    }
    return;
  }
  if (n == WIFI_SCAN_FAILED) {
    WiFi.scanDelete();
    gWifiScanRunning = false;
    gWifiScanFailed = true;
    return;
  }

  String arr = "[";
  bool first = true;
  for (int i = 0; i < n; ++i) {
    const String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;  // hidden SSID: type it manually in UI
    if (!first) arr += ',';
    first = false;
    arr += "{\"ssid\":\"";
    arr += hubJsonEsc(ssid.c_str());
    arr += "\",\"rssi\":";
    arr += String(WiFi.RSSI(i));
    arr += ",\"ch\":";
    arr += String(WiFi.channel(i));
    arr += ",\"enc\":";
    arr += String(static_cast<int>(WiFi.encryptionType(i)));
    arr += "}";
  }
  arr += "]";
  gWifiScanJson = arr;
  gWifiScanRunning = false;
  WiFi.scanDelete();
  DBG("WiFi scan complete: %d networks\n", (int)n);
}

static void hubHandleWifiScan() {
  hubServer.sendHeader("Cache-Control", "no-store");
  if (hubServer.hasArg("start") && hubServer.arg("start") == "1" &&
      !gWifiScanRunning) {
    hubWifiScanStart();
  }
  hubWifiScanTick();
  String out = "{\"ok\":1,\"scanning\":";
  out += gWifiScanRunning ? '1' : '0';
  out += ",\"failed\":";
  out += gWifiScanFailed ? '1' : '0';
  if (!gWifiScanRunning && !gWifiScanFailed) {
    out += ",\"networks\":";
    out += gWifiScanJson;
  }
  out += "}";
  hubServer.send(200, "application/json; charset=utf-8", out);
}

static void hubHandleWifiConnect() {
  hubServer.sendHeader("Cache-Control", "no-store");
  String ssid = hubServer.hasArg("ssid") ? hubServer.arg("ssid") : String("");
  ssid.trim();
  const String pass = hubServer.hasArg("password") ? hubServer.arg("password") : String("");
  if (ssid.length() == 0 || ssid.length() > 32 || pass.length() > 64) {
    hubServer.send(400, "application/json; charset=utf-8",
                   "{\"ok\":0,\"error\":\"SSID 1–32 字符，密码最多 64 字符\"}");
    return;
  }
  if (gWifiScanRunning) {
    WiFi.scanDelete();
    gWifiScanRunning = false;
  }
  strlcpy(gStaSsid, ssid.c_str(), sizeof(gStaSsid));
  strlcpy(gStaPass, pass.c_str(), sizeof(gStaPass));
  gStaEnabled = true;
  gHubStaFailures = 0;
  if (!hubSavePrefs()) {
    hubServer.send(500, "application/json; charset=utf-8",
                   "{\"ok\":0,\"error\":\"NVS save failed\"}");
    return;
  }
  // Send the response before leaving the current channel / station network.
  hubServer.send(200, "application/json; charset=utf-8",
                 "{\"ok\":1,\"msg\":\"正在连接路由器 WiFi，稍候查看状态\"}");
  delay(30);
  hubStaStartAttempt();
}

static void hubHandleWifiForget() {
  hubServer.sendHeader("Cache-Control", "no-store");
  if (gWifiScanRunning) {
    WiFi.scanDelete();
    gWifiScanRunning = false;
  }
  gStaSsid[0] = '\0';
  gStaPass[0] = '\0';
  gHubStaFailures = 0;
  gHubStaPhase = gStaEnabled ? HUB_STA_UNCONFIGURED : HUB_STA_DISABLED;
  hubSavePrefs();
  hubServer.send(200, "application/json; charset=utf-8",
                 "{\"ok\":1,\"msg\":\"已忘记路由器 WiFi，仍可连接 LSR1-Hub 配置热点\"}");
  delay(30);
  WiFi.disconnect(false, false, 100);
}

static void hubHandleWifiPower() {
  hubServer.sendHeader("Cache-Control", "no-store");
  bool enable = !gStaEnabled;
  if (hubServer.hasArg("enabled")) {
    const String value = hubServer.arg("enabled");
    enable = (value == "1" || value == "true" || value == "on");
  }
  const bool previous = gStaEnabled;
  const HubStaPhase previousPhase = gHubStaPhase;
  gStaEnabled = enable;
  gHubStaFailures = 0;
  if (!enable) gHubStaPhase = HUB_STA_DISABLED;
  if (!hubSavePrefs()) {
    gStaEnabled = previous;
    gHubStaPhase = previousPhase;
    hubServer.send(500, "application/json; charset=utf-8",
                   "{\"ok\":0,\"error\":\"NVS save failed\"}");
    return;
  }
  if (enable) {
    gHubStaRetryAtMs = 0;
    hubServer.send(200, "application/json; charset=utf-8",
                   gStaSsid[0]
                       ? "{\"ok\":1,\"enabled\":1,\"msg\":\"已开启路由器 WiFi，正在连接\"}"
                       : "{\"ok\":1,\"enabled\":1,\"msg\":\"已开启路由器 WiFi，请选择并连接 WiFi\"}");
    delay(20);
    if (gStaSsid[0]) hubStaStartAttempt(); else gHubStaPhase = HUB_STA_UNCONFIGURED;
  } else {
    hubServer.send(200, "application/json; charset=utf-8",
                   "{\"ok\":1,\"enabled\":0,\"msg\":\"已关闭路由器 WiFi 模式，LSR1-Hub 配置热点仍可用\"}");
    delay(30);
    WiFi.disconnect(false, false, 100);
  }
}

static void webHubBegin() {
  hubLoadPrefs();
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(WIFI_STA_HOSTNAME);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(false);
  // An empty passphrase means open/no-password setup AP.
  const bool apOk = (WEB_HUB_PASS[0] == '\0')
                        ? WiFi.softAP(WEB_HUB_SSID)
                        : WiFi.softAP(WEB_HUB_SSID, WEB_HUB_PASS);
  hubServer.on("/", HTTP_GET, hubHandleRoot);
  hubServer.on("/api/status", HTTP_GET, hubSendStatus);
  hubServer.on("/api/config", HTTP_POST, hubHandleConfig);
  hubServer.on("/api/action", HTTP_POST, hubHandleAction);
  hubServer.on("/api/wifi/scan", HTTP_GET, hubHandleWifiScan);
  hubServer.on("/api/wifi/connect", HTTP_POST, hubHandleWifiConnect);
  hubServer.on("/api/wifi/forget", HTTP_POST, hubHandleWifiForget);
  hubServer.on("/api/wifi/power", HTTP_POST, hubHandleWifiPower);
  hubServer.onNotFound(hubHandleNotFound);
  hubServer.begin();
  hubStarted = true;
  DBG("Web hub AP=%s pass=%s ok=%d ip=%s\n", WEB_HUB_SSID, WEB_HUB_PASS,
      apOk ? 1 : 0, WiFi.softAPIP().toString().c_str());
  if (!gStaEnabled) {
    gHubStaPhase = HUB_STA_DISABLED;
  } else if (gStaSsid[0]) {
    hubStaStartAttempt();
  }
}

static void webHubLoop() {
  if (!hubStarted) return;
  hubServer.handleClient();
  hubWifiService();
  hubWifiScanTick();
}
