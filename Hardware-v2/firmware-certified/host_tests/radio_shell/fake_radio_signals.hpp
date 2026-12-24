// uses-cert: stamp-file GOLD 2561-BD3A-7BCE-4882
/// @file
/// Signals and clock that only the test moves.
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "core/monotonic_clock.hpp"
#include "radio_shell/radio_signals.hpp"

namespace radio_shell_test {

/// A wait lets the whole time pass, after running what the test hooked in:
/// the radio task acting while a caller sleeps.
// uses-cert: stamp GOLD 4D19-5BDB-13A3-6DBA
class FakeRadioSignals final : public radio_shell::IRadioSignals,
                               public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 34DB-4D0B-732C-B859
    void raiseWork() override { ++workRaised; }

    // uses-cert: stamp GOLD FE4E-7E3C-8CF7-BCCA
    void waitWork(core::Delay<core::ms> most) override { pass(most); }

    // uses-cert: stamp GOLD 44D0-6591-D5F0-2890
    void raiseReply(radio_shell::ReplySlot slot) override
    {
        replies.push_back(slot);
    }

    // uses-cert: stamp GOLD C808-3278-FC3A-45F7
    void waitReply(radio_shell::ReplySlot, core::Delay<core::ms> most) override
    {
        pass(most);
    }

    // uses-cert: stamp GOLD 8D98-2FB3-E0F9-97E6
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{
            static_cast<std::int64_t>(uptime)}};
    }

    /// Times work was announced.
    std::size_t workRaised = 0;
    /// Slots whose reply was announced.
    std::vector<radio_shell::ReplySlot> replies;
    /// The uptime.
    std::uint64_t uptime = 0;
    /// Runs once, inside the next wait.
    std::function<void()> duringWait;

private:
    // uses-cert: stamp GOLD 02DD-3F4A-E976-E154
    void pass(core::Delay<core::ms> most)
    {
        if (auto hook = std::exchange(duringWait, {})) {
            hook();
        }
        uptime += static_cast<std::uint64_t>(most.value());
    }
};

}  // namespace radio_shell_test
