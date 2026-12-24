// uses-cert: stamp-file GOLD 9ABD-A8D4-9EA7-F06E
/// @file
/// Host tests of the check a start step records.

#include <expected>
#include <string_view>

#include <gtest/gtest.h>

#include "composition/step_check.hpp"
#include "diag/reading_stamp.hpp"

namespace {

/// The instant the steps of these tests end at.
constexpr core::Instant<core::ms> kStepAt{core::Delay<core::ms>{1}};

/// The detail of a reading as text.
// uses-cert: stamp GOLD 2EEC-C7AF-16C0-0D58
std::string_view detailOf(const diag::Reading& reading)
{
    return std::string_view{reading.detail.data()};
}

}  // namespace

// uses-cert: stamp GOLD C5B2-37AC-FCF7-8CB1
TEST(StepCheck, ReadsNotRunBeforeTheStepRecords)
{
    const composition::StepCheck check;
    EXPECT_EQ(check.read().outcome, diag::Outcome::NotRun);
}

// uses-cert: stamp GOLD 89E6-11E1-1F58-2D59
TEST(StepCheck, KeepsTheLastReading)
{
    composition::StepCheck check;
    check.record(composition::readingOf(
        std::unexpected(platform::PlatformError::Nack), kStepAt));
    check.record(composition::readingOf(platform::PlatformStatus{}, kStepAt));
    EXPECT_EQ(check.read().outcome, diag::Outcome::Passed);
}

// uses-cert: stamp GOLD F462-EEEE-3C93-B936
TEST(StepCheck, ASuccessReadsPassedWithOk)
{
    const diag::Reading reading =
        composition::readingOf(platform::PlatformStatus{}, kStepAt);
    EXPECT_EQ(reading.outcome, diag::Outcome::Passed);
    EXPECT_EQ(detailOf(reading), "ok");
}

// uses-cert: stamp GOLD D516-2DD1-551A-CFDB
TEST(StepCheck, AnErrorReadsFailedWithItsName)
{
    const diag::Reading reading = composition::readingOf(
        std::unexpected(platform::PlatformError::Denied), kStepAt);
    EXPECT_EQ(reading.outcome, diag::Outcome::Failed);
    EXPECT_EQ(detailOf(reading), "denied");
}

// uses-cert: stamp GOLD 380E-FB17-BC58-7536
TEST(StepCheck, EveryErrorHasAName)
{
    const diag::Reading first = composition::readingOf(
        std::unexpected(platform::PlatformError::Timeout), kStepAt);
    EXPECT_EQ(detailOf(first), "timeout");
    const diag::Reading wrong = composition::readingOf(
        std::unexpected(platform::PlatformError::WrongDevice), kStepAt);
    EXPECT_EQ(detailOf(wrong), "wrong_device");
}

// uses-cert: stamp GOLD C09B-DD92-615F-C32B
TEST(StepCheck, AnUnidentifiedChargerHasItsName)
{
    const diag::Reading reading = composition::readingOf(
        std::unexpected(platform::PlatformError::ChargerNotIdentified),
        kStepAt);
    EXPECT_EQ(detailOf(reading), "charger_not_identified");
}

/// Every reading carries the instant of the step, so that the registry can
/// judge its age; a pass without one would never count for the confirm.
// uses-cert: stamp GOLD 6E88-4BDE-E606-C480
TEST(StepCheck, AReadingKeepsTheInstantOfTheStep)
{
    const diag::Reading passed =
        composition::readingOf(platform::PlatformStatus{}, kStepAt);
    EXPECT_EQ(passed.takenAtMs, diag::stampOf(kStepAt));
    const diag::Reading failed = composition::readingOf(
        std::unexpected(platform::PlatformError::Nack), kStepAt);
    EXPECT_EQ(failed.takenAtMs, diag::stampOf(kStepAt));
}
