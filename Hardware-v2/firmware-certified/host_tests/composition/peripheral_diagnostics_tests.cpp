// uses-cert: stamp-file GOLD DE4F-F5BA-3667-0C7B
/// @file
/// Host tests of the peripheral diagnostics that the start builds, and of
/// the diag source and the not-composed route over them.

#include <algorithm>

#include <gtest/gtest.h>

#include "composition/app_identity_cache.hpp"
#include "composition/board_diag_source.hpp"
#include "composition/not_composed_endpoint.hpp"
#include "composition/peripheral_diagnostics.hpp"
#include "diag_fakes.hpp"
#include "self_test_fixtures.hpp"

namespace {

/// The chapter 1 self-test, every check passed.
// uses-cert: stamp GOLD E84B-C2B8-4D5F-DF59
class PassedSelfTest final : public boot::ISelfTestSource {
public:
    // uses-cert: stamp GOLD D142-6A00-4797-6D9C
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return fixtures::passedReport();
    }

    // uses-cert: stamp GOLD 21BC-3F6D-60F4-1B65
    void recheck() override { ++rechecks; }

    /// Calls of recheck().
    int rechecks{0};
};

/// The peripheral diagnostics over a passed self-test and a fake clock.
// uses-cert: stamp GOLD 82EA-1B46-0656-72F8
struct PeripheralRig {
    /// Result of the peripheral summary in the report now.
    // uses-cert: stamp GOLD 8429-D9C7-2811-5D5C
    [[nodiscard]] boot::CheckResult summary() const
    {
        return peripherals.report().result(boot::CheckId::Peripherals);
    }

    PassedSelfTest selfTest;
    diag_test::FakeClock clock;
    composition::PeripheralDiagnostics peripherals{selfTest, clock};
};

/// Every expected check of a start without battery, registered and passing.
// uses-cert: stamp GOLD C09A-BA94-5057-EBBF
void registerAll(PeripheralRig& rig, diag_test::FakeCheck& check)
{
    for (const auto id : diag::kExpectedChecks) {
        ASSERT_TRUE(rig.peripherals.add(id, check).has_value());
    }
}

/// Registers every check but the one of the filesystem.
// uses-cert: stamp GOLD F3FA-6D3A-E8C9-9D3E
void registerAllButFs(PeripheralRig& rig, diag_test::FakeCheck& check)
{
    for (const auto id : diag::kExpectedChecks) {
        if (id != diag::PeripheralCheck::Filesystem) {
            ASSERT_TRUE(rig.peripherals.add(id, check).has_value());
        }
    }
}

/// The summary of a start that registered all but the filesystem.
// uses-cert: stamp GOLD 95FF-49A0-F816-1E2F
boot::CheckResult summaryWithoutFsCheck(diag::FilesystemPart part)
{
    PeripheralRig rig;
    rig.peripherals.start(power::BatteryFitted::Yes, part);
    diag_test::FakeCheck check;
    registerAllButFs(rig, check);
    return rig.summary();
}

/// A board identity without identifier yet.
// uses-cert: stamp GOLD 1C8E-A527-4622-1EE9
boot::ImageIdentity anyImage()
{
    return boot::ImageIdentity{};
}

}  // namespace

// uses-cert: stamp GOLD FC2D-EC04-30B3-3DC5
TEST(PeripheralDiagnostics, SummaryIsNotRunBeforeStart)
{
    const PeripheralRig rig;
    EXPECT_EQ(rig.summary(), boot::CheckResult::NotRun);
    EXPECT_EQ(rig.peripherals.registry(), nullptr);
}

// uses-cert: stamp GOLD D6F9-D89A-F564-D495
TEST(PeripheralDiagnostics, AddIsRefusedBeforeStart)
{
    PeripheralRig rig;
    diag_test::FakeCheck check;
    EXPECT_FALSE(
        rig.peripherals.add(diag::PeripheralCheck::Charger, check)
            .has_value());
}

// uses-cert: stamp GOLD 2A0F-2EFC-D130-2C20
TEST(PeripheralDiagnostics, EmptyRegistryAfterStartIsNotPassed)
{
    PeripheralRig rig;
    rig.peripherals.start(power::BatteryFitted::No,
                          diag::FilesystemPart::Composed);
    EXPECT_NE(rig.peripherals.registry(), nullptr);
    EXPECT_NE(rig.summary(), boot::CheckResult::Passed);
}

// uses-cert: stamp GOLD C84D-C846-2A7A-2965
TEST(PeripheralDiagnostics, AllChecksWithoutBatteryPass)
{
    PeripheralRig rig;
    rig.peripherals.start(power::BatteryFitted::No,
                          diag::FilesystemPart::Composed);
    diag_test::FakeCheck check;
    registerAll(rig, check);
    EXPECT_EQ(rig.summary(), boot::CheckResult::Passed);
}

// uses-cert: stamp GOLD D3AA-9892-C703-B1F1
TEST(PeripheralDiagnostics, RecheckReachesTheSelfTest)
{
    PeripheralRig rig;
    rig.peripherals.recheck();
    EXPECT_EQ(rig.selfTest.rechecks, 1);
}

// uses-cert: stamp GOLD D6B1-949F-98AF-71BE
TEST(PeripheralDiagnostics, OnlyAnImageWithTheFilesystemWaitsForIt)
{
    EXPECT_EQ(summaryWithoutFsCheck(diag::FilesystemPart::NotComposed),
              boot::CheckResult::Passed);
    EXPECT_EQ(summaryWithoutFsCheck(diag::FilesystemPart::Composed),
              boot::CheckResult::NotRun);
}

// uses-cert: stamp GOLD 1EB7-04D3-535D-9DB2
TEST(BoardDiagSource, ReportsTheBootChecksBeforeStart)
{
    const PeripheralRig rig;
    const composition::AppIdentityCache identity{anyImage()};
    const composition::BoardDiagSource source{composition::DiagSources{
        rig.selfTest, rig.peripherals, identity}};
    const auto report = source.diagnostics();
    ASSERT_TRUE(report.has_value());
    EXPECT_FALSE(report->eui64.has_value());
    EXPECT_FALSE(report->firmware.has_value());
    EXPECT_FALSE(report->checks.empty());
}

// uses-cert: stamp GOLD D0D8-6B23-BE69-A219
TEST(BoardDiagSource, AddsThePeripheralChecksAfterStart)
{
    PeripheralRig rig;
    const composition::AppIdentityCache identity{anyImage()};
    const composition::BoardDiagSource source{composition::DiagSources{
        rig.selfTest, rig.peripherals, identity}};
    const auto before = source.diagnostics()->checks.size();
    rig.peripherals.start(power::BatteryFitted::Yes,
                          diag::FilesystemPart::Composed);
    const auto after = source.diagnostics()->checks;
    EXPECT_GT(after.size(), before);
    EXPECT_TRUE(std::ranges::none_of(after, [](const api::DiagCheck& c) {
        return c.name.empty();
    }));
}

// uses-cert: stamp GOLD 1EAC-A5B2-4F50-106B
TEST(NotComposedEndpoint, AnswersServiceUnavailable)
{
    composition::NotComposedEndpoint endpoint;
    const auto response = endpoint.handle(
        boot::HttpRequest{boot::HttpMethod::Get, "/api/radio/status", ""});
    EXPECT_EQ(response.status, boot::HttpStatus::ServiceUnavailable);
    EXPECT_NE(response.body.find("not_composed"), std::string::npos);
}
