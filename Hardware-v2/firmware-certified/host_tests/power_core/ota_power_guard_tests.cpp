// uses-cert: stamp-file GOLD 7F5E-8316-6DF6-698C
/// @file
/// Host tests of the power rules of an OTA.

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "gate_rig.hpp"
#include "power/ota_power_guard.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeGpioPin;
using power_test::kStartMs;
using Calls = std::vector<std::string>;

/// Radio fake that records the power asked and can refuse the next call.
// uses-cert: stamp GOLD D3C2-F3FD-D984-F720
class FakeRadioPower final : public power::IRadioPower {
public:
    // uses-cert: stamp GOLD BD03-5713-B1B5-3EF1
    [[nodiscard]] platform::PlatformStatus setReducedTx() override
    {
        return record("reduced");
    }

    // uses-cert: stamp GOLD 6287-0FBD-A72E-8CBD
    [[nodiscard]] platform::PlatformStatus setNormalTx() override
    {
        return record("normal");
    }

    /// Makes the next call fail.
    // uses-cert: stamp GOLD FC85-F319-3F94-2316
    void failNext(PlatformError error) { forced_ = error; }

    /// Calls made, oldest first.
    // uses-cert: stamp GOLD F823-9B2A-2C91-CBBC
    [[nodiscard]] const Calls& calls() const noexcept { return calls_; }

private:
    /// Logs the call and takes the forced error.
    // uses-cert: stamp GOLD 8049-D3B8-0AE6-384D
    [[nodiscard]] platform::PlatformStatus record(const char* name)
    {
        calls_.emplace_back(name);
        if (const auto error = std::exchange(forced_, std::nullopt)) {
            return std::unexpected(*error);
        }
        return {};
    }

    Calls calls_;
    std::optional<PlatformError> forced_;
};

/// A guard over the fake radio and the fake power domain.
// uses-cert: stamp GOLD 71D8-326C-AE37-AFE9
struct GuardRig {
    /// Asks the gate to switch the analog domain on, as a person's command
    /// would.
    // uses-cert: stamp GOLD E117-4B4E-5D98-8ED9
    platform::PlatformStatus switchOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        return domain.gate.enableAnalog(command, kStartMs);
    }

    /// True when the switch is driven low and every analog pin floats.
    // uses-cert: stamp GOLD E83E-BF1F-2034-4A68
    [[nodiscard]] bool analogIsOff() const
    {
        const bool floating = std::ranges::all_of(
            domain.analog.pins, [](const FakeGpioPin& pin) {
                return pin.state() == FakeGpioPin::PinState::HighZ;
            });
        return floating && !domain.rails.analogEnabled() &&
               domain.enable.outputLevel() == 0;
    }

    FakeRadioPower radio;
    platform_test::FakePowerDomain domain;
    power::OtaPowerGuard guard{{radio, domain.gate}};
};

}  // namespace

// uses-cert: stamp GOLD 635E-6E84-898B-32D2
TEST(OtaPowerGuard, BeginReducesTxAndCutsTheAnalogDomain)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
    EXPECT_TRUE(rig.analogIsOff());
    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD F2B0-5142-3D6B-2EAE
TEST(OtaPowerGuard, NoCommandPowersTheAnalogDomainDuringTheOta)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    const auto status = rig.switchOn();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::OtaInProgress);
    EXPECT_EQ(rig.domain.enable.outputLevel(), 0);
}

// uses-cert: stamp GOLD 85C1-5806-8247-2D17
TEST(OtaPowerGuard, SuccessKeepsTxReducedAndTheGateLocked)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    rig.guard.succeeded();
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
    EXPECT_EQ(rig.switchOn().error(), PlatformError::OtaInProgress);
    EXPECT_TRUE(rig.analogIsOff());
    EXPECT_TRUE(rig.guard.analogOffByOta());
    EXPECT_FALSE(rig.guard.failed(kStartMs));
}

// uses-cert: stamp GOLD 16CD-22B7-0880-91F7
TEST(OtaPowerGuard, FailureNeverSwitchesTheAnalogDomainBackOn)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs + 1).has_value());
    EXPECT_EQ(rig.radio.calls(), (Calls{"reduced", "normal"}));
    EXPECT_TRUE(rig.analogIsOff());
    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD 7580-9789-6E68-09B8
TEST(OtaPowerGuard, AfterFailureANewCommandPowersTheDomain)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    ASSERT_TRUE(rig.switchOn().has_value());
    EXPECT_EQ(rig.domain.enable.outputLevel(), 1);
    EXPECT_FALSE(rig.guard.analogOffByOta());
    ASSERT_TRUE(rig.domain.gate.shutDown().has_value());
    EXPECT_FALSE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD F744-6148-515E-C8F0
TEST(OtaPowerGuard, ADomainThatWasOffIsNotOffByAFailedOta)
{
    GuardRig rig;
    EXPECT_FALSE(rig.guard.analogOffByOta());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    EXPECT_FALSE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD A821-8CA7-B568-AC01
TEST(OtaPowerGuard, RadioErrorStillCutsTheAnalogDomain)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    rig.radio.failNext(PlatformError::Driver);
    const auto status = rig.guard.begin();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Driver);
    EXPECT_TRUE(rig.analogIsOff());
}

// uses-cert: stamp GOLD 8696-7EF0-42C9-49E9
TEST(OtaPowerGuard, GateErrorIsReturnedAfterReducingTx)
{
    GuardRig rig;
    rig.domain.analog.pins.front().failNext(PlatformError::Busy);
    const auto status = rig.guard.begin();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Busy);
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
}

// uses-cert: stamp GOLD D5B8-0B80-D0DB-9458
TEST(OtaPowerGuard, RadioErrorAfterFailureStillUnlocksTheGate)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    rig.radio.failNext(PlatformError::Timeout);
    const auto status = rig.guard.failed(kStartMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
    EXPECT_TRUE(rig.switchOn().has_value());
}

// uses-cert: stamp GOLD 4757-E680-2261-0922
TEST(OtaPowerGuard, RefusesFailedTwiceOrWithoutBegin)
{
    GuardRig rig;
    const auto early = rig.guard.failed(kStartMs);
    ASSERT_FALSE(early.has_value());
    EXPECT_EQ(early.error(), PlatformError::BadArgument);
    EXPECT_TRUE(rig.radio.calls().empty());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    EXPECT_EQ(rig.guard.failed(kStartMs).error(), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD C1C4-065B-C141-D488
TEST(OtaPowerGuard, RefusesASecondBegin)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    EXPECT_EQ(rig.guard.begin().error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
}
