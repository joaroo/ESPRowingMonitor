#pragma once

#include "../utils/macros.h"

// OpenErgMonitor machine profile: white-label air rower (later SkiErg conversion) on the shared flywheel.
// Based on dynamic.rower-profile.h (runtime settings over BLE). Physics values below are upstream
// placeholders until calibration (F4); only name, model and impulses/rev differ from dynamic.

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)
#define ENABLE_RUNTIME_SETTINGS true

#define DEVICE_NAME ESP ERG Monitor
#define MODEL_NUMBER OpenErg Air
#define ADD_BLE_SERVICE_TO_DEVICE_NAME false

// Machine settings
#define IMPULSES_PER_REVOLUTION 2 // two existing 11 mm flywheel holes (optical sensor, D-003); verify in V1
#define CHAIN_TRAVEL_PER_PULSE_MM 100
#define FLYWHEEL_INERTIA 0.1
#define SPROCKET_RADIUS 1.50
#define CONCEPT_2_MAGIC_NUMBER 2.8

// Sensor signal filter settings
#define ROTATION_DEBOUNCE_TIME_MIN 7
#define ROWING_STOPPED_THRESHOLD_PERIOD 7'000

// Drag factor filter settings
#define GOODNESS_OF_FIT_THRESHOLD 0.97
#define MAX_DRAG_FACTOR_RECOVERY_PERIOD 6'000
#define LOWER_DRAG_FACTOR_THRESHOLD 75
#define UPPER_DRAG_FACTOR_THRESHOLD 250
#define DRAG_COEFFICIENTS_ARRAY_LENGTH 1

// Stroke phase detection filter settings
#define MINIMUM_POWERED_TORQUE 0
#define MINIMUM_DRAG_TORQUE 0
#define STROKE_DETECTION_TYPE STROKE_DETECTION_SLOPE
#define MINIMUM_RECOVERY_SLOPE 0 // Only relevant if STROKE_DETECTION_TYPE is either BOTH or SLOPE
#define MINIMUM_RECOVERY_TIME 800
#define MINIMUM_DRIVE_TIME 400
#define IMPULSE_DATA_ARRAY_LENGTH 3
#define DRIVE_HANDLE_FORCES_MAX_CAPACITY 200
// #define FLOATING_POINT_PRECISION PRECISION_DOUBLE

// NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)