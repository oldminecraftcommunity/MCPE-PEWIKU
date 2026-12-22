#include <doctest/doctest.h>

#include "platform/time.h"
#include "util/PerfTimer.h"

TEST_CASE("The timer measures a nested section by its own time") {
    PerfTimer::reset();
    PerfTimer::enabled = true;
    PerfTimer::push("root");
    PerfTimer::push("tick");
    PerfTimer::push("level");
    sleepMs(20);
    PerfTimer::pop();
    PerfTimer::pop();
    sleepMs(60);
    PerfTimer::pop();

    const std::vector<PerfTimer::ResultField> log = PerfTimer::getLog("root.tick");
    PerfTimer::enabled = false;
    PerfTimer::reset();

    REQUIRE(log.size() >= 2);
    CHECK(log[0].name == "root.tick");
    CHECK(log[0].globalPercentage < 99);
    CHECK(log[1].name == "level");
    CHECK(log[1].percentage > 75);
}
