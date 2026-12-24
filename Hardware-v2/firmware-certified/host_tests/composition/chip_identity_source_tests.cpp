// uses-cert: stamp-file GOLD A915-397F-A450-C022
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
// uses-cert: stamp GOLD A439-4DBC-B754-361C
class PassedSelfTest final : public boot::ISelfTestSource {
public:
    // uses-cert: stamp GOLD 919C-0FBE-969C-7462
    [[nodiscard]] boot::SelfTestReport report() const override
    {
        return fixtures::passedReport();
    }
    // uses-cert: stamp GOLD 1FA0-3E27-63A3-8D91
    void recheck() override {}
};

/// An image with a version, so that the tests can see it kept.
// uses-cert: stamp GOLD ADAF-4CEA-B9E6-8067
boot::ImageIdentity testImage()
{
    return boot::ImageIdentity{.version = "test-version",
                               .elfSha = std::nullopt};
}

/// The diagnostics of the board over a passed self-test and a fake clock.
// uses-cert: stamp GOLD 709E-4E7B-C3D5-40FB
struct DiagnosticsRig {
    PassedSelfTest selfTest;
    diag_test::FakeClock clock;
    composition::PeripheralDiagnostics peripherals{selfTest, clock};
};

/// The fake checks of the three chips.
// uses-cert: stamp GOLD 5BB5-5462-A476-97C4
struct ChipChecks {
    diag_test::FakeCheck radio;
    diag_test::FakeCheck dsp;
    diag_test::FakeCheck bluetooth;
};

/// The health endpoint over the chip source and fake checks of the three
/// chips.
// uses-cert: stamp GOLD 59B4-797F-F4DD-930D
class ChipIdentitySourceTest : public ::testing::Test {
protected:
    /// Starts the diagnostics and binds them to the source.
    // uses-cert: stamp GOLD 1C06-CC83-B1B7-D26A
    void SetUp() override
    {
        rig.peripherals.start(power::BatteryFitted::No);
        identity.cache.recordEui64(boot_test::kSampleEui);
        identity.source.bind(rig.peripherals);
    }

    /// Registers the three chip checks, all passing.
    // uses-cert: stamp GOLD 5FA2-5AEA-50A0-41AA
    void registerChips()
    {
        add(diag::PeripheralCheck::Radio, checks.radio);
        add(diag::PeripheralCheck::Dsp, checks.dsp);
        add(diag::PeripheralCheck::Bt, checks.bluetooth);
    }

    /// Registers one check, which the registry must accept.
    // uses-cert: stamp GOLD F32B-5B34-BDE7-8FEE
    void add(diag::PeripheralCheck id, const diag::IDiagCheck& check)
    {
        ASSERT_TRUE(rig.peripherals.add(id, check).has_value());
    }

    /// The flag of one chip in the health JSON.
    // uses-cert: stamp GOLD E014-95DE-62AC-5E53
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
    // uses-cert: stamp GOLD 8E06-C283-CD16-FF45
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
// uses-cert: stamp GOLD A012-EE75-0C20-12E5
TEST_F(ChipIdentitySourceTest, ThreePassedChecksGiveThreeVerifiedChips)
{
    registerChips();
    EXPECT_EQ(chipDigits(), "11111");
}
// uses-cert: stamp GOLD 9362-1D00-348F-B87E
TEST_F(ChipIdentitySourceTest, AFailedDspCheckClearsOnlyTheDsp)
{
    registerChips();
    checks.dsp.outcome = diag::Outcome::Failed;
    EXPECT_EQ(chipDigits(), "10011");
}
// uses-cert: stamp GOLD 92BF-B181-349F-A0AE
TEST_F(ChipIdentitySourceTest, ACheckNotRunIsNotVerified)
{
    registerChips();
    checks.radio.outcome = diag::Outcome::NotRun;
    EXPECT_EQ(chipDigits(), "01111");
}
// uses-cert: stamp GOLD 52D3-443D-5DCE-FEED
TEST_F(ChipIdentitySourceTest, AMissingCheckIsNotVerified)
{
    add(diag::PeripheralCheck::Radio, checks.radio);
    add(diag::PeripheralCheck::Dsp, checks.dsp);
    EXPECT_EQ(chipDigits(), "11100");
}
// uses-cert: stamp GOLD BC4F-0D6D-1C23-A27B
TEST_F(ChipIdentitySourceTest, AStalePassIsNotVerified)
{
    registerChips();
    rig.clock.uptime = diag::kLiveMaxAgeMs + 1;
    checks.radio.takenAtMs = diag::kLiveMaxAgeMs + 1;
    checks.bluetooth.takenAtMs = diag::kLiveMaxAgeMs + 1;
    EXPECT_EQ(chipDigits(), "10011");
}
// uses-cert: stamp GOLD C883-63F4-A2A3-7795
TEST_F(ChipIdentitySourceTest, EachReadFollowsTheChecks)
{
    registerChips();
    checks.bluetooth.outcome = diag::Outcome::Failed;
    EXPECT_FALSE(chip("bt1058"));
    checks.bluetooth.outcome = diag::Outcome::Passed;
    EXPECT_TRUE(chip("bt1058"));
}
// uses-cert: stamp GOLD 9D4D-2997-DC37-0293
TEST_F(ChipIdentitySourceTest, KeepsTheIdentifierAndTheImage)
{
    registerChips();
    const boot::AppIdentity read = identity.source.identity();
    EXPECT_EQ(read.eui64, std::optional<boot::Eui64>{boot_test::kSampleEui});
    EXPECT_EQ(read.image.version, "test-version");
    EXPECT_FALSE(read.image.elfSha.has_value());
}

/// Without diagnostics, or before their start, no chip is made up.
// uses-cert: stamp GOLD 326F-FF03-9878-0F04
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
