// uses-cert: stamp-file GOLD F5CA-3D7E-3511-9A68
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
#include "radio/dab_service_list.hpp"
#include "radio/dab_signal.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_constants.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// DAB side of the chip. Needs the DAB application booted: otherwise every
/// command fails with NotBooted or WrongBand without using the bus.
/// It holds about 4 KB (reply buffer and service list): keep it static,
/// never on a task stack. loadServiceList() and serviceList() move a
/// ServiceList (about 2 KB) over the stack: give the calling task at least
/// 8 KB.
// uses-cert: stamp GOLD 0BAA-31CC-D128-19EF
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

    /// Measures the tuned channel again, without tuning. A failure leaves
    /// no signal.
    [[nodiscard]] RadioStatus refresh();

    /// The last measure, empty when the last command failed.
    [[nodiscard]] std::optional<DabSignal> signal() const noexcept;

    /// Reads the services of the tuned ensemble. BadReply when the list
    /// does not fit the buffer or is malformed; a failure leaves no list.
    [[nodiscard]] RadioStatus loadServiceList();

    /// A copy of the services read since the last tune.
    [[nodiscard]] std::optional<ServiceList> serviceList() const noexcept;

    /// START_DIGITAL_SERVICE of an audio component.
    [[nodiscard]] RadioStatus startService(const DabServiceRef& service);

    /// STOP_DIGITAL_SERVICE of an audio component.
    [[nodiscard]] RadioStatus stopService(const DabServiceRef& service);

private:
    /// Reads DAB_DIGRAD_STATUS and keeps what it says.
    [[nodiscard]] RadioStatus measure(StcAck ack);

    /// Asks for the list and reads its SIZE, checked against the buffer.
    [[nodiscard]] RadioResult<std::size_t> readListSize();

    /// Reads size bytes of list and keeps the services.
    [[nodiscard]] RadioStatus readList(std::size_t size);

    TunerLink link_;
    std::optional<DabSignal> signal_;
    std::optional<ServiceList> list_;
    std::array<std::uint8_t, kListReplyBytes> reply_{};
};

}  // namespace radio
