// Configuration template.
// Copy this file to include/config.h and fill in your own values.
// include/config.h is ignored by git, so your beacon addresses stay private.
#pragma once
#include <Arduino.h>

// ===== BEACONS =====
constexpr const char* TAG_MAC_1 = "AA:BB:CC:DD:EE:01"; // MAC address of beacon 1
constexpr const char* TAG_MAC_2 = "AA:BB:CC:DD:EE:02"; // MAC address of beacon 2
constexpr int RSSI_MIN = -85;                          // weaker signal = ignore (tune based on tests)

// ===== PINS =====
constexpr int PIN_PILOT = 10;   // GPIO 10 -> resistor -> PC817 pin 1 (don't use 2, 8, 9 - strapping pins)
constexpr int PIN_LED   = 8;    // built-in blue LED on the SuperMini
constexpr int LED_ON    = LOW;  // SuperMini LED is active LOW
constexpr int LED_OFF   = HIGH;

// ===== TIMING =====
constexpr unsigned long PULSE_MS     = 350;   // how long to "hold" the remote button
constexpr unsigned long COOLDOWN_MS  = 4000;  // pause after opening, to avoid repeated clicking
constexpr unsigned long HEARTBEAT_MS = 5000;  // how often to print the "alive" message to Serial Monitor

// ===== DEBUG / TEST =====
constexpr bool DEBUG_ALL     = false;  // true = print all nearby devices
constexpr bool TEST_PILOT_ON = false;  // true = PIN_PILOT permanently HIGH (multimeter measurements), BLE disabled
