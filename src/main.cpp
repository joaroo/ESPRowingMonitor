// IWYU pragma: no_include "peripherals/peripherals.controller.interface.h"
// IWYU pragma: no_include "rower/stroke.controller.interface.h"
// IWYU pragma: no_include "utils/EEPROM/EEPROM.service.interface.h"
// IWYU pragma: no_include "utils/ota-updater/ota-updater.service.interface.h"
// IWYU pragma: no_include "utils/power-manager/power-manager.controller.interface.h"

#include <array>
#include <cstdint>
#include <utility>

#include "esp_ota_ops.h"
#include "soc/gpio_num.h"

#include "Arduino.h"
#include "ArduinoLog.h"

#if defined(UNIT_TEST)
    #include "../test/unit/include/main.globals.h"
#else
    #include "globals.h"

    #include "./test.array.h"
#endif

#include "./utils/configuration.h"
#include "./utils/settings.model.h"
#include "./utils/wifi-log/wifi-log.h"

namespace
{
    unsigned long lastUpdateTime = 0UL;
#if defined(OPENERG_WIFI_LOG)
    WifiLog wifiLog;
#endif
}

void setup()
{
    Serial.begin(std::to_underlying(Configurations::baudRate));

#if ARDUINO_USB_CDC_ON_BOOT != 1
    while (!Serial && !static_cast<bool>(Serial.available()))
    {
    }
#endif

    Log.begin(Configurations::defaultLogLevel, &Serial, true);
    Log.setPrefix(printPrefix);
#if defined(OPENERG_WIFI_LOG)
    wifiLog.begin();
    Log.addHandler(&wifiLog);
#endif

    eepromService.setup();
    Log.setLevel(eepromService.getLogLevel());

    peripheralController.begin();
    powerManagerController.begin();
    if constexpr (Configurations::chainSensorPinNumber != GPIO_NUM_NC)
    {
        chainService.setup();
    }
    strokeController.begin();

    if constexpr (Configurations::batteryPinNumber != GPIO_NUM_NC)
    {
        peripheralController.notifyBattery(powerManagerController.getBatteryLevel());
    }

    const esp_partition_t *partitionNext = esp_ota_get_next_update_partition(nullptr);

    Log.traceln("address: %d; label: %s; size: %d, subtype: %d, type: %d", partitionNext->address, partitionNext->label, partitionNext->size, partitionNext->subtype, partitionNext->type);

    const esp_partition_t *partitionCurrent = esp_ota_get_running_partition();
    Log.traceln("address: %d; label: %s; size: %d, subtype: %d, type: %d", partitionCurrent->address,
                partitionCurrent->label, partitionCurrent->size, partitionCurrent->subtype, partitionCurrent->type);

#if defined(SIMULATE_FILE)
    setupFileSimulation();
#endif
}

void loop()
{
#if defined(OPENERG_WIFI_LOG)
    wifiLog.update();
#endif
    static std::uint64_t lastLoggedChainClosures = 0;
    static unsigned long lastChainLogTime = 0;
#if defined(SIMULATE_ROTATION)
    simulateRotation();
#endif

    if (otaService.isUpdating())
    {
        return;
    }

    strokeController.update();
    peripheralController.update(powerManagerController.getBatteryLevel());
    auto lastActivityTime = strokeController.getLastImpulseTime();
    if constexpr (Configurations::chainSensorPinNumber != GPIO_NUM_NC)
    {
        // chain (handle) movement also counts as activity, so the device stays awake without flywheel impulses
        lastActivityTime = chainService.getLatestActivityTime(static_cast<std::uint32_t>(micros()),
                                                              static_cast<std::uint32_t>(lastActivityTime));
    }
    powerManagerController.update(lastActivityTime, peripheralController.isAnyDeviceConnected());

    if constexpr (Configurations::chainSensorPinNumber != GPIO_NUM_NC)
    {
        const auto closures = chainService.getTotalClosures();
        peripheralController.updateChainMetrics({
            .totalClosures = closures,
            .travelPerClosureMm = RowerProfile::Defaults::chainTravelPerPulseMm,
            .lastIntervalUs = chainService.getLastIntervalUs(),
            .elapsedSinceClosureUs = closures == 0 ? 0 : static_cast<std::uint32_t>(micros() - chainService.getLastClosureTimeUs()),
        });
        const auto now = millis();
        if (closures != lastLoggedChainClosures && now - lastChainLogTime >= 250)
        {
            // ArduinoLog format: %u = unsigned long, %F = double (no %llu / %lu / %.2f)
            Log.traceln("chain closures: %u, raw edges: %u, travel: %F m",
                        static_cast<unsigned long>(closures),
                        static_cast<unsigned long>(chainService.getRawEdges()), chainService.getTravelMetres());
            lastLoggedChainClosures = closures;
            lastChainLogTime = now;
        }
    }

    if (strokeController.getRawImpulseCount() != strokeController.getPreviousRawImpulseCount())
    {
        peripheralController.updateDeltaTime(strokeController.getDeltaTime());
        strokeController.setPreviousRawImpulseCount();
    }

    const auto now = millis();
    if (strokeController.getStrokeCount() != strokeController.getPreviousStrokeCount() || now - lastUpdateTime > Configurations::minBleUpdateInterval)
    {
        peripheralController.updateData(strokeController.getAllData());
        lastUpdateTime = now;
    }

    if (strokeController.getStrokeCount() != strokeController.getPreviousStrokeCount())
    {
        Log.traceln("driveDuration: %D", strokeController.getDriveDuration());
        Log.traceln("recoveryDuration: %D", strokeController.getRecoveryDuration());
        Log.traceln("dragFactor: %d", strokeController.getDragFactor());
        Log.traceln("power: %d", strokeController.getAvgStrokePower());
        Log.traceln("distance: %D", strokeController.getDistance() / 100.0);

        strokeController.setPreviousStrokeCount();
    }

    if constexpr (Configurations::batteryPinNumber != GPIO_NUM_NC)
    {
        if (powerManagerController.getBatteryLevel() != powerManagerController.getPreviousBatteryLevel())
        {
            Log.infoln("batteryLevel: %d", powerManagerController.getBatteryLevel());
            peripheralController.notifyBattery(powerManagerController.getBatteryLevel());
            powerManagerController.setPreviousBatteryLevel();
        }
    }
    // auto stop = micros();
    // if (stop - start > 10)
    // {
    //     Serial.print("Main loop: ");
    //     Serial.println(stop - start);
    // }
}