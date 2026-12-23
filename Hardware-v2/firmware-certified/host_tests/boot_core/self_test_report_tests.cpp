// uses-cert: stamp-file GOLD 0EEC-37B9-26E2-5553
/// @file
/// Host tests of the record of the boot self-test checks.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/self_test_report.hpp"
#include "self_test_fixtures.hpp"

// uses-cert: stamp GOLD D96E-3B33-7165-8EC5
TEST(SelfTestReport, EveryCheckStartsNotRun)
{
    const boot::SelfTestReport report;
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(report.result(check), boot::CheckResult::NotRun);
    }
}

// uses-cert: stamp GOLD 6F64-BE38-FE5A-27B2
TEST(SelfTestReport, EmptyReportDoesNotPass)
{
    const boot::SelfTestReport report;
    EXPECT_FALSE(report.allPassed());
}

// uses-cert: stamp GOLD A7E7-B120-5093-D3C8
TEST(SelfTestReport, RecordedResultBelongsToItsCheckOnly)
{
    boot::SelfTestReport report;
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    EXPECT_EQ(report.result(boot::CheckId::Wifi), boot::CheckResult::Failed);
    EXPECT_EQ(report.result(boot::CheckId::Nvs), boot::CheckResult::NotRun);
}

// uses-cert: stamp GOLD D600-20EB-F54B-48C0
TEST(SelfTestReport, LastRecordedResultReplacesThePrevious)
{
    boot::SelfTestReport report;
    report.record(boot::CheckId::Nvs, boot::CheckResult::Failed);
    report.record(boot::CheckId::Nvs, boot::CheckResult::Passed);
    EXPECT_EQ(report.result(boot::CheckId::Nvs), boot::CheckResult::Passed);
}

// uses-cert: stamp GOLD 0AC6-580A-7FC8-9A25
TEST(SelfTestReport, AllPassedWhenEveryCheckPassed)
{
    EXPECT_TRUE(fixtures::passedReport().allPassed());
}

// uses-cert: stamp GOLD B125-9D36-6D16-4D04
TEST(SelfTestReport, OneCheckThatIsNotPassedFailsTheReport)
{
    for (const auto check : fixtures::kAllChecks) {
        boot::SelfTestReport failed = fixtures::passedReport();
        failed.record(check, boot::CheckResult::Failed);
        EXPECT_FALSE(failed.allPassed());

        boot::SelfTestReport notRun = fixtures::passedReport();
        notRun.record(check, boot::CheckResult::NotRun);
        EXPECT_FALSE(notRun.allPassed());
    }
}

// uses-cert: stamp GOLD 261B-28AB-6C41-AB3B
TEST(SelfTestReport, CheckCountMatchesTheCheckIds)
{
    EXPECT_EQ(static_cast<std::size_t>(boot::CheckId::Peripherals) + 1,
              boot::kCheckCount);
}

// uses-cert: stamp GOLD A48F-CBB4-A710-350B
TEST(SelfTestReport, TheConfirmHoldIsOffUntilAskedAndStaysOn)
{
    boot::SelfTestReport report = fixtures::passedReport();
    EXPECT_EQ(report.confirmHold(), boot::ConfirmHold::None);
    report.holdConfirm();
    report.record(boot::CheckId::Peripherals, boot::CheckResult::Passed);
    EXPECT_EQ(report.confirmHold(), boot::ConfirmHold::ForBoot);
}
