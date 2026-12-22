// uses-cert: stamp-file GOLD DF48-E46B-2FD9-ACE9
/// @file
/// Host tests of the reading shared between tasks.

#include <thread>

#include <gtest/gtest.h>

#include "diag/reading_cell.hpp"
#include "diag_test_constants.hpp"

// uses-cert: stamp GOLD 4AC1-2287-4FF6-C507
TEST(ReadingCell, IsNotReadUntilSomethingIsPublished)
{
    const diag::ReadingCell cell;
    EXPECT_EQ(cell.read().outcome, diag::Outcome::NotRun);
    EXPECT_STREQ(cell.read().detail.data(), "not_read");
}

// uses-cert: stamp GOLD 590D-E321-BC02-209A
TEST(ReadingCell, GivesTheLastPublishedReading)
{
    diag::ReadingCell cell;
    cell.publish(diag::makeReading(diag::Outcome::Passed, "ok", 1));
    cell.publish(diag::makeReading(diag::Outcome::NotRun, "off"));
    EXPECT_EQ(cell.read().outcome, diag::Outcome::NotRun);
    EXPECT_STREQ(cell.read().detail.data(), "off");
}

/// Run under ThreadSanitizer too: one task publishes while another reads.
// uses-cert: stamp GOLD 4F7D-EBDA-E766-CD3C
TEST(ReadingCell, IsReadWhileItIsPublished)
{
    diag::ReadingCell cell;
    std::thread owner([&cell] {
        for (int round = 0; round < diag_test::kRaceRounds; ++round) {
            cell.publish(diag::makeReading(diag::Outcome::Passed, "ok", 1));
        }
    });
    for (int round = 0; round < diag_test::kRaceRounds; ++round) {
        EXPECT_NE(cell.read().outcome, diag::Outcome::Failed);
    }
    owner.join();
}
