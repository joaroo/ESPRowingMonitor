#pragma once

#include <cstdint>

#include "freertos/FreeRTOS.h"

#include "../utils/configuration.h"

class ChainService
{
    mutable portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    std::uint64_t totalClosures = 0;
    std::uint32_t rawEdges = 0;
    std::uint32_t lastClosureTimeUs = 0;
    std::uint32_t lastIntervalUs = 0;
    bool hasAcceptedClosure = false;

    void acceptClosure(std::uint32_t now);
    void processEdgeUnlocked(bool isLow, std::uint32_t now);

public:
    void setup();
    void initializeLevel(bool isLow, std::uint32_t now);
    void processEdge(bool isLow, std::uint32_t now);
    void processEdgeFromIsr(bool isLow, std::uint32_t now);
    [[nodiscard]] std::uint64_t getTotalClosures() const;
    [[nodiscard]] std::uint32_t getRawEdges() const;
    [[nodiscard]] std::uint32_t getLastClosureTimeUs() const;
    [[nodiscard]] std::uint32_t getLastIntervalUs() const;
    [[nodiscard]] double getTravelMetres() const;
    void reset();
};
