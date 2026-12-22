// uses-cert: stamp-file GOLD 7146-BB5E-F5D1-54E4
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
// uses-cert: stamp GOLD 13CF-F8A1-9855-C36A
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
// uses-cert: stamp GOLD A687-F475-B180-2AE6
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
