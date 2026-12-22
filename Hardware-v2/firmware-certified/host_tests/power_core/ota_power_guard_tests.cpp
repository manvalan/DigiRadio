// uses-cert: stamp-file GOLD 5AF2-56F6-55D7-B18C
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
// uses-cert: stamp GOLD 343D-D4D1-28E4-7A98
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

/// Enable pin that lets another task act just before it is driven high.
// uses-cert: stamp GOLD 24A2-75EF-F804-ECB9
class HookedPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 4BD2-A44D-3C3D-1817
    [[nodiscard]] platform::PlatformStatus setOutput(
        std::uint8_t level) override
    {
        if (level != 0 && onRise) {
            onRise();
        }
        return pin.setOutput(level);
    }

    // uses-cert: stamp GOLD 36D4-DF17-A3AD-2176
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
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
// uses-cert: stamp GOLD B26B-33C4-9EFB-408A
struct HookedRig {
    FakeRadioPower radio;
    HookedPin enable;
    platform::PowerRails rails{enable};
    platform_test::FakeAnalogPins analog;
    platform::AnalogGate gate{rails, analog.list};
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

// uses-cert: stamp GOLD C297-FBA3-82B4-01A2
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
    EXPECT_EQ(rig.enable.pin.outputLevel(), 0);
}

// Without the lock of shutDown, the pin would rise after the domain was off.
// uses-cert: stamp GOLD C03B-B405-7CCC-FB73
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
    EXPECT_EQ(rig.enable.pin.outputLevel(), 0);
}

// Without the lock of lockForOta, it would read the domain as still off.
// uses-cert: stamp GOLD 0897-86F2-3A60-1F79
TEST(OtaPowerGuard, AnOtaBegunDuringAPowerOnRemembersItCutTheDomain)
{
    HookedRig rig;
    SlippingOta ota{rig};

    EXPECT_TRUE(rig.gate
                    .enableAnalog(power_test::command(), kStartMs)
                    .has_value());
    ota.task.join();
    ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());

    EXPECT_TRUE(rig.guard.analogOffByOta());
}

// The thread sanitizer build turns a data race here into a failure.
// uses-cert: stamp GOLD 3608-DA32-016A-4746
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
        ASSERT_TRUE(rig.guard.failed(kStartMs).has_value());
    }
    commands.join();
}
