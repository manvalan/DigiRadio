// uses-cert: stamp-file GOLD 2057-F746-C1A7-0626
/// @file
/// The chip, the two radio stacks, the delay and the image of the tests of
/// the pausing sleep port, all noting into one log.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "boot/boot_state_query.hpp"
#include "boot/delay.hpp"
#include "composition/pausing_sleep_port.hpp"
#include "platform/chip_sleep.hpp"
#include "platform/radio_pause.hpp"

namespace pausing_test {

/// The calls, in order.
using Calls = std::vector<std::string>;

/// The chip: notes its calls and fails quiet when told to.
// uses-cert: stamp GOLD 2BAB-35AF-2E04-41E9
class FakeChip final : public platform::IChipSleep {
public:
    /// Shares the log.
    // uses-cert: stamp GOLD A8FE-7F0D-CBC7-89DB
    explicit FakeChip(Calls& calls) : log{calls} {}

    /// Notes.
    // uses-cert: stamp GOLD 5FE4-16AF-45E6-0A02
    [[nodiscard]] platform::PlatformStatus quiet() override
    {
        log.get().emplace_back("quiet");
        return quietFails;
    }

    /// Notes; wakes by the button.
    // uses-cert: stamp GOLD BBAE-720B-70D3-8537
    [[nodiscard]] platform::WakeCause sleep(
        const platform::SleepRequest& /*request*/) override
    {
        log.get().emplace_back("sleep");
        return platform::WakeCause::Button;
    }

    /// Notes.
    // uses-cert: stamp GOLD 64D4-BF6C-3D72-C866
    [[nodiscard]] platform::PlatformStatus wake() override
    {
        log.get().emplace_back("wake");
        return {};
    }

    /// Notes.
    // uses-cert: stamp GOLD DAA6-5C92-910D-44A0
    void restart() override { log.get().emplace_back("restart"); }

    /// Where the calls go.
    std::reference_wrapper<Calls> log;
    /// What quiet answers.
    platform::PlatformStatus quietFails{};
};

/// A stack that pauses at the first look after the request, unless told
/// it never does.
// uses-cert: stamp GOLD D452-7487-AB91-7ADE
class FakeStack final : public platform::IRadioPause {
public:
    /// Shares the log, under that name.
    // uses-cert: stamp GOLD 8783-27A0-3FC3-FC50
    FakeStack(Calls& calls, std::string name) : log{calls}, name_{name} {}

    /// Notes.
    // uses-cert: stamp GOLD 8AF9-F107-BA8A-60B9
    void requestPause() noexcept override
    {
        log.get().emplace_back(name_ + " pause");
        asked = Asked::Pause;
    }

    /// Notes.
    // uses-cert: stamp GOLD 5168-E28B-F963-DDF8
    void requestResume() noexcept override
    {
        log.get().emplace_back(name_ + " resume");
        asked = Asked::Resume;
    }

    /// Paused once asked, unless stuck.
    // uses-cert: stamp GOLD 50B3-7F26-7825-1B32
    [[nodiscard]] platform::PauseState state() const noexcept override
    {
        return asked == Asked::Pause && grant == Grant::Yes
                   ? platform::PauseState::Paused
                   : platform::PauseState::Running;
    }

    /// The last request.
    enum class Asked { Nothing, Pause, Resume };
    /// Whether the pause ever comes.
    enum class Grant { Yes, Never };

    /// Where the calls go.
    std::reference_wrapper<Calls> log;
    /// The last request.
    Asked asked{Asked::Nothing};
    /// Whether the pause comes.
    Grant grant{Grant::Yes};

private:
    /// How it signs the log.
    std::string name_;
};

/// A delay that only adds up the time waited.
// uses-cert: stamp GOLD FF2C-F825-B5B5-A729
class FakeDelay final : public boot::IDelay {
public:
    /// Adds up.
    // uses-cert: stamp GOLD F771-0F14-9B26-4EBA
    void wait(core::Delay<core::ms> duration) override
    {
        waited = waited + duration;
    }

    /// The time waited in all.
    core::Delay<core::ms> waited{0};
};

/// The running image as the test sets it.
// uses-cert: stamp GOLD 61C0-0274-8DB6-A562
class FakeImage final : public boot::IBootStateQuery {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 43C7-0BE4-BF82-7939
    [[nodiscard]] boot::BootImageState runningState() const noexcept override
    {
        return state;
    }

    /// Confirmed unless the test says otherwise.
    boot::BootImageState state{boot::BootImageState::Valid};
};

/// The port over its fakes.
// uses-cert: stamp GOLD 0A76-B1CA-872A-FD43
struct PausingRig {
    /// The calls of all the fakes.
    Calls log;
    /// The chip.
    FakeChip chip{log};
    /// BLE.
    FakeStack ble{log, "ble"};
    /// The network.
    FakeStack network{log, "net"};
    /// The delay.
    FakeDelay delay;
    /// The image.
    FakeImage image;
    /// The port under test.
    composition::PausingSleepPort port{{chip, ble, network, delay, image}};
};

}  // namespace pausing_test
