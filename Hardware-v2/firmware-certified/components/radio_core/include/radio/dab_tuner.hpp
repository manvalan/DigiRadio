// uses-cert: stamp-file GOLD D476-3FF6-E083-7E42
/// @file
/// Tunes the DAB band and keeps what the chip says about the ensemble.
#pragma once

#include <optional>

#include "radio/boot_status.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_command.hpp"
#include "radio/dab_signal.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// DAB side of the chip. Needs the DAB application booted: otherwise every
/// command fails with NotBooted or WrongBand without using the bus.
// uses-cert: stamp GOLD 7E02-CA61-6A32-7A9A
class DabTuner {
public:
    /// The collaborators must outlive the tuner.
    DabTuner(SiTransport& transport,
             const IBootStatus& boot,
             StcWaiter& stc) noexcept;

    /// Gives the chip the Band III plan. Call once after each DAB boot,
    /// before the first tune.
    [[nodiscard]] RadioStatus setFrequencyList();

    /// Tunes the channel, waits for the chip and measures it. Any failure
    /// leaves no signal.
    [[nodiscard]] RadioStatus tune(DabChannel channel);

    /// The last measure, empty when the last tune failed.
    [[nodiscard]] std::optional<DabSignal> signal() const noexcept;

private:
    /// Clears the old STC, tunes and waits for the new one.
    [[nodiscard]] RadioStatus startTune(DabChannel channel);

    /// Reads DAB_DIGRAD_STATUS, acknowledging STC, and keeps it.
    [[nodiscard]] RadioStatus measure();

    TunerLink link_;
    std::optional<DabSignal> signal_;
};

}  // namespace radio
