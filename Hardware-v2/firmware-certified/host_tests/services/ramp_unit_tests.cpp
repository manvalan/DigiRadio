// uses-cert: stamp-file GOLD 5517-3991-F936-BC68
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
// uses-cert: stamp GOLD C4D4-0705-08DB-48F7
class CountingVolume final : public svc::IVolume {
public:
    /// Takes every volume.
    // uses-cert: stamp GOLD 6C0E-416E-FC9B-D079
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
// uses-cert: stamp GOLD A940-1512-A357-6E53
void climb(svc::ResumeRamp& ramp)
{
    for (std::size_t i = 0; i < svc_test::kConcurrentCalls; ++i) {
        ramp.tick(svc_test::kBoot);
    }
}

// uses-cert: stamp GOLD F011-DD29-577C-31CC
TEST(ResumeRamp, DoesNothingBeforeAStart)
{
    CountingVolume volume;
    svc::ResumeRamp ramp(volume);
    climb(ramp);
    EXPECT_EQ(volume.sets, 0);
}

// uses-cert: stamp GOLD 56C3-21BD-10AD-B3CF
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
// uses-cert: stamp GOLD 6C7A-2FF7-D2B1-CBC3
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
// uses-cert: stamp GOLD 309E-C527-7B9F-732F
TEST(ResumeRamp, TheResumeCeilingCannotBeLoud)
{
    EXPECT_FALSE(svc::ResumeCeiling::make(core::Level<core::ddB>{0}));
}

}  // namespace
