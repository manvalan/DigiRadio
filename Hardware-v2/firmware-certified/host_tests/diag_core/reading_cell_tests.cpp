// uses-cert: stamp-file GOLD 2083-BD3B-77F0-123D
/// @file
/// Host tests of the reading shared between tasks.

#include <thread>

#include <gtest/gtest.h>

#include "diag/reading_cell.hpp"
#include "diag_test_constants.hpp"

// uses-cert: stamp GOLD F1D8-CE63-86DA-A424
TEST(ReadingCell, IsNotReadUntilSomethingIsPublished)
{
    const diag::ReadingCell cell;
    EXPECT_EQ(cell.read().outcome, diag::Outcome::NotRun);
    EXPECT_STREQ(cell.read().detail.data(), "not_read");
}

// uses-cert: stamp GOLD 5047-3B97-7EA9-B49F
TEST(ReadingCell, GivesTheLastPublishedReading)
{
    diag::ReadingCell cell;
    cell.publish(diag::makeReading(diag::Outcome::Passed, "ok", 1));
    cell.publish(diag::makeReading(diag::Outcome::NotRun, "off"));
    EXPECT_EQ(cell.read().outcome, diag::Outcome::NotRun);
    EXPECT_STREQ(cell.read().detail.data(), "off");
}

/// Run under ThreadSanitizer too: one task publishes while another reads.
// uses-cert: stamp GOLD 4757-60D4-55FF-054F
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
