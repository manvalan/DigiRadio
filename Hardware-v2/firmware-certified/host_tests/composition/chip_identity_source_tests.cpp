// uses-cert: stamp-file GOLD CC73-9E24-843E-7EBE
/// @file
/// Host tests of the chip states of the health card, read from the checks of
/// the diagnostics.

#include <string>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/health_endpoint.hpp"
#include "composition/chip_identity_source.hpp"
#include "diag_fakes.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "identity_test_constants.hpp"
#include "self_test_fixtures.hpp"

namespace {

/// The chapter 1 self-test, every check passed.
// uses-cert: stamp GOLD AFD5-A8D0-7D7E-5589
class PassedSelfTest final : public boot::ISelfTestSource {
public:
    // uses-cert: stamp GOLD 8430-F602-D935-80BF
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return fixtures::passedReport();
    }
    // uses-cert: stamp GOLD 7A22-1B9F-5D97-B5B2
    void recheck() override {}
};

/// An image with a version, so that the tests can see it kept.
// uses-cert: stamp GOLD CCCC-F819-577D-D1A8
boot::ImageIdentity testImage()
{
    return boot::ImageIdentity{.version = "test-version",
                               .elfSha = std::nullopt};
}

/// The diagnostics of the board over a passed self-test and a fake clock.
// uses-cert: stamp GOLD 4A07-938A-4802-C792
struct DiagnosticsRig {
    PassedSelfTest selfTest;
    diag_test::FakeClock clock;
    composition::PeripheralDiagnostics peripherals{selfTest, clock};
};

/// The fake checks of the three chips.
// uses-cert: stamp GOLD 22B3-D44D-2F89-5D33
struct ChipChecks {
    diag_test::FakeCheck radio;
    diag_test::FakeCheck dsp;
    diag_test::FakeCheck bluetooth;
};

/// The health endpoint over the chip source and fake checks of the three
/// chips.
// uses-cert: stamp GOLD FE89-F972-6FEF-5D20
class ChipIdentitySourceTest : public ::testing::Test {
protected:
    /// Starts the diagnostics and binds them to the source.
    // uses-cert: stamp GOLD BEA5-C00C-FE8B-6FD6
    void SetUp() override
    {
        rig.peripherals.start(power::BatteryFitted::No);
        identity.cache.recordEui64(boot_test::kSampleEui);
        identity.source.bind(rig.peripherals);
    }

    /// Registers the three chip checks, all passing.
    // uses-cert: stamp GOLD 805A-07B0-C13B-6557
    void registerChips()
    {
        add(diag::PeripheralCheck::Radio, checks.radio);
        add(diag::PeripheralCheck::Dsp, checks.dsp);
        add(diag::PeripheralCheck::Bt, checks.bluetooth);
    }

    /// Registers one check, which the registry must accept.
    // uses-cert: stamp GOLD A83D-7461-1AF5-2A22
    void add(diag::PeripheralCheck id, const diag::IDiagCheck& check)
    {
        ASSERT_TRUE(rig.peripherals.add(id, check).has_value());
    }

    /// The flag of one chip in the health JSON.
    // uses-cert: stamp GOLD 1216-8FAB-686E-1D7C
    bool chip(const std::string& name)
    {
        const std::string body =
            endpoint.handle({boot::HttpMethod::Get, "/api/health", {}}).body;
        const auto parsed = api::JsonReader::parse(body);
        EXPECT_TRUE(parsed.has_value()) << body;
        const auto chips = parsed->object("chips");
        EXPECT_TRUE(chips.has_value()) << body;
        return chips->boolean(name).value_or(false);
    }

    /// The members si4684, adau1452, adau1701, bt1058 and bt1035, in this
    /// order, as one digit each.
    // uses-cert: stamp GOLD 5592-705C-F277-8463
    std::string chipDigits()
    {
        std::string digits;
        for (const char* name :
             {"si4684", "adau1452", "adau1701", "bt1058", "bt1035"}) {
            digits += chip(name) ? '1' : '0';
        }
        return digits;
    }

    DiagnosticsRig rig;
    ChipChecks checks;
    composition::HealthIdentity identity{testImage()};
    fakes::FakeHealthSource health;
    boot::HealthEndpoint endpoint{
        health, boot::BuildInfo{"digiradio-v2"}, identity.source};
};
// uses-cert: stamp GOLD 2C26-5AF5-7317-26EE
TEST_F(ChipIdentitySourceTest, ThreePassedChecksGiveThreeVerifiedChips)
{
    registerChips();
    EXPECT_EQ(chipDigits(), "11111");
}
// uses-cert: stamp GOLD 6D5F-DC32-0BC5-DEBA
TEST_F(ChipIdentitySourceTest, AFailedDspCheckClearsOnlyTheDsp)
{
    registerChips();
    checks.dsp.outcome = diag::Outcome::Failed;
    EXPECT_EQ(chipDigits(), "10011");
}
// uses-cert: stamp GOLD 8BBE-9526-4CF0-82D5
TEST_F(ChipIdentitySourceTest, ACheckNotRunIsNotVerified)
{
    registerChips();
    checks.radio.outcome = diag::Outcome::NotRun;
    EXPECT_EQ(chipDigits(), "01111");
}
// uses-cert: stamp GOLD F7D0-79AA-A686-CEC4
TEST_F(ChipIdentitySourceTest, AMissingCheckIsNotVerified)
{
    add(diag::PeripheralCheck::Radio, checks.radio);
    add(diag::PeripheralCheck::Dsp, checks.dsp);
    EXPECT_EQ(chipDigits(), "11100");
}
// uses-cert: stamp GOLD 2FEA-3FBC-6130-48D5
TEST_F(ChipIdentitySourceTest, AStalePassIsNotVerified)
{
    registerChips();
    rig.clock.uptime = diag::kLiveMaxAgeMs + 1;
    checks.radio.takenAtMs = diag::kLiveMaxAgeMs + 1;
    checks.bluetooth.takenAtMs = diag::kLiveMaxAgeMs + 1;
    EXPECT_EQ(chipDigits(), "10011");
}
// uses-cert: stamp GOLD 4953-27B1-0232-BD7E
TEST_F(ChipIdentitySourceTest, EachReadFollowsTheChecks)
{
    registerChips();
    checks.bluetooth.outcome = diag::Outcome::Failed;
    EXPECT_FALSE(chip("bt1058"));
    checks.bluetooth.outcome = diag::Outcome::Passed;
    EXPECT_TRUE(chip("bt1058"));
}
// uses-cert: stamp GOLD 050A-438F-38C7-D433
TEST_F(ChipIdentitySourceTest, KeepsTheIdentifierAndTheImage)
{
    registerChips();
    const boot::AppIdentity read = identity.source.identity();
    EXPECT_EQ(read.eui64, std::optional<boot::Eui64>{boot_test::kSampleEui});
    EXPECT_EQ(read.image.version, "test-version");
    EXPECT_FALSE(read.image.elfSha.has_value());
}

/// Without diagnostics, or before their start, no chip is made up.
// uses-cert: stamp GOLD 3363-FB49-E2D0-C6D1
TEST(ChipIdentitySource, WithoutARegistryNoChipIsVerified)
{
    PassedSelfTest inner;
    const diag_test::FakeClock clock;
    const composition::PeripheralDiagnostics unstarted{inner, clock};
    composition::HealthIdentity identity{testImage()};
    EXPECT_EQ(identity.source.identity().chips.adau1452,
              boot::ChipState::NotVerified);
    identity.source.bind(unstarted);
    EXPECT_EQ(identity.source.identity().chips.si4684,
              boot::ChipState::NotVerified);
}

}  // namespace
