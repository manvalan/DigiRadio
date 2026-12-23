// uses-cert: stamp-file GOLD D0B3-46B6-389B-7D92
/// @file
/// Host tests of the check a start step records.

#include <expected>
#include <string_view>

#include <gtest/gtest.h>

#include "composition/step_check.hpp"

namespace {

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

// uses-cert: stamp GOLD BE6A-8EBD-3715-095A
TEST(StepCheck, KeepsTheLastReading)
{
    composition::StepCheck check;
    check.record(composition::readingOf(
        std::unexpected(platform::PlatformError::Nack)));
    check.record(composition::readingOf(platform::PlatformStatus{}));
    EXPECT_EQ(check.read().outcome, diag::Outcome::Passed);
}

// uses-cert: stamp GOLD 367F-7C93-F0B2-B4AE
TEST(StepCheck, ASuccessReadsPassedWithOk)
{
    const diag::Reading reading =
        composition::readingOf(platform::PlatformStatus{});
    EXPECT_EQ(reading.outcome, diag::Outcome::Passed);
    EXPECT_EQ(detailOf(reading), "ok");
}

// uses-cert: stamp GOLD 7BCC-28C4-D05D-DD1F
TEST(StepCheck, AnErrorReadsFailedWithItsName)
{
    const diag::Reading reading = composition::readingOf(
        std::unexpected(platform::PlatformError::Denied));
    EXPECT_EQ(reading.outcome, diag::Outcome::Failed);
    EXPECT_EQ(detailOf(reading), "denied");
}

// uses-cert: stamp GOLD AB6B-FF24-AE67-604E
TEST(StepCheck, EveryErrorHasAName)
{
    const diag::Reading first = composition::readingOf(
        std::unexpected(platform::PlatformError::Timeout));
    EXPECT_EQ(detailOf(first), "timeout");
    const diag::Reading wrong = composition::readingOf(
        std::unexpected(platform::PlatformError::WrongDevice));
    EXPECT_EQ(detailOf(wrong), "wrong_device");
}

// uses-cert: stamp GOLD AD22-1C25-AD40-42A8
TEST(StepCheck, AnUnidentifiedChargerHasItsName)
{
    const diag::Reading reading = composition::readingOf(
        std::unexpected(platform::PlatformError::ChargerNotIdentified));
    EXPECT_EQ(detailOf(reading), "charger_not_identified");
}
