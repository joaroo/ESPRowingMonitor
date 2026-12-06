#pragma once

#include "../peripherals/bluetooth/ble.enums.h"
#include "../utils/enums.h"

// Olimex ESP32-DevKit-LiPo Rev.D (ESP32-WROOM-32D, 4 MB flash)
// GPIO26: flywheel impulse sensor; GPIO27: separate passive reed wakeup input
// (closed to GND = LOW, internal pull-up). Battery measurement is disabled:
// the battery divider is disconnected by default and GPIO34 is floating.

// NOLINTBEGIN(cppcoreguidelines-macro-usage, cppcoreguidelines-macro-to-enum)

// General settings
#define BAUD_RATE BaudRates::Baud115200 // same as generic profile and the bring-up sketches
#define BLE_SIGNAL_STRENGTH BleSignalStrength::MaxPower

// LED settings
#define LED_BLINK_FREQUENCY 1'000
#define LED_PIN GPIO_NUM_NC // No user LED is available
#define IS_RGB false

// Hardware settings
#define SENSOR_PIN_NUMBER GPIO_NUM_26
#define SENSOR_ON_SWITCH_PIN_NUMBER GPIO_NUM_NC // No sensor power switch is available
#define WAKEUP_SENSOR_PIN_NUMBER GPIO_NUM_27
#define CHAIN_SENSOR_PIN_NUMBER GPIO_NUM_27

// Device power management settings
#define BATTERY_PIN_NUMBER GPIO_NUM_NC
#define VOLTAGE_DIVIDER_RATIO 2
#define BATTERY_VOLTAGE_MIN 3.3
#define BATTERY_VOLTAGE_MAX 4.00
#define BATTERY_LEVEL_ARRAY_LENGTH 5
#define INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT 10
#define BATTERY_MEASUREMENT_FREQUENCY 10
#define DEEP_SLEEP_TIMEOUT 2

// NOLINTEND(cppcoreguidelines-macro-usage, cppcoreguidelines-macro-to-enum)
