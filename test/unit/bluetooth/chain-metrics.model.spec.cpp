#include <array>
#include <cstdint>
#include <limits>

#include "catch2/catch_test_macros.hpp"

#include "../../../src/peripherals/bluetooth/chain-metrics.model.h"

TEST_CASE("Chain metrics BLE payload encoding", "[ble]")
{
    SECTION("encodes normal values little endian")
    {
        const auto payload = ChainMetricsModel::encode({.totalClosures = 12, .travelPerClosureMm = 1'250, .lastIntervalUs = 2'345'000, .elapsedSinceClosureUs = 3'200'000});
        REQUIRE((payload == std::array<unsigned char, 12>{12, 0, 0, 0, 152, 58, 0, 0, 41, 9, 3, 0}));
    }

    SECTION("saturates each field")
    {
        const auto payload = ChainMetricsModel::encode({.totalClosures = std::numeric_limits<std::uint64_t>::max(), .travelPerClosureMm = std::numeric_limits<std::uint32_t>::max(), .lastIntervalUs = std::numeric_limits<std::uint32_t>::max(), .elapsedSinceClosureUs = std::numeric_limits<std::uint64_t>::max()});
        REQUIRE((payload == std::array<unsigned char, 12>{255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255}));
    }

    SECTION("encodes the no closure case")
    {
        const auto payload = ChainMetricsModel::encode({.totalClosures = 0, .travelPerClosureMm = 1'250, .lastIntervalUs = 0, .elapsedSinceClosureUs = 0});
        REQUIRE((payload == std::array<unsigned char, 12>{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 255}));
    }
}

TEST_CASE("Chain metrics notification decision", "[ble]")
{
    REQUIRE_FALSE(ChainMetricsModel::shouldNotify(4, 4, 500, 0));
    REQUIRE_FALSE(ChainMetricsModel::shouldNotify(5, 4, 249, 0));
    REQUIRE(ChainMetricsModel::shouldNotify(5, 4, 250, 0));
    REQUIRE(ChainMetricsModel::shouldNotify(5, 4, 10, std::numeric_limits<std::uint32_t>::max() - 239));
}
