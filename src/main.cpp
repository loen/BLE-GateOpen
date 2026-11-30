// ESP32-C3 SuperMini: scans BLE and, when a beacon is seen, "presses" the remote button via PC817
// Build: PlatformIO + pioarduino (see platformio.ini)
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEScan.h>

// All settings live in include/config.h (copy it from include/config.example.h)
#if __has_include("config.h")
#include "config.h"
#else
#error "Missing include/config.h - copy include/config.example.h to include/config.h and fill in your values"
#endif

BLEScan* scan;
volatile bool tagSeen = false;
volatile int  tagRssi = 0;
volatile int  tagId   = 0;   // 1 or 2 - which beacon was detected
unsigned long lastOpen = 0;
unsigned long lastHeartbeat = 0;

class ScanCallback : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) override {
    String addr = String(d.getAddress().toString().c_str());
    int rssi = d.getRSSI();

    if (DEBUG_ALL && rssi > -70) {
      Serial.printf("  seen: %s  RSSI:%d\n", addr.c_str(), rssi);
    }

    if (rssi < RSSI_MIN) return;

    int id = 0;
    if (addr.equalsIgnoreCase(TAG_MAC_1))      id = 1;
    else if (addr.equalsIgnoreCase(TAG_MAC_2)) id = 2;

    if (id != 0) {
      tagId   = id;
      tagRssi = rssi;
      tagSeen = true;
    }
  }
};

void pressPilot() {
  digitalWrite(PIN_PILOT, HIGH);
  delay(PULSE_MS);
  digitalWrite(PIN_PILOT, LOW);
}

void setup() {
  pinMode(PIN_PILOT, OUTPUT);
  digitalWrite(PIN_PILOT, LOW);
  pinMode(PIN_LED, OUTPUT);
  for (int i = 0; i < 3; i++) {  // 3 blinks on startup
    digitalWrite(PIN_LED, LED_ON);
    delay(150);
    digitalWrite(PIN_LED, LED_OFF);
    delay(150);
  }
  digitalWrite(PIN_LED, LED_ON);   // then the LED stays on = device powered
  Serial.begin(115200);
  // USB on the C3 is built in - give the computer a moment to attach Serial Monitor,
  // but don't wait forever (there will be no computer in the car)
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);

  if (TEST_PILOT_ON) {
    digitalWrite(PIN_PILOT, HIGH);
    while (true) {
      Serial.printf("TEST MODE: GPIO %d = HIGH (PC817 LED on)\n", PIN_PILOT);
      delay(3000);
    }
  }

  BLEDevice::init("");
  scan = BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(new ScanCallback(), true); // true = report duplicates
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);

  Serial.println("Starting BLE scan...");
}

void loop() {
  scan->start(1, false);   // scan for 1 second
  scan->clearResults();

  if (millis() - lastHeartbeat >= HEARTBEAT_MS) {
    lastHeartbeat = millis();
    Serial.printf("Alive, scanning... (uptime: %lu s)\n", millis() / 1000);
  }

  if (tagSeen) {
    tagSeen = false;
    Serial.printf("Tag %d seen, RSSI: %d\n", tagId, tagRssi);

    if (lastOpen == 0 || millis() - lastOpen > COOLDOWN_MS) {
      Serial.println(">>> Opening gate");
      pressPilot();
      lastOpen = millis();
    }
  }
}
