// uses-cert: stamp-file GOLD CAF7-F2D2-4F10-8D9A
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
// uses-cert: stamp GOLD 99F3-51BC-D5C1-C297
std::string_view detailOf(const diag::Reading& reading)
{
    return std::string_view{reading.detail.data()};
}

}  // namespace

// uses-cert: stamp GOLD 3709-A75B-7CD5-76F3
TEST(StepCheck, ReadsNotRunBeforeTheStepRecords)
{
    const composition::StepCheck check;
    EXPECT_EQ(check.read().outcome, diag::Outcome::NotRun);
}

// uses-cert: stamp GOLD 9189-48FA-76FA-F62D
TEST(StepCheck, KeepsTheLastReading)
{
    composition::StepCheck check;
    check.record(composition::readingOf(
        std::unexpected(platform::PlatformError::Nack), kStepAt));
    check.record(composition::readingOf(platform::PlatformStatus{}, kStepAt));
    EXPECT_EQ(check.read().outcome, diag::Outcome::Passed);
}

// uses-cert: stamp GOLD D0F7-0C88-6E57-9EDF
TEST(StepCheck, ASuccessReadsPassedWithOk)
{
    const diag::Reading reading =
        composition::readingOf(platform::PlatformStatus{}, kStepAt);
    EXPECT_EQ(reading.outcome, diag::Outcome::Passed);
    EXPECT_EQ(detailOf(reading), "ok");
}

// uses-cert: stamp GOLD 7C68-03E3-E2B5-4976
TEST(StepCheck, AnErrorReadsFailedWithItsName)
{
    const diag::Reading reading = composition::readingOf(
        std::unexpected(platform::PlatformError::Denied), kStepAt);
    EXPECT_EQ(reading.outcome, diag::Outcome::Failed);
    EXPECT_EQ(detailOf(reading), "denied");
}

// uses-cert: stamp GOLD 0ADF-860E-81AC-503B
TEST(StepCheck, EveryErrorHasAName)
{
    const diag::Reading first = composition::readingOf(
        std::unexpected(platform::PlatformError::Timeout), kStepAt);
    EXPECT_EQ(detailOf(first), "timeout");
    const diag::Reading wrong = composition::readingOf(
        std::unexpected(platform::PlatformError::WrongDevice), kStepAt);
    EXPECT_EQ(detailOf(wrong), "wrong_device");
}

// uses-cert: stamp GOLD 1272-C6AA-9EFE-699D
TEST(StepCheck, AnUnidentifiedChargerHasItsName)
{
    const diag::Reading reading = composition::readingOf(
        std::unexpected(platform::PlatformError::ChargerNotIdentified),
        kStepAt);
    EXPECT_EQ(detailOf(reading), "charger_not_identified");
}

/// Every reading carries the instant of the step, so that the registry can
/// judge its age; a pass without one would never count for the confirm.
// uses-cert: stamp GOLD 600D-DF1D-7B1E-E593
TEST(StepCheck, AReadingKeepsTheInstantOfTheStep)
{
    const diag::Reading passed =
        composition::readingOf(platform::PlatformStatus{}, kStepAt);
    EXPECT_EQ(passed.takenAtMs, diag::stampOf(kStepAt));
    const diag::Reading failed = composition::readingOf(
        std::unexpected(platform::PlatformError::Nack), kStepAt);
    EXPECT_EQ(failed.takenAtMs, diag::stampOf(kStepAt));
}
