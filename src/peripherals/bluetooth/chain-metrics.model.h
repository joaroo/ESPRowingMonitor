#pragma once

#include <array>
#include <cstdint>
#include <limits>

namespace ChainMetricsModel
{
    struct Data
    {
        std::uint64_t totalClosures;
        std::uint32_t travelPerClosureMm;
        std::uint32_t lastIntervalUs;
        std::uint64_t elapsedSinceClosureUs;
    };

    [[nodiscard]] constexpr std::array<unsigned char, 12> encode(const Data &data)
    {
        constexpr auto max32 = std::numeric_limits<std::uint32_t>::max();
        constexpr auto max16 = std::numeric_limits<std::uint16_t>::max();
        const auto closures = data.totalClosures > max32 ? max32 : static_cast<std::uint32_t>(data.totalClosures);
        const auto travel = data.travelPerClosureMm != 0 && data.totalClosures > max32 / data.travelPerClosureMm
                                ? max32
                                : static_cast<std::uint32_t>(data.totalClosures * data.travelPerClosureMm);
        const auto interval = data.totalClosures == 0 ? 0U : (data.lastIntervalUs / 1'000U > max16 ? max16 : data.lastIntervalUs / 1'000U);
        const auto elapsed = data.totalClosures == 0 ? max16 : (data.elapsedSinceClosureUs / 1'000'000U > max16 ? max16 : data.elapsedSinceClosureUs / 1'000'000U);
        return {
            static_cast<unsigned char>(closures), static_cast<unsigned char>(closures >> 8U), static_cast<unsigned char>(closures >> 16U), static_cast<unsigned char>(closures >> 24U),
            static_cast<unsigned char>(travel), static_cast<unsigned char>(travel >> 8U), static_cast<unsigned char>(travel >> 16U), static_cast<unsigned char>(travel >> 24U),
            static_cast<unsigned char>(interval), static_cast<unsigned char>(interval >> 8U), static_cast<unsigned char>(elapsed), static_cast<unsigned char>(elapsed >> 8U),
        };
    }

    [[nodiscard]] constexpr bool shouldNotify(std::uint64_t totalClosures, std::uint64_t previousClosures, std::uint32_t nowMs, std::uint32_t lastNotifyMs)
    {
        return totalClosures != previousClosures && nowMs - lastNotifyMs >= 250U;
    }
}
