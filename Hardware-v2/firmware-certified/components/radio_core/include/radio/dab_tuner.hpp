// uses-cert: stamp-file GOLD D47A-131A-78C1-7F62
/// @file
/// Tunes the DAB band and keeps what the chip says about the ensemble.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/boot_status.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_command.hpp"
#include "radio/dab_events.hpp"
#include "radio/dab_service_list.hpp"
#include "radio/dab_signal.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_constants.hpp"
#include "radio/tune_injection.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// DAB side of the chip. Needs the DAB application booted: otherwise every
/// command fails with NotBooted or WrongBand without using the bus.
/// It holds about 4 KB (reply buffer and service list): keep it static,
/// never on a task stack. loadServiceList() fills the list where the tuner
/// keeps it and serviceList() lends it, so no ServiceList (about 3 KB)
/// crosses the stack of the caller.
// uses-cert: stamp GOLD 9257-415E-2786-DEEB
class DabTuner {
public:
    /// The collaborators must outlive the tuner. Without an injection
    /// port every tune asks for Automatic, as the release does.
    DabTuner(SiTransport& transport,
             const IBootStatus& boot,
             StcWaiter& stc,
             const ITuneInjection* injection = nullptr) noexcept;

    /// Gives the chip the Band III plan. Call once after each DAB boot,
    /// before the first tune.
    [[nodiscard]] RadioStatus setFrequencyList();

    /// Tunes the channel, waits for the chip and measures it. Any failure
    /// leaves no signal.
    [[nodiscard]] RadioStatus tune(
        DabChannel channel,
        AntennaCapacitor capacitor = AntennaCapacitor::automatic());

    /// The first step of tune(): sends it without waiting for the chip.
    /// Any signal and list of before are gone.
    [[nodiscard]] RadioStatus beginTune(
        DabChannel channel,
        AntennaCapacitor capacitor = AntennaCapacitor::automatic());

    /// The second step, once STCINT is set: measures the channel.
    [[nodiscard]] RadioStatus completeTune();

    /// Measures the tuned channel again, without tuning. A failure leaves
    /// no signal.
    [[nodiscard]] RadioStatus refresh();

    /// The last measure, empty when the last command failed.
    [[nodiscard]] std::optional<DabSignal> signal() const noexcept;

    /// Reads the services of the tuned ensemble. BadReply when the list
    /// does not fit the buffer or is malformed; a failure leaves no list.
    [[nodiscard]] RadioStatus loadServiceList();

    /// Asks whether the chip has a new service list and reads it when it
    /// has. Ok, with the list unchanged, when there is nothing new. The
    /// chip tells of a list once: a read that fails is tried again at the
    /// next call, until it works or the next tune.
    [[nodiscard]] RadioStatus refreshServiceList();

    /// The events read from the chip and not yet taken.
    [[nodiscard]] DabEventLog& events() noexcept;

    /// The services read since the last tune, lent: they change at the next
    /// tune or load, so copy them to keep them.
    [[nodiscard]] const std::optional<ServiceList>& serviceList()
        const noexcept;

    /// Sends START_DIGITAL_SERVICE or STOP_DIGITAL_SERVICE.
    [[nodiscard]] RadioStatus sendService(const SiCommand& command);

private:
    TunerLink link_;
    std::optional<DabSignal> signal_;
    std::optional<ServiceList> list_;
    DabEventLog events_;
    std::array<std::uint8_t, kListReplyBytes> reply_{};
    bool listPending_{false};
    const ITuneInjection* injection_;
};

}  // namespace radio
