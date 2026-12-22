// uses-cert: stamp-file GOLD B9FC-0A6A-222C-F0C7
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
// uses-cert: stamp GOLD F8FA-842D-C516-0784
class FakeRadioSignals final : public radio_shell::IRadioSignals,
                               public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 69EE-5197-E78B-E71E
    void raiseWork() override { ++workRaised; }

    // uses-cert: stamp GOLD 3463-5EEF-688A-3F26
    void waitWork(core::Delay<core::ms> most) override { pass(most); }

    // uses-cert: stamp GOLD EA7D-6497-E457-2F8A
    void raiseReply(radio_shell::ReplySlot slot) override
    {
        replies.push_back(slot);
    }

    // uses-cert: stamp GOLD FDB7-3F0B-E93C-3E77
    void waitReply(radio_shell::ReplySlot, core::Delay<core::ms> most) override
    {
        pass(most);
    }

    // uses-cert: stamp GOLD 9033-1A0A-F41E-5BAD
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
    // uses-cert: stamp GOLD B1F1-E004-82C4-B0E4
    void pass(core::Delay<core::ms> most)
    {
        if (auto hook = std::exchange(duringWait, {})) {
            hook();
        }
        uptime += static_cast<std::uint64_t>(most.value());
    }
};

}  // namespace radio_shell_test
