// uses-cert: stamp-file GOLD 50D4-6940-D761-5AC1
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
// uses-cert: stamp GOLD 4F83-1EF0-E782-9474
class PassedSelfTest final : public boot::ISelfTestSource {
public:
    // uses-cert: stamp GOLD 9B7E-B299-9821-D4E6
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return fixtures::passedReport();
    }

    // uses-cert: stamp GOLD D3A5-E239-2223-AA52
    void recheck() override { ++rechecks; }

    /// Calls of recheck().
    int rechecks{0};
};

/// The peripheral diagnostics over a passed self-test and a fake clock.
// uses-cert: stamp GOLD 531F-D877-8942-A782
struct PeripheralRig {
    /// Result of the peripheral summary in the report now.
    // uses-cert: stamp GOLD D106-BE61-C33C-B476
    [[nodiscard]] boot::CheckResult summary() const
    {
        return peripherals.report().result(boot::CheckId::Peripherals);
    }

    PassedSelfTest selfTest;
    diag_test::FakeClock clock;
    composition::PeripheralDiagnostics peripherals{selfTest, clock};
};

/// Every expected check of a start without battery, registered and passing.
// uses-cert: stamp GOLD 002D-6CE0-AC2E-11E6
void registerAll(PeripheralRig& rig, diag_test::FakeCheck& check)
{
    for (const auto id : diag::kExpectedChecks) {
        ASSERT_TRUE(rig.peripherals.add(id, check).has_value());
    }
}

/// A board identity without identifier yet.
// uses-cert: stamp GOLD AFFB-FA9D-C239-19EF
boot::ImageIdentity anyImage()
{
    return boot::ImageIdentity{};
}

}  // namespace

// uses-cert: stamp GOLD 9978-B5F4-2838-9DC6
TEST(PeripheralDiagnostics, SummaryIsNotRunBeforeStart)
{
    const PeripheralRig rig;
    EXPECT_EQ(rig.summary(), boot::CheckResult::NotRun);
    EXPECT_EQ(rig.peripherals.registry(), nullptr);
}

// uses-cert: stamp GOLD 56F9-BFE1-B208-2917
TEST(PeripheralDiagnostics, AddIsRefusedBeforeStart)
{
    PeripheralRig rig;
    diag_test::FakeCheck check;
    EXPECT_FALSE(
        rig.peripherals.add(diag::PeripheralCheck::Charger, check)
            .has_value());
}

// uses-cert: stamp GOLD ACD2-EADD-6F47-5DE9
TEST(PeripheralDiagnostics, EmptyRegistryAfterStartIsNotPassed)
{
    PeripheralRig rig;
    rig.peripherals.start(power::BatteryFitted::No);
    EXPECT_NE(rig.peripherals.registry(), nullptr);
    EXPECT_NE(rig.summary(), boot::CheckResult::Passed);
}

// uses-cert: stamp GOLD C7EC-1D87-AE3C-F66C
TEST(PeripheralDiagnostics, AllChecksWithoutBatteryPass)
{
    PeripheralRig rig;
    rig.peripherals.start(power::BatteryFitted::No);
    diag_test::FakeCheck check;
    registerAll(rig, check);
    EXPECT_EQ(rig.summary(), boot::CheckResult::Passed);
}

// uses-cert: stamp GOLD 8056-883A-74D7-3596
TEST(PeripheralDiagnostics, RecheckReachesTheSelfTest)
{
    PeripheralRig rig;
    rig.peripherals.recheck();
    EXPECT_EQ(rig.selfTest.rechecks, 1);
}

// uses-cert: stamp GOLD F693-4698-5E3B-D516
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

// uses-cert: stamp GOLD 4025-699A-DEF1-BD10
TEST(BoardDiagSource, AddsThePeripheralChecksAfterStart)
{
    PeripheralRig rig;
    const composition::AppIdentityCache identity{anyImage()};
    const composition::BoardDiagSource source{composition::DiagSources{
        rig.selfTest, rig.peripherals, identity}};
    const auto before = source.diagnostics()->checks.size();
    rig.peripherals.start(power::BatteryFitted::Yes);
    const auto after = source.diagnostics()->checks;
    EXPECT_GT(after.size(), before);
    EXPECT_TRUE(std::ranges::none_of(after, [](const api::DiagCheck& c) {
        return c.name.empty();
    }));
}

// uses-cert: stamp GOLD EF7D-EE04-A424-2BFB
TEST(NotComposedEndpoint, AnswersServiceUnavailable)
{
    composition::NotComposedEndpoint endpoint;
    const auto response = endpoint.handle(
        boot::HttpRequest{boot::HttpMethod::Get, "/api/radio/status", ""});
    EXPECT_EQ(response.status, boot::HttpStatus::ServiceUnavailable);
    EXPECT_NE(response.body.find("not_composed"), std::string::npos);
}
