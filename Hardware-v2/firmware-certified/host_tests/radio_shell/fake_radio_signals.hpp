// uses-cert: stamp-file GOLD CA49-472E-91B3-EE96
/// @file
/// Signals and clock that only the test moves.
#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "radio/time_seams.hpp"
#include "radio_shell/radio_signals.hpp"

namespace radio_shell_test {

/// A wait lets the whole time pass, after running what the test hooked in:
/// the radio task acting while a caller sleeps.
// uses-cert: stamp GOLD C324-E46E-6F02-0E7D
class FakeRadioSignals final : public radio_shell::IRadioSignals,
                               public radio::IClockMs {
public:
    // uses-cert: stamp GOLD 69EE-5197-E78B-E71E
    void raiseWork() override { ++workRaised; }

    // uses-cert: stamp GOLD E5F5-8343-BB83-EBAC
    void waitWork(radio::WaitMs most) override { pass(most); }

    // uses-cert: stamp GOLD EA7D-6497-E457-2F8A
    void raiseReply(radio_shell::ReplySlot slot) override
    {
        replies.push_back(slot);
    }

    // uses-cert: stamp GOLD BC85-A588-8A42-9CC3
    void waitReply(radio_shell::ReplySlot, radio::WaitMs most) override
    {
        pass(most);
    }

    // uses-cert: stamp GOLD 9CFC-5948-787B-D65C
    [[nodiscard]] std::uint64_t nowMs() const override { return now; }

    /// Times work was announced.
    std::size_t workRaised = 0;
    /// Slots whose reply was announced.
    std::vector<radio_shell::ReplySlot> replies;
    /// The uptime.
    std::uint64_t now = 0;
    /// Runs once, inside the next wait.
    std::function<void()> duringWait;

private:
    // uses-cert: stamp GOLD 8BEA-3094-E541-F178
    void pass(radio::WaitMs most)
    {
        if (auto hook = std::exchange(duringWait, {})) {
            hook();
        }
        now += most.count;
    }
};

}  // namespace radio_shell_test
