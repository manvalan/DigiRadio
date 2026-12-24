// uses-cert: stamp-file GOLD 7954-8A79-7C89-10EE
/// @file
/// Host tests of the record of the boot self-test checks.

#include <cstddef>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/self_test_report.hpp"
#include "self_test_fixtures.hpp"

// uses-cert: stamp GOLD 0CC3-69E0-EE15-A38D
TEST(SelfTestReport, EveryCheckStartsNotRun)
{
    const boot::SelfTestReport report;
    for (const auto check : fixtures::kAllChecks) {
        EXPECT_EQ(report.result(check), boot::CheckResult::NotRun);
    }
}

// uses-cert: stamp GOLD 5C72-2CE3-F1AE-D27E
TEST(SelfTestReport, EmptyReportDoesNotPass)
{
    const boot::SelfTestReport report;
    EXPECT_FALSE(report.allPassed());
}

// uses-cert: stamp GOLD B346-83F7-191A-D6BB
TEST(SelfTestReport, RecordedResultBelongsToItsCheckOnly)
{
    boot::SelfTestReport report;
    report.record(boot::CheckId::Wifi, boot::CheckResult::Failed);
    EXPECT_EQ(report.result(boot::CheckId::Wifi), boot::CheckResult::Failed);
    EXPECT_EQ(report.result(boot::CheckId::Nvs), boot::CheckResult::NotRun);
}

// uses-cert: stamp GOLD 4560-FADC-8A58-681C
TEST(SelfTestReport, LastRecordedResultReplacesThePrevious)
{
    boot::SelfTestReport report;
    report.record(boot::CheckId::Nvs, boot::CheckResult::Failed);
    report.record(boot::CheckId::Nvs, boot::CheckResult::Passed);
    EXPECT_EQ(report.result(boot::CheckId::Nvs), boot::CheckResult::Passed);
}

// uses-cert: stamp GOLD 0867-FE65-4556-C917
TEST(SelfTestReport, AllPassedWhenEveryCheckPassed)
{
    EXPECT_TRUE(fixtures::passedReport().allPassed());
}

// uses-cert: stamp GOLD 77B3-C78A-85F1-5B84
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

// uses-cert: stamp GOLD 5B33-F84C-37F8-558C
TEST(SelfTestReport, CheckCountMatchesTheCheckIds)
{
    EXPECT_EQ(static_cast<std::size_t>(boot::CheckId::Peripherals) + 1,
              boot::kCheckCount);
}
