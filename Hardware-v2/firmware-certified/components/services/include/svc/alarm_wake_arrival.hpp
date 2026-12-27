// uses-cert: stamp-file GOLD 94D0-B65A-4AA1-2E62
/// @file
/// Passes 1 to 3 of the wake sequence: the radio comes on.
#pragma once

#include "svc/alarm_wake_ports.hpp"
#include "svc/alarm_wake_step.hpp"

namespace svc {

/// Powers the analog supply when it is off and waits for the DSP program.
// uses-cert: stamp GOLD E21D-450C-06AF-B106
class WakeArrival final {
public:
    /// Both must outlive this.
    // uses-cert: stamp GOLD A786-2697-90A4-8A71
    WakeArrival(IWakeSupply& supply, const IWakeSound& sound) noexcept
        : supply_(supply), sound_(sound) {}

    /// One round of Supply, Settle or Program.
    [[nodiscard]] WakeResult advance(WakePhase phase,
                                     const WakeTurn& turn) const;

    /// Where the supply stands.
    // uses-cert: stamp GOLD 656C-9156-818D-7F57
    [[nodiscard]] WakeSupplyState supply() const { return supply_.state(); }

    /// The power-on of the alarm is no longer its own.
    // uses-cert: stamp GOLD 207B-CE80-0752-9D76
    void handOver() noexcept { supply_.handOver(); }

private:
    /// Passes 1 and 2: asks the policy, then switches on.
    [[nodiscard]] WakeResult powerOn(
        core::Instant<core::ms> now) const;

    /// Pass 2: waits for the supply to be on.
    [[nodiscard]] WakeResult settle(core::Delay<core::ms> waited) const;

    /// Pass 3: waits for the program, past a download or a sleep fade.
    [[nodiscard]] WakeResult program(core::Delay<core::ms> waited) const;

    IWakeSupply& supply_;
    const IWakeSound& sound_;
};

}  // namespace svc
