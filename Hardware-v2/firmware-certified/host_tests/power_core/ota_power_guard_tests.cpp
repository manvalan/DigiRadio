// uses-cert: stamp-file GOLD B4F4-6FD7-7464-CD95
/// @file
/// Host tests of the power rules of an OTA.

#include <algorithm>
#include <functional>
#include <future>
#include <thread>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "command_key_for_tests.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "power/ota_power_guard.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_test_constants.hpp"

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
// uses-cert: stamp GOLD A3F5-E60A-D289-9BA6
struct GuardRig {
    /// Asks the gate to switch the analog domain on, as a person's command
    /// would.
    // uses-cert: stamp GOLD E0C6-A9F5-1497-E68E
    platform::PlatformStatus switchOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        return domain.gate.enableAnalog(command, kStartMs)
            .transform([](platform::PowerChange /*change*/) {});
    }

    /// True when the switch is driven low and every analog pin floats.
    // uses-cert: stamp GOLD C951-49B9-6531-8586
    [[nodiscard]] bool analogIsOff() const
    {
        const bool floating = std::ranges::all_of(
            domain.analog.pins, [](const FakeGpioPin& pin) {
                return pin.state() == FakeGpioPin::PinState::HighZ;
            });
        return floating && !domain.rails.analogEnabled() &&
               domain.enable.outputLevel() == core::PinLevel::Low;
    }

    FakeRadioPower radio;
    platform_test::FakePowerDomain domain;
    power::OtaPowerGuard guard{{radio, domain.gate}};
};

/// Enable pin that lets another task act just before it is driven high.
// uses-cert: stamp GOLD 2C15-A1FE-3D96-E857
class HookedPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 3211-6998-A6D1-043E
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        if (level != core::PinLevel::Low && onRise) {
            onRise();
        }
        return pin.setOutput(level);
    }

    // uses-cert: stamp GOLD FB94-F3CF-DE1A-2A29
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return pin.readLevel();
    }

    // uses-cert: stamp GOLD 44B5-C207-3BC6-8C79
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        return pin.releaseToHighZ();
    }

    /// The pin itself, to read its state.
    FakeGpioPin pin;
    /// Runs as the pin is about to go high.
    std::function<void()> onRise;
};

/// A guard over a gate whose enable line can be interrupted.
// uses-cert: stamp GOLD F540-EB89-EA5A-70C7
struct HookedRig {
    FakeRadioPower radio;
    HookedPin enable;
    platform::PowerRails rails{enable};
    platform_test::FakeAnalogPins analog;
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source)};
    power::OtaPowerGuard guard{{radio, gate}};
};

/// Begins an OTA on a second task in the middle of the next power-on, and
/// tells whether it could finish before that power-on did.
// uses-cert: stamp GOLD 225D-4BFA-EDBF-ABD7
struct SlippingOta {
    // uses-cert: stamp GOLD 51FD-972D-1112-0864
    explicit SlippingOta(HookedRig& rig)
    {
        rig.enable.onRise = [this, &rig] {
            task = std::thread{[this, &rig] {
                EXPECT_TRUE(rig.guard.begin().has_value());
                done.set_value();
            }};
            slipped = done.get_future().wait_for(power_test::kSlipWindow) ==
                      std::future_status::ready;
        };
    }

    std::promise<void> done;
    std::thread task;
    bool slipped{false};
};

/// Switches the domain off on a second task in the middle of the next
/// power-on, and tells whether it could finish before that power-on did.
// uses-cert: stamp GOLD 6471-8B61-F724-D10B
struct SlippingShutDown {
    // uses-cert: stamp GOLD 8098-428D-67D3-7F51
    explicit SlippingShutDown(HookedRig& rig)
    {
        rig.enable.onRise = [this, &rig] {
            task = std::thread{[this, &rig] {
                EXPECT_TRUE(rig.gate.shutDown().has_value());
                done.set_value();
            }};
            slipped = done.get_future().wait_for(power_test::kSlipWindow) ==
                      std::future_status::ready;
        };
    }

    std::promise<void> done;
    std::thread task;
    bool slipped{false};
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

// uses-cert: stamp GOLD 16CD-1E24-5B5C-4CCA
TEST(OtaPowerGuard, NoCommandPowersTheAnalogDomainDuringTheOta)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    const auto status = rig.switchOn();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::OtaInProgress);
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::Low);
}

// uses-cert: stamp GOLD 3A80-AF4E-4A35-CC37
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
    EXPECT_FALSE(rig.guard.failed());
}

// uses-cert: stamp GOLD D97E-C691-4E03-78F5
TEST(OtaPowerGuard, FailureNeverSwitchesTheAnalogDomainBackOn)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed().has_value());
    EXPECT_EQ(rig.radio.calls(), (Calls{"reduced", "normal"}));
    EXPECT_TRUE(rig.analogIsOff());
    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD D756-3540-58A7-6DAD
TEST(OtaPowerGuard, AfterFailureANewCommandPowersTheDomain)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed().has_value());
    ASSERT_TRUE(rig.switchOn().has_value());
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::High);
    EXPECT_FALSE(rig.guard.analogOffByOta());
    ASSERT_TRUE(rig.domain.gate.shutDown().has_value());
    EXPECT_FALSE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD 8429-1260-4A8E-EB35
TEST(OtaPowerGuard, ADomainThatWasOffIsNotOffByAFailedOta)
{
    GuardRig rig;
    EXPECT_FALSE(rig.guard.analogOffByOta());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed().has_value());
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

// uses-cert: stamp GOLD B7B0-6E94-CEAD-1CA0
TEST(OtaPowerGuard, RadioErrorAfterFailureStillUnlocksTheGate)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    rig.radio.failNext(PlatformError::Timeout);
    const auto status = rig.guard.failed();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Timeout);
    EXPECT_TRUE(rig.switchOn().has_value());
}

// uses-cert: stamp GOLD F289-3172-F6AE-F473
TEST(OtaPowerGuard, RefusesFailedTwiceOrWithoutBegin)
{
    GuardRig rig;
    const auto early = rig.guard.failed();
    ASSERT_FALSE(early.has_value());
    EXPECT_EQ(early.error(), PlatformError::BadArgument);
    EXPECT_TRUE(rig.radio.calls().empty());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed().has_value());
    EXPECT_EQ(rig.guard.failed().error(), PlatformError::BadArgument);
}

// uses-cert: stamp GOLD C1C4-065B-C141-D488
TEST(OtaPowerGuard, RefusesASecondBegin)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    EXPECT_EQ(rig.guard.begin().error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
}

// uses-cert: stamp GOLD A574-B453-7BE1-628A
TEST(OtaPowerGuard, BeginCannotSlipInsideAPowerOn)
{
    HookedRig rig;
    SlippingOta ota{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStartMs)
                    .has_value());
    ota.task.join();

    EXPECT_FALSE(ota.slipped);
    EXPECT_FALSE(rig.rails.analogEnabled());
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
}

// Without the lock of shutDown, the pin would rise after the domain was off.
// uses-cert: stamp GOLD 6D7F-9DDA-90FD-5061
TEST(OtaPowerGuard, ShutDownCannotSlipInsideAPowerOn)
{
    HookedRig rig;
    SlippingShutDown off{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStartMs)
                    .has_value());
    off.task.join();

    EXPECT_FALSE(off.slipped);
    EXPECT_FALSE(rig.rails.analogEnabled());
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
}

// Without the lock of lockForOta, it would read the domain as still off.
// uses-cert: stamp GOLD B069-D125-20BD-D89A
TEST(OtaPowerGuard, AnOtaBegunDuringAPowerOnRemembersItCutTheDomain)
{
    HookedRig rig;
    SlippingOta ota{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStartMs)
                    .has_value());
    ota.task.join();
    ASSERT_TRUE(rig.guard.failed().has_value());

    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// The thread sanitizer build turns a data race here into a failure.
// uses-cert: stamp GOLD 49BE-E9F6-D6E2-658C
TEST(OtaPowerGuard, CommandsFromAnotherTaskNeverPowerDuringAnOta)
{
    GuardRig rig;
    std::thread commands{[&rig] {
        for (std::uint32_t i = 0; i < platform_test::kConcurrentCycles; ++i) {
            (void)rig.switchOn();
        }
    }};
    for (std::uint32_t i = 0; i < platform_test::kConcurrentCycles; ++i) {
        ASSERT_TRUE(rig.guard.begin().has_value());
        EXPECT_TRUE(rig.analogIsOff());
        ASSERT_TRUE(rig.guard.failed().has_value());
    }
    commands.join();
}
