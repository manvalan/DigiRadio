// uses-cert: stamp-file GOLD C534-D0CD-664B-9916
/// @file
/// The climb on its own: its ends, its cancel and two tasks on it. Also run
/// under ThreadSanitizer.

#include <gtest/gtest.h>

#include <atomic>
#include <thread>

#include "playback_test_constants.hpp"
#include "svc/playback_constants.hpp"
#include "svc/resume_ramp.hpp"

namespace {

/// Counts the steps and keeps the last.
// uses-cert: stamp GOLD 1EEE-DCEE-293A-8F67
class CountingVolume final : public svc::IVolume {
public:
    /// Takes every volume.
    // uses-cert: stamp GOLD 840A-897F-F690-70F5
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override
    {
        last = volume.value().value();
        ++sets;
        return {};
    }

    std::atomic<int> sets{0};
    std::atomic<int> last{0};
};

/// Ticks often enough for a whole climb.
// uses-cert: stamp GOLD 991C-633E-F04C-D8CD
void climb(svc::ResumeRamp& ramp)
{
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        ramp.tick(svc_test::kBoot);
    }
}

// uses-cert: stamp GOLD 8D1F-A532-1EBC-0AB3
TEST(ResumeRamp, DoesNothingBeforeAStart)
{
    CountingVolume volume;
    svc::ResumeRamp ramp(volume);
    climb(ramp);
    EXPECT_EQ(volume.sets, 0);
}

// uses-cert: stamp GOLD 4FD7-A30D-F84C-B80F
TEST(ResumeRamp, ACancelHoldsUntilItIsArmedAgain)
{
    CountingVolume volume;
    svc::ResumeRamp ramp(volume);
    ramp.cancel();
    ramp.start(svc_test::kLoudestVolume);
    climb(ramp);
    EXPECT_EQ(volume.sets, 0);
    ramp.arm();
    ramp.start(svc_test::kLoudestVolume);
    climb(ramp);
    EXPECT_EQ(volume.last, svc::kResumeCeiling.value().value());
}

/// After a cancel returns, no step follows it.
// uses-cert: stamp GOLD C6FD-A569-1AF2-580E
TEST(ResumeRamp, ACancelFromAnotherTaskIsNotOvertaken)
{
    CountingVolume volume;
    svc::ResumeRamp ramp(volume);
    ramp.start(svc_test::kLoudestVolume);
    std::thread services([&ramp] { climb(ramp); });
    ramp.cancel();
    const int atCancel = volume.sets;
    services.join();
    EXPECT_EQ(volume.sets, atCancel);
}

/// The ceiling is a bounded value: 0 dB is no resume ceiling.
// uses-cert: stamp GOLD D692-7E1F-41B0-E29F
TEST(ResumeRamp, TheResumeCeilingCannotBeLoud)
{
    EXPECT_FALSE(svc::ResumeCeiling::make(core::Level<core::ddB>{0}));
}

}  // namespace
