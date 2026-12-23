// uses-cert: stamp-file GOLD F72B-AD3C-56CC-421F
/// @file
/// Host tests of the measures of the filesystem: durations and stack marks.

#include <gtest/gtest.h>

#include "fs_timing_test_constants.hpp"
#include "stepped_clock.hpp"
#include "storage/fs_timing_recorder.hpp"
#include "storage/stack_gauge.hpp"

namespace {

using core::Delay;
using core::ms;

/// A gauge that answers what the test set.
// uses-cert: stamp GOLD B042-F902-048B-CEA7
class SetGauge final : public storage::IStackGauge {
public:
    // uses-cert: stamp GOLD 47B0-4895-3968-DEBA
    [[nodiscard]] core::Size<core::bytes> ownLeastFree() const override
    {
        return left;
    }

    core::Size<core::bytes> left{storage_test::kFsStackFree};
};

/// A work that counts its ticks.
// uses-cert: stamp GOLD D333-C9BA-ADB9-BE07
class CountedWork final : public core::IPeriodic {
public:
    // uses-cert: stamp GOLD 8356-F9B5-C634-8CF6
    void tick(core::Instant<core::ms>) override { ++ticks; }

    int ticks{0};
};

// uses-cert: stamp GOLD 3E62-8FE7-F01F-3E98
struct Rig {
    storage_test::SteppedClock clock;
    storage::FsTimingRecorder recorder{clock};

    /// An erase that lasts the given time.
    // uses-cert: stamp GOLD 3B69-3D66-B2B3-E8A8
    void block(std::uint32_t lasting)
    {
        const auto began = recorder.mark();
        clock.at += lasting;
        recorder.blockErased(began);
    }
};

// uses-cert: stamp GOLD 909A-0673-838C-7104
TEST(FsTimingRecorder, NothingIsMeasuredBeforeAnEvent)
{
    const Rig rig;
    const storage::FsTimings none = rig.recorder.read();
    EXPECT_FALSE(none.format);
    EXPECT_FALSE(none.blockMax);
    EXPECT_FALSE(none.tail);
    EXPECT_FALSE(none.mount);
}

// uses-cert: stamp GOLD 6074-FD72-92D5-E878
TEST(FsTimingRecorder, KeepsTheLongestBlockNotTheLast)
{
    Rig rig;
    rig.block(storage_test::kShortBlockMs);
    rig.block(storage_test::kSlowBlockMs);
    rig.block(storage_test::kLastBlockMs);
    EXPECT_EQ(rig.recorder.read().blockMax,
              Delay<ms>{storage_test::kSlowBlockMs});
}

// uses-cert: stamp GOLD D34B-ECD3-B7BB-DE51
TEST(FsTimingRecorder, AZeroDurationIsMeasured)
{
    Rig rig;
    rig.recorder.mounted(rig.recorder.mark());
    EXPECT_EQ(rig.recorder.read().mount, Delay<ms>{0});
}

// uses-cert: stamp GOLD 94CA-6DC2-5629-3F95
TEST(FsTimingRecorder, MeasuresAcrossTheWrapOfTheClock)
{
    Rig rig;
    rig.clock.at = storage_test::kNearWrapMs;
    const auto began = rig.recorder.mark();
    rig.clock.at += storage_test::kMountMs;
    rig.recorder.formatRan(began);
    EXPECT_EQ(rig.recorder.read().format,
              Delay<ms>{storage_test::kMountMs});
}

// uses-cert: stamp GOLD 1CF4-3D27-0BA2-AA5C
TEST(FsTimingRecorder, TheTailRunsFromTheLastBlockToTheSettling)
{
    Rig rig;
    rig.block(storage_test::kShortBlockMs);
    rig.clock.at += storage_test::kMountMs;
    rig.recorder.settled();
    rig.clock.at += storage_test::kMountMs;
    rig.recorder.settled();
    EXPECT_EQ(rig.recorder.read().tail, Delay<ms>{storage_test::kMountMs});
}

// uses-cert: stamp GOLD BD8F-3BE1-D588-DDD9
TEST(FsTimingRecorder, WithoutAnErasedBlockThereIsNoTail)
{
    Rig rig;
    rig.recorder.settled();
    EXPECT_FALSE(rig.recorder.read().tail);
}

// uses-cert: stamp GOLD 1054-3B98-69C1-969D
TEST(StackMark, IsNotMeasuredUntilTheOwnerSamples)
{
    SetGauge gauge;
    storage::StackMark mark;
    EXPECT_FALSE(mark.read());
    mark.sample(gauge);
    EXPECT_EQ(mark.read(), storage_test::kFsStackFree);
}

// uses-cert: stamp GOLD 8762-1934-64EE-9463
TEST(StackSampledWork, SamplesAfterEveryTickOfTheWork)
{
    SetGauge gauge;
    storage::StackMark mark;
    CountedWork work;
    storage::StackSampledWork sampled{work, mark, gauge};
    sampled.tick(core::Instant<core::ms>{Delay<ms>{0}});
    EXPECT_EQ(work.ticks, 1);
    EXPECT_EQ(mark.read(), storage_test::kFsStackFree);
    gauge.left = storage_test::kServicesStackFree;
    sampled.tick(core::Instant<core::ms>{Delay<ms>{0}});
    EXPECT_EQ(mark.read(), storage_test::kServicesStackFree);
}

}  // namespace
