// uses-cert: stamp-file GOLD 857D-9FF5-0DC3-2536
/// @file
/// Host tests of the power rules of an OTA.

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD D955-42C6-7B5E-DC4C
struct GuardRig {
    /// Switches the analog domain on, as a person's command would.
    // uses-cert: stamp GOLD BC29-E3CE-F358-4781
    platform::ExplicitCommand switchOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform::CommandSource::Http);
        EXPECT_TRUE(domain.rails.enableAnalog(command, kStartMs));
        return command;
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
    power::OtaPowerGuard guard{{radio, domain.gate, domain.rails}};
};

}  // namespace

// uses-cert: stamp GOLD 26F8-5EC7-37D1-01E0
TEST(OtaPowerGuard, BeginReducesTxAndCutsTheAnalogDomain)
{
    GuardRig rig;
    const auto command = rig.switchOn();
    ASSERT_TRUE(rig.guard.begin(command).has_value());
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
    EXPECT_TRUE(rig.analogIsOff());
}

// uses-cert: stamp GOLD E48E-AAA9-035D-D011
TEST(OtaPowerGuard, RestoresNothingAfterSuccess)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin(rig.switchOn()).has_value());
    rig.guard.succeeded();
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
    EXPECT_TRUE(rig.analogIsOff());
    EXPECT_FALSE(rig.guard.failed(kStartMs));
    EXPECT_TRUE(rig.analogIsOff());
}

// uses-cert: stamp GOLD BB72-D290-CEAE-76D5
TEST(OtaPowerGuard, FailureRestoresWhatACommandHadSwitchedOn)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin(rig.switchOn()).has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs + 1).has_value());
    EXPECT_EQ(rig.radio.calls(), (Calls{"reduced", "normal"}));
    EXPECT_TRUE(rig.domain.rails.analogEnabled());
    EXPECT_EQ(rig.domain.enable.outputLevel(), 1);
}

// uses-cert: stamp GOLD 2788-5417-84EA-A859
TEST(OtaPowerGuard, FailureWithoutCommandLeavesTheAnalogDomainOff)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin(std::nullopt).has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    EXPECT_EQ(rig.radio.calls(), (Calls{"reduced", "normal"}));
    EXPECT_TRUE(rig.analogIsOff());
}

// uses-cert: stamp GOLD BE1C-B6D3-43D3-E4C3
TEST(OtaPowerGuard, IgnoresACommandWhenTheDomainWasOff)
{
    GuardRig rig;
    const auto command = platform::CommandAuthority::fromCommand(
        platform::CommandSource::Ble);
    ASSERT_TRUE(rig.guard.begin(command).has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    EXPECT_TRUE(rig.analogIsOff());
}

// uses-cert: stamp GOLD 9377-01E9-C683-0A42
TEST(OtaPowerGuard, RadioErrorStillCutsTheAnalogDomain)
{
    GuardRig rig;
    const auto command = rig.switchOn();
    rig.radio.failNext(PlatformError::Driver);
    const auto status = rig.guard.begin(command);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Driver);
    EXPECT_TRUE(rig.analogIsOff());
}

// uses-cert: stamp GOLD 6781-553D-8255-5E83
TEST(OtaPowerGuard, GateErrorIsReturnedAfterReducingTx)
{
    GuardRig rig;
    rig.domain.analog.pins.front().failNext(PlatformError::Busy);
    const auto status = rig.guard.begin(std::nullopt);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Busy);
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
}

// uses-cert: stamp GOLD 5B9C-CA27-A55C-C593
TEST(OtaPowerGuard, RadioErrorStillRestoresTheAnalogDomain)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin(rig.switchOn()).has_value());
    rig.radio.failNext(PlatformError::Timeout);
    const auto status = rig.guard.failed(kStartMs);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
    EXPECT_TRUE(rig.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD 4B48-FE12-CC82-F0D1
TEST(OtaPowerGuard, RefusesFailedTwiceOrWithoutBegin)
{
    GuardRig rig;
    const auto early = rig.guard.failed(kStartMs);
    ASSERT_FALSE(early.has_value());
    EXPECT_EQ(early.error(), PlatformError::BadArgument);
    EXPECT_TRUE(rig.radio.calls().empty());
    ASSERT_TRUE(rig.guard.begin(std::nullopt).has_value());
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    EXPECT_FALSE(rig.guard.failed(kStartMs));
}

// uses-cert: stamp GOLD 9F33-1404-876E-D6FC
TEST(OtaPowerGuard, RefusesASecondBeginAndKeepsTheFirstCommand)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin(rig.switchOn()).has_value());
    const auto again = rig.guard.begin(std::nullopt);
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), PlatformError::BadArgument);
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    EXPECT_TRUE(rig.domain.rails.analogEnabled());
}
