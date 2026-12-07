#include "Arduino.h"

#include "../globals.h"

#include "../utils/configuration.h"
#include "./chain.service.h"

void ChainService::setup()
{
    if constexpr (Configurations::chainSensorPinNumber != GPIO_NUM_NC)
    {
        pinMode(Configurations::chainSensorPinNumber, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(Configurations::chainSensorPinNumber), chainInterrupt, CHANGE);
        initializeLevel(digitalRead(Configurations::chainSensorPinNumber) == LOW, static_cast<std::uint32_t>(micros()));
    }
}

void ChainService::initializeLevel(const bool isLow, const std::uint32_t now)
{
    if (isLow)
    {
        portENTER_CRITICAL(&mux);
        acceptClosure(now);
        portEXIT_CRITICAL(&mux);
    }
}

void ChainService::acceptClosure(const std::uint32_t now)
{
    if (hasAcceptedClosure && now - lastClosureTimeUs < Configurations::chainDebounceTimeUs)
    {
        return;
    }

    if (hasAcceptedClosure)
    {
        lastIntervalUs = now - lastClosureTimeUs;
    }
    lastClosureTimeUs = now;
    hasAcceptedClosure = true;
    ++totalClosures;
}

void ChainService::processEdgeUnlocked(const bool isLow, const std::uint32_t now)
{
    ++rawEdges;
    if (isLow)
    {
        acceptClosure(now);
    }
}

void ChainService::processEdge(const bool isLow, const std::uint32_t now)
{
    portENTER_CRITICAL(&mux);
    processEdgeUnlocked(isLow, now);
    portEXIT_CRITICAL(&mux);
}

void ChainService::processEdgeFromIsr(const bool isLow, const std::uint32_t now)
{
    portENTER_CRITICAL_ISR(&mux);
    processEdgeUnlocked(isLow, now);
    portEXIT_CRITICAL_ISR(&mux);
}

std::uint64_t ChainService::getTotalClosures() const
{
    portENTER_CRITICAL(&mux);
    const auto value = totalClosures;
    portEXIT_CRITICAL(&mux);
    return value;
}

std::uint32_t ChainService::getRawEdges() const
{
    portENTER_CRITICAL(&mux);
    const auto value = rawEdges;
    portEXIT_CRITICAL(&mux);
    return value;
}

std::uint32_t ChainService::getLastClosureTimeUs() const
{
    portENTER_CRITICAL(&mux);
    const auto value = lastClosureTimeUs;
    portEXIT_CRITICAL(&mux);
    return value;
}

std::uint32_t ChainService::getLastIntervalUs() const
{
    portENTER_CRITICAL(&mux);
    const auto value = lastIntervalUs;
    portEXIT_CRITICAL(&mux);
    return value;
}

double ChainService::getTravelMetres() const
{
    return static_cast<double>(getTotalClosures()) * RowerProfile::Defaults::chainTravelPerPulseMm / 1'000.0;
}

std::uint32_t ChainService::getLatestActivityTime(const std::uint32_t now, const std::uint32_t otherActivityTime) const
{
    portENTER_CRITICAL(&mux);
    const auto hasClosure = hasAcceptedClosure;
    const auto closureTime = lastClosureTimeUs;
    portEXIT_CRITICAL(&mux);

    if (!hasClosure || now - closureTime >= now - otherActivityTime)
    {
        return otherActivityTime;
    }

    return closureTime;
}

void ChainService::reset()
{
    portENTER_CRITICAL(&mux);
    totalClosures = 0;
    rawEdges = 0;
    lastClosureTimeUs = 0;
    lastIntervalUs = 0;
    hasAcceptedClosure = false;
    portEXIT_CRITICAL(&mux);
}
