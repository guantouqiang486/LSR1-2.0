#pragma once
// BLE TCode transport for LSR1.
//
// ESP32-S3 supports Bluetooth LE (not classic SPP). This exposes the Nordic
// UART Service (NUS): TX notifications carry the same "L0xxxx\r\n" line as the
// USB serial output; RX is provided for generic BLE UART apps but is unused.
// Pair with tools/ble_bridge.py to feed BusDriver's UDP input on a PC.

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLECharacteristic.h>
#include <BLEAdvertising.h>

static const char *LSR1_BLE_SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *LSR1_BLE_TX_UUID      = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";
static const char *LSR1_BLE_RX_UUID      = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";

static BLEServer *lsr1BleServer = nullptr;
static BLECharacteristic *lsr1BleTxCharacteristic = nullptr;
static BLECharacteristic *lsr1BleRxCharacteristic = nullptr;
static volatile uint32_t lsr1BleAdvNotBeforeMs = 0;

class Lsr1BleServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    (void)server;
    gBleConnected = true;
    gBleAdvertising = false;
  }
  void onDisconnect(BLEServer *server) override {
    (void)server;
    gBleConnected = false;
    gBleAdvertising = false;
    lsr1BleAdvNotBeforeMs = millis() + 250;
  }
};

static void bleLinkBegin() {
  BLEDevice::init(BLE_DEVICE_NAME);
  lsr1BleServer = BLEDevice::createServer();
  lsr1BleServer->setCallbacks(new Lsr1BleServerCallbacks());

  BLEService *service = lsr1BleServer->createService(LSR1_BLE_SERVICE_UUID);
  lsr1BleTxCharacteristic = service->createCharacteristic(
      LSR1_BLE_TX_UUID,
      BLECharacteristic::PROPERTY_NOTIFY | BLECharacteristic::PROPERTY_READ);
  lsr1BleRxCharacteristic = service->createCharacteristic(
      LSR1_BLE_RX_UUID,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(LSR1_BLE_SERVICE_UUID);
  advertising->setScanResponse(true);
  advertising->setMinPreferred(0x06);
  advertising->setMinPreferred(0x12);
  gBleReady = true;
  gBleConnected = false;
  gBleAdvertising = false;
  gBleNotifications = 0;
  if (gBleTxEnabled) {
    gBleAdvertising = advertising->start();
  }
  DBG("BLE UART: name=%s service=%s enabled=%d advertising=%d\n",
      BLE_DEVICE_NAME, LSR1_BLE_SERVICE_UUID, gBleTxEnabled ? 1 : 0,
      gBleAdvertising ? 1 : 0);
}

static void bleLinkLoop() {
  if (!gBleReady) return;
  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  if (!gBleTxEnabled) {
    if (gBleAdvertising) {
      advertising->stop();
      gBleAdvertising = false;
    }
    return;
  }
  if (!gBleConnected && !gBleAdvertising &&
      static_cast<int32_t>(millis() - lsr1BleAdvNotBeforeMs) >= 0) {
    gBleAdvertising = advertising->start();
  }
}

static void bleLinkSendTCode(const char *line, size_t length) {
  if (!gBleReady || !gBleTxEnabled || !gBleConnected ||
      lsr1BleTxCharacteristic == nullptr) {
    return;
  }
  lsr1BleTxCharacteristic->setValue(
      reinterpret_cast<const uint8_t *>(line), length);
  lsr1BleTxCharacteristic->notify();
  gBleNotifications++;
}
