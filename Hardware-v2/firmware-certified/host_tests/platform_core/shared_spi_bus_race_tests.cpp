// uses-cert: stamp-file GOLD D9E4-E9E5-32C9-A27F
/// @file
/// Two tasks on the two devices while the supply is cycled.

#include <gtest/gtest.h>

#include <atomic>
#include <thread>

#include "shared_spi_rig.hpp"

namespace {

using platform_test::kFramesPerPowerOn;
using platform_test::kRaceFrames;

/// Moves every frame on one device and counts the failures.
// uses-cert: stamp GOLD 69D6-DC7D-DBD4-393F
void hammer(platform::SharedSpiDevice& device, std::atomic<int>& failures)
{
    for (int frame = 0; frame < kRaceFrames; ++frame) {
        if (!platform_test::SharedSpiRig::send(device)) {
            ++failures;
        }
    }
}

}  // namespace

/// Frames and reopenings of two tasks never overlap.
// uses-cert: stamp GOLD B8C1-2317-74D5-91A1
TEST(SharedSpiBusRace, TwoTasksAcrossPowerOns)
{
    platform_test::SharedSpiRig rig;
    std::atomic<int> failures = 0;
    std::thread radio([&] { hammer(rig.tuner, failures); });
    std::thread dsp([&] { hammer(rig.dsp, failures); });
    for (int cycle = 0; cycle < kRaceFrames / kFramesPerPowerOn; ++cycle) {
        rig.power.powerCycle();
        std::this_thread::yield();
    }
    radio.join();
    dsp.join();
    EXPECT_EQ(failures, 0);
    EXPECT_EQ(rig.api.frames.size(), 2 * kRaceFrames);
    EXPECT_EQ(rig.api.devices.size(), 2);
}
