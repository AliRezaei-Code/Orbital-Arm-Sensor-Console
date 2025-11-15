#include "firmware_core/SignalFilters.h"

#include <cmath>
#include <gtest/gtest.h>

namespace oasc::tests {
using namespace oasc::firmware;

/** @test Confirms low-pass filter converges toward input sample. */
TEST(FilterTests, LowPassConverges) {
    FirstOrderLowPass filter(0.5f);
    filter.reset(0.0f);
    float output = 0.0f;
    for (int i = 0; i < 10; ++i) {
        output = filter.filter(1.0f);
    }
    EXPECT_NEAR(output, 1.0f, 0.05f);
}

/** @test Ensures RMS window reports zero when empty. */
TEST(FilterTests, SlidingWindowEmpty) {
    SlidingWindow window(4);
    EXPECT_FLOAT_EQ(window.rms(), 0.0f);
}

/** @test Validates RMS calculation with known samples. */
TEST(FilterTests, SlidingWindowRms) {
    SlidingWindow window(4);
    window.push(1.0f);
    window.push(1.0f);
    window.push(1.0f);
    window.push(1.0f);
    EXPECT_FLOAT_EQ(window.rms(), 1.0f);
    window.push(0.0f);
    window.push(0.0f);
    EXPECT_NEAR(window.rms(), std::sqrt(0.5f), 1e-5);
}

}  // namespace oasc::tests
