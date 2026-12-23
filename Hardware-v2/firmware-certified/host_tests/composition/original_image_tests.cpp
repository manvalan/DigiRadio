// uses-cert: stamp-file GOLD 76D8-053B-B17C-520C
/// @file
/// Which slot holds the original image and its digest: the job of the long
/// worker, the periodic work that submits it and the late port.

#include <gtest/gtest.h>

#include <thread>
#include <utility>

#include "composition/late_original_image.hpp"
#include "composition/original_image_job.hpp"
#include "composition/original_image_periodic.hpp"
#include "original_image_fakes.hpp"
#include "site_read_fakes.hpp"

namespace {

using boot::SlotContent;
using boot::SlotError;
using boot::SlotOrigin;
using composition_test::digestOfSlot;

const core::Instant<core::ms> kBootTurn{composition_test::kBootDelay};

// uses-cert: stamp GOLD E7B9-FD80-B4FA-8C12
struct Rig {
    composition_test::FakeSlotContents slots;
    composition_test::FakeSlotDigest digest;
    composition::OriginalImageJob job{slots, digest};
    composition_test::FakeJobSlot worker;
    composition::OriginalImagePeriodic work{worker, job};
};

constexpr std::array<SlotOrigin, 2> kNoOriginal{SlotOrigin::Other,
                                                SlotOrigin::Other};
constexpr std::array<SlotOrigin, 2> kSecondOriginal{SlotOrigin::Other,
                                                    SlotOrigin::Original};

}  // namespace

// uses-cert: stamp GOLD D2DD-AE3E-6FF0-8BC1
TEST(OriginalImageJob, NothingIsKnownBeforeItRunsAndNothingIsRead)
{
    Rig rig;

    EXPECT_EQ(rig.job.known().origins, kNoOriginal);
    EXPECT_EQ(rig.job.known().digest, std::nullopt);
    EXPECT_EQ(rig.slots.reads[0], 0)
        << "slot scanned";
    EXPECT_EQ(rig.digest.reads.count, 0U);
}

// uses-cert: stamp GOLD 8184-EEC9-3CED-48EF
TEST(OriginalImageJob, FindsTheOriginalAndItsDigestOnce)
{
    Rig rig;

    rig.job.run();
    rig.job.run();

    EXPECT_EQ(rig.job.known().origins, kSecondOriginal);
    EXPECT_EQ(rig.job.known().digest, digestOfSlot(1));
    EXPECT_EQ(rig.slots.reads[0], 1);
    EXPECT_EQ(rig.slots.reads[1], 1);
    EXPECT_EQ(rig.digest.reads.count, 1U);
    EXPECT_FALSE(rig.job.pending());
}

// uses-cert: stamp GOLD 3120-43DB-52DC-1477
TEST(OriginalImageJob, WithNoOriginalTheDigestStaysUnknown)
{
    Rig rig;
    rig.slots.contents = {SlotContent::Production, SlotContent::Empty};

    rig.job.run();

    EXPECT_EQ(rig.job.known().origins, kNoOriginal);
    EXPECT_EQ(rig.job.known().digest, std::nullopt);
    EXPECT_EQ(rig.digest.reads.count, 0U);
    EXPECT_FALSE(rig.job.pending());
}

// uses-cert: stamp GOLD 2F57-90A2-930D-48F1
TEST(OriginalImageJob, TwoOriginalsAreBothMarkedAndTheFirstGivesTheDigest)
{
    Rig rig;
    rig.slots.contents = {SlotContent::Safe, SlotContent::Safe};

    rig.job.run();

    EXPECT_EQ(rig.job.known().origins[0], SlotOrigin::Original);
    EXPECT_EQ(rig.job.known().origins[1], SlotOrigin::Original);
    EXPECT_EQ(rig.job.known().digest, digestOfSlot(0));
}

// uses-cert: stamp GOLD 0DB1-4418-4666-C4A3
TEST(OriginalImageJob, AFailedDigestIsReadAgainWithoutScanningAgain)
{
    Rig rig;
    rig.digest.failures = 1;
    rig.job.run();
    EXPECT_EQ(rig.job.known().origins, kSecondOriginal);
    EXPECT_EQ(rig.job.known().digest, std::nullopt);
    EXPECT_TRUE(rig.job.pending());

    rig.job.run();

    EXPECT_EQ(rig.job.known().digest, digestOfSlot(1));
    EXPECT_EQ(rig.slots.reads[1], 1);
}

// uses-cert: stamp GOLD A98B-3F0E-E590-98FD
TEST(OriginalImageJob, AFailedSlotReadIsReadAgain)
{
    Rig rig;
    rig.slots.contents[1] = std::unexpected(SlotError::ReadFailed);
    rig.job.run();
    EXPECT_EQ(rig.job.known().origins, kNoOriginal);
    rig.slots.contents[1] = SlotContent::Safe;

    rig.job.run();

    EXPECT_EQ(rig.job.known().digest, digestOfSlot(1));
    EXPECT_EQ(rig.slots.reads[0], 1);
}

// uses-cert: stamp GOLD DF81-9BA6-826E-867F
TEST(OriginalImageJob, AKnownDigestIsNotReadAgainWhenAnotherSlotFailed)
{
    Rig rig;
    rig.slots.contents[0] = std::unexpected(SlotError::ReadFailed);
    rig.job.run();
    EXPECT_EQ(rig.job.known().digest, digestOfSlot(1));
    EXPECT_TRUE(rig.job.pending());
    rig.slots.contents[0] = SlotContent::Production;

    rig.job.run();

    EXPECT_EQ(rig.digest.reads.count, 1U);
    EXPECT_FALSE(rig.job.pending());
}

// uses-cert: stamp GOLD 853D-CDB8-78F2-F0A5
TEST(OriginalImageJob, GivesUpAfterAFewRuns)
{
    Rig rig;
    rig.digest.failures = composition_test::kOverlappingReads;

    for (int run = 0; run <= composition_test::kExpectedAttempts; ++run) {
        rig.job.run();
    }

    EXPECT_TRUE(std::cmp_equal(rig.digest.reads.count,
                               composition_test::kExpectedAttempts));
    EXPECT_FALSE(rig.job.pending());
}

/// Run under ThreadSanitizer to see a race of the cell.
// uses-cert: stamp GOLD 622B-1125-0B79-8937
TEST(OriginalImageJob, IsReadWhileItRuns)
{
    Rig rig;
    std::thread reader([&rig] {
        for (int read = 0; read < composition_test::kOverlappingReads;
             ++read) {
            static_cast<void>(rig.job.known());
            static_cast<void>(rig.job.pending());
        }
    });

    rig.job.run();
    reader.join();

    EXPECT_EQ(rig.job.known().digest, digestOfSlot(1));
}

// uses-cert: stamp GOLD 4E11-A8E8-053E-A05C
TEST(OriginalImagePeriodic, SubmitsAtOnceAndThenNothingOnceFound)
{
    Rig rig;

    rig.work.tick(kBootTurn);
    rig.work.tick(kBootTurn + composition_test::kExpectedRetryWait);

    EXPECT_EQ(rig.worker.taken, 1);
}

// uses-cert: stamp GOLD 215C-F20B-5483-5E2F
TEST(OriginalImagePeriodic, RetriesAfterTheWaitAndNotBefore)
{
    Rig rig;
    rig.digest.failures = 1;
    rig.work.tick(kBootTurn);

    rig.work.tick(kBootTurn + composition_test::kShortOfWait);
    EXPECT_EQ(rig.worker.taken, 1);
    rig.work.tick(kBootTurn + composition_test::kExpectedRetryWait);

    EXPECT_EQ(rig.worker.taken, 2);
    EXPECT_EQ(rig.job.known().digest, digestOfSlot(1));
}

// uses-cert: stamp GOLD F889-C1F6-76FF-87BB
TEST(OriginalImagePeriodic, ABusyWorkerIsAskedAgainAtTheNextTurn)
{
    Rig rig;
    rig.worker.answer = std::unexpected(api::PortFailure::Busy);
    rig.work.tick(kBootTurn);
    rig.worker.answer = {};

    rig.work.tick(kBootTurn);

    EXPECT_EQ(rig.worker.taken, 1);
}

// uses-cert: stamp GOLD 3AD4-43D1-AA18-02C7
TEST(LateOriginalImage, KnowsNothingUntilBoundThenForwards)
{
    Rig rig;
    composition::LateOriginalImage late;
    EXPECT_EQ(late.known().origins, kNoOriginal);

    late.bind(rig.job);
    rig.job.run();

    EXPECT_EQ(late.known().digest, digestOfSlot(1));
}
