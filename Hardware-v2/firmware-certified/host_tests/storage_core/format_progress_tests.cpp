// uses-cert: stamp-file GOLD D27F-817A-1106-63C5
/// @file
/// Host tests of how far a format has gone, as the value, the published
/// state and the fs task carry it.

#include <gtest/gtest.h>

#include "fs_service_rig.hpp"
#include "storage/format_progress.hpp"
#include "storage/fs_task_constants.hpp"

namespace {

using namespace fs_service_test;
using storage::FormatProgress;

/// The instant the fs task takes the format.
constexpr core::Instant<core::ms> kTaken{core::Delay<core::ms>{1}};

// uses-cert: stamp GOLD 8E0A-693D-8D64-9A11
TEST(FormatProgress, NeverHasMoreDoneThanBlocks)
{
    EXPECT_TRUE(FormatProgress::make(0, 1).has_value());
    EXPECT_TRUE(FormatProgress::make(1, 1).has_value());
    EXPECT_FALSE(FormatProgress::make(2, 1).has_value());
}

// uses-cert: stamp GOLD C6F8-B88A-18CE-415D
TEST(FormatProgress, NeverHasNoBlocks)
{
    EXPECT_EQ(FormatProgress::make(0, 0).error(),
              platform::PlatformError::BadArgument);
}

/// The access tells the published state how far the format is.
// uses-cert: stamp GOLD 2192-8514-1BC1-9D11
TEST(FormatProgress, TheAccessPublishesWhatItIsTold)
{
    storage::FsAccess access;
    const auto progress = FormatProgress::make(1, 2).value();
    access.reached(progress);
    EXPECT_EQ(access.box().read().format.progress, progress);
}

/// While a person's format runs, the state says when the fs task took it
/// and how far it is; once it ends, nothing is left of it.
// uses-cert: stamp GOLD 3DDF-DFD4-527C-2D61
TEST(FormatProgress, IsPublishedOnlyWhileTheFormatRuns)
{
    Rig rig;
    startMissing(rig);
    ASSERT_TRUE(rig.service.requestFormat(kPerson));
    ASSERT_TRUE(rig.service.step());
    const auto progress = FormatProgress::make(1, 2).value();
    storage::FsSnapshot during;
    rig.volume.duringFormat = [&] {
        rig.layers.access.reached(progress);
        during = rig.service.snapshot();
    };
    const auto job = rig.jobs.take(storage::kFsQueueWait);
    ASSERT_TRUE(job.has_value());
    EXPECT_TRUE(rig.service.runFormat(*job, kTaken));
    EXPECT_EQ(during.format.startedAt, kTaken);
    EXPECT_EQ(during.format.progress, progress);
    EXPECT_FALSE(rig.service.snapshot().format.startedAt.has_value());
    EXPECT_FALSE(rig.service.snapshot().format.progress.has_value());
}

}  // namespace
