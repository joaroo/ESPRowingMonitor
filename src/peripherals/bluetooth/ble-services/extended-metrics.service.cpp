#include <algorithm>
#include <iterator>
#include <numeric>
#include <string>
#include <vector>

#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "./extended-metrics.service.h"

#include "../ble.enums.h"
#include "../callbacks/subscription-manager.callbacks.h"
#include "../../../utils/configuration.h"

using std::vector;

NimBLEService *ExtendedMetricBleService::setup(NimBLEServer *const server)
{
    Log.infoln("Setting up Extended Metrics Services");
    auto *const extendedMetricsService = server->createService(std::string{CommonBleFlags::extendedMetricsServiceUuid});

    handleForcesParams.characteristic = extendedMetricsService->createCharacteristic(std::string{CommonBleFlags::handleForcesUuid}, NIMBLE_PROPERTY::NOTIFY);
    handleForcesParams.characteristic->setCallbacks(&handleForcesParams.callbacks);
    deltaTimesParams.characteristic = extendedMetricsService->createCharacteristic(std::string{CommonBleFlags::deltaTimesUuid}, NIMBLE_PROPERTY::NOTIFY);
    deltaTimesParams.characteristic->setCallbacks(&deltaTimesParams.callbacks);

    extendedMetricsParams.characteristic = extendedMetricsService->createCharacteristic(std::string{CommonBleFlags::extendedMetricsUuid}, NIMBLE_PROPERTY::NOTIFY);
    extendedMetricsParams.characteristic->setCallbacks(&extendedMetricsParams.callbacks);

    if constexpr (Configurations::chainSensorPinNumber != GPIO_NUM_NC)
    {
        chainMetricsParams.characteristic = extendedMetricsService->createCharacteristic(std::string{CommonBleFlags::chainMetricsUuid}, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
        chainMetricsParams.characteristic->setCallbacks(&chainMetricsParams.callbacks);
    }

    return extendedMetricsService;
}

const vector<unsigned char> &ExtendedMetricBleService::getHandleForcesClientIds() const
{
    return handleForcesParams.callbacks.getClientIds();
}

const vector<unsigned char> &ExtendedMetricBleService::getDeltaTimesClientIds() const
{
    return deltaTimesParams.callbacks.getClientIds();
}

const vector<unsigned char> &ExtendedMetricBleService::getExtendedMetricsClientIds() const
{
    return extendedMetricsParams.callbacks.getClientIds();
}

const vector<unsigned char> &ExtendedMetricBleService::getChainMetricsClientIds() const
{
    return chainMetricsParams.callbacks.getClientIds();
}

unsigned short ExtendedMetricBleService::calculateMtu(const std::vector<unsigned char> &clientIds) const
{
    auto *const server = NimBLEDevice::getServer();

    return std::accumulate(cbegin(clientIds), cend(clientIds), 512, [&](unsigned short previousMtu, unsigned short clientId)
                           {
                    const auto currentMTU = server->getPeerMTU(clientId);
                    if (currentMTU == 0)
                    {
                        return previousMtu;
                    }

                    return std::min(previousMtu, currentMTU); });
}