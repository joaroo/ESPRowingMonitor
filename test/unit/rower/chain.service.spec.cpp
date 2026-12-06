#include <cstdint>
#include <limits>

#include "catch2/catch_test_macros.hpp"

#include "../../../src/rower/chain.service.h"

TEST_CASE("ChainService", "[rower]")
{
    SECTION("debounce lockout counts a closure only after the configured interval")
    {
        ChainService service;

        service.processEdge(true, 1'000);
        service.processEdge(false, 2'000);
        service.processEdge(true, 5'999);
        REQUIRE(service.getTotalClosures() == 1);
        REQUIRE(service.getRawEdges() == 3);

        service.processEdge(false, 6'000);
        service.processEdge(true, 6'000);
        REQUIRE(service.getTotalClosures() == 2);
        REQUIRE(service.getLastIntervalUs() == 5'000);
    }

    SECTION("an initially held closed contact counts once")
    {
        ChainService service;

        service.initializeLevel(true, 10'000);

        REQUIRE(service.getTotalClosures() == 1);
        REQUIRE(service.getRawEdges() == 0);
        REQUIRE(service.getLastClosureTimeUs() == 10'000);
    }

    SECTION("closure timestamps handle micros wrap-around")
    {
        ChainService service;
        constexpr auto beforeWrap = std::numeric_limits<std::uint32_t>::max() - 2'000;

        service.processEdge(true, beforeWrap);
        service.processEdge(false, beforeWrap + 1);
        service.processEdge(true, 3'000);

        REQUIRE(service.getTotalClosures() == 2);
        REQUIRE(service.getLastIntervalUs() == 5'001);
        REQUIRE(service.getLastClosureTimeUs() == 3'000);
    }

    SECTION("travel is derived from closure count and profile calibration")
    {
        ChainService service;
        service.processEdge(true, 10'000);
        service.processEdge(true, 15'000);

        REQUIRE(service.getTravelMetres() == 0.2);
    }

    SECTION("reset clears count, edge and timing state")
    {
        ChainService service;
        service.processEdge(true, 10'000);
        service.processEdge(false, 11'000);
        service.processEdge(true, 15'000);

        service.reset();

        REQUIRE(service.getTotalClosures() == 0);
        REQUIRE(service.getRawEdges() == 0);
        REQUIRE(service.getLastClosureTimeUs() == 0);
        REQUIRE(service.getLastIntervalUs() == 0);
        REQUIRE(service.getTravelMetres() == 0.0);
    }
}
