// uses-cert: stamp-file GOLD 5A3B-79D3-87FA-49B4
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

#include "../boot_core/fake_restart_pending.hpp"
#include "command_key_for_tests.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "power/ota_power_guard.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_test_constants.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeGpioPin;
using power_test::kStart;
using Calls = std::vector<std::string>;

/// Radio fake that records the power asked and can refuse the next call.
// uses-cert: stamp GOLD 1BFE-728F-D754-6E17
class FakeRadioPower final : public power::IRadioPower {
public:
    // uses-cert: stamp GOLD 2E5D-AC12-6A9C-8181
    [[nodiscard]] platform::PlatformStatus setReducedTx() override
    {
        return record("reduced");
    }

    // uses-cert: stamp GOLD F680-AD59-E03D-724E
    [[nodiscard]] platform::PlatformStatus setNormalTx() override
    {
        return record("normal");
    }

    /// Makes the next call fail.
    // uses-cert: stamp GOLD 6D32-C421-CCD6-0374
    void failNext(PlatformError error) { forced_ = error; }

    /// Calls made, oldest first.
    // uses-cert: stamp GOLD F5C7-9753-C2EC-4202
    [[nodiscard]] const Calls& calls() const noexcept { return calls_; }

private:
    /// Logs the call and takes the forced error.
    // uses-cert: stamp GOLD DEFB-E3CE-002C-BA99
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
// uses-cert: stamp GOLD 2982-A7FB-438C-CF9F
struct GuardRig {
    /// Asks the gate to switch the analog domain on, as a person's command
    /// would.
    // uses-cert: stamp GOLD 8F69-2305-FD49-AB08
    platform::PlatformStatus switchOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        return domain.gate.enableAnalog(command, kStart)
            .transform([](platform::PowerChange /*change*/) {});
    }

    /// True when the switch is driven low and every analog pin floats.
    // uses-cert: stamp GOLD B987-75E9-C258-673F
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
// uses-cert: stamp GOLD F8A2-7F66-A98D-E43A
class HookedPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 2FAD-96CA-6807-9D0E
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        if (level != core::PinLevel::Low && onRise) {
            onRise();
        }
        return pin.setOutput(level);
    }

    // uses-cert: stamp GOLD 10AC-773D-00EB-0B0E
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return pin.readLevel();
    }

    // uses-cert: stamp GOLD CF63-7A85-A8BD-40D7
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
// uses-cert: stamp GOLD DA7D-D4B8-05E8-DF96
struct HookedRig {
    FakeRadioPower radio;
    HookedPin enable;
    platform::PowerRails rails{enable};
    platform_test::FakeAnalogPins analog;
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source),
        fakes::kNoRestart};
    power::OtaPowerGuard guard{{radio, gate}};
};

/// Begins an OTA on a second task in the middle of the next power-on, and
/// tells whether it could finish before that power-on did.
// uses-cert: stamp GOLD CC79-03BA-7081-8716
struct SlippingOta {
    // uses-cert: stamp GOLD 2C3D-235F-2784-DB34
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
// uses-cert: stamp GOLD F783-8B36-7666-7B70
struct SlippingShutDown {
    // uses-cert: stamp GOLD 583C-6DA4-5182-B351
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

// uses-cert: stamp GOLD C17F-68B1-22F4-30B1
TEST(OtaPowerGuard, BeginReducesTxAndCutsTheAnalogDomain)
{
    GuardRig rig;
    ASSERT_TRUE(rig.switchOn().has_value());
    ASSERT_TRUE(rig.guard.begin().has_value());
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
    EXPECT_TRUE(rig.analogIsOff());
    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD 291C-64AB-2516-33F8
TEST(OtaPowerGuard, NoCommandPowersTheAnalogDomainDuringTheOta)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    const auto status = rig.switchOn();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::OtaInProgress);
    EXPECT_EQ(rig.domain.enable.outputLevel(), core::PinLevel::Low);
}

// uses-cert: stamp GOLD C6B5-3CC6-1137-DDD0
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

// uses-cert: stamp GOLD 48D3-7F74-249B-BCF2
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

// uses-cert: stamp GOLD 519B-F0F1-A890-1D88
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

// uses-cert: stamp GOLD ADE0-1D15-D85F-6B30
TEST(OtaPowerGuard, ADomainThatWasOffIsNotOffByAFailedOta)
{
    GuardRig rig;
    EXPECT_FALSE(rig.guard.analogOffByOta());
    ASSERT_TRUE(rig.guard.begin().has_value());
    ASSERT_TRUE(rig.guard.failed().has_value());
    EXPECT_FALSE(rig.guard.analogOffByOta());
}

// uses-cert: stamp GOLD 3E18-1CD1-5928-2B3B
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

// uses-cert: stamp GOLD 7273-A01E-32B6-189A
TEST(OtaPowerGuard, GateErrorIsReturnedAfterReducingTx)
{
    GuardRig rig;
    rig.domain.analog.pins.front().failNext(PlatformError::Busy);
    const auto status = rig.guard.begin();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::Busy);
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
}

// uses-cert: stamp GOLD DB08-3B4F-E950-CD59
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

// uses-cert: stamp GOLD 1B02-73D1-DEE0-1742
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

// uses-cert: stamp GOLD 072D-FB95-52E4-1DF6
TEST(OtaPowerGuard, RefusesASecondBegin)
{
    GuardRig rig;
    ASSERT_TRUE(rig.guard.begin().has_value());
    EXPECT_EQ(rig.guard.begin().error(), PlatformError::BadArgument);
    EXPECT_EQ(rig.radio.calls(), Calls{"reduced"});
}

// uses-cert: stamp GOLD 66B3-25AD-8672-ECA8
TEST(OtaPowerGuard, BeginCannotSlipInsideAPowerOn)
{
    HookedRig rig;
    SlippingOta ota{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStart)
                    .has_value());
    ota.task.join();

    EXPECT_FALSE(ota.slipped);
    EXPECT_FALSE(rig.rails.analogEnabled());
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
}

// Without the lock of shutDown, the pin would rise after the domain was off.
// uses-cert: stamp GOLD 951E-70D2-52AD-B8C0
TEST(OtaPowerGuard, ShutDownCannotSlipInsideAPowerOn)
{
    HookedRig rig;
    SlippingShutDown off{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStart)
                    .has_value());
    off.task.join();

    EXPECT_FALSE(off.slipped);
    EXPECT_FALSE(rig.rails.analogEnabled());
    EXPECT_EQ(rig.enable.pin.outputLevel(), core::PinLevel::Low);
}

// Without the lock of lockForOta, it would read the domain as still off.
// uses-cert: stamp GOLD 77E7-A0F8-376E-5E19
TEST(OtaPowerGuard, AnOtaBegunDuringAPowerOnRemembersItCutTheDomain)
{
    HookedRig rig;
    SlippingOta ota{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStart)
                    .has_value());
    ota.task.join();
    ASSERT_TRUE(rig.guard.failed().has_value());

    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// The thread sanitizer build turns a data race here into a failure.
// uses-cert: stamp GOLD 4EE2-E5E5-72C2-58B3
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
