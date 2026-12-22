// uses-cert: stamp-file GOLD 28C4-5638-0592-D33B
/// @file
/// Tunes the FM band and keeps the measure of the tuned channel.
#pragma once

#include <optional>

#include "radio/boot_status.hpp"
#include "radio/fm_command.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/fm_signal.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// FM side of the chip. Needs the FM application booted: otherwise every
/// command fails with NotBooted or WrongBand without using the bus.
// uses-cert: stamp GOLD D0C2-75A9-8EBC-18EC
class FmTuner {
public:
    /// The collaborators must outlive the tuner.
    FmTuner(SiTransport& transport,
            const IBootStatus& boot,
            StcWaiter& stc) noexcept;

    /// Tunes the channel, waits for the chip and measures it. Any failure
    /// leaves no signal: Timeout, ChipMute, CommandRejected, Bus, BadReply.
    [[nodiscard]] RadioStatus tune(
        const FmFrequency& frequency,
        AntennaCapacitor capacitor = AntennaCapacitor::automatic());

    /// Measures the tuned channel again, without tuning. A failure leaves
    /// no signal.
    [[nodiscard]] RadioStatus refresh();

    /// The last measure, empty when the last command failed.
    [[nodiscard]] std::optional<FmSignal> signal() const noexcept;

private:
    /// Clears the old STC, tunes and waits for the new one.
    [[nodiscard]] RadioStatus startTune(const FmFrequency& frequency,
                                        AntennaCapacitor capacitor);

    /// Reads FM_RSQ_STATUS and keeps what it says.
    [[nodiscard]] RadioStatus measure(StcAck ack);

    TunerLink link_;
    std::optional<FmSignal> signal_;
};

}  // namespace radio
