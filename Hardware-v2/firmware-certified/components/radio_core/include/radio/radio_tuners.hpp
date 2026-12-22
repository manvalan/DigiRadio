// uses-cert: stamp-file GOLD 88EF-CD2F-C783-8D0E
/// @file
/// The two tuners of the service, forgotten whenever the chip restarts.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "radio/boot_status.hpp"
#include "radio/dab_tuner.hpp"
#include "radio/fm_receiver.hpp"
#include "radio/listening.hpp"
#include "radio/radio_publications.hpp"
#include "radio/radio_health.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// Owner of the FM receiver and the DAB tuner. About 5 KB: keep it static.
// uses-cert: stamp GOLD 602C-31DF-A790-5ACB
class RadioTuners {
public:
    /// The references must outlive the tuners.
    RadioTuners(SiTransport& transport,
                const IBootStatus& boot,
                StcWaiter& stc,
                const core::IMonotonicClock& clock) noexcept;

    /// Drops every measure and list: the chip has lost them.
    void forget() noexcept;

    /// The FM side.
    [[nodiscard]] FmReceiver& fm() noexcept;

    /// The DAB side.
    [[nodiscard]] DabTuner& dab() noexcept;

    /// The way to the DAB side of the chip, for the reader of its data.
    [[nodiscard]] TunerLink dabLink() noexcept;

    /// Tunes DAB; the service that played is gone with the old ensemble.
    [[nodiscard]] RadioStatus tuneDab(
        DabChannel channel,
        AntennaCapacitor capacitor = AntennaCapacitor::automatic());

    /// Starts a service and remembers it, after stopping the one that
    /// plays. Without using the bus: NotReady when no list is loaded,
    /// UnknownService when the list does not have it.
    [[nodiscard]] RadioStatus startService(const DabServiceRef& service);

    /// Stops what was started; Ok when nothing plays.
    [[nodiscard]] RadioStatus stopService();

    /// The services loaded since the last tune and, while FM runs, the
    /// RDS of the station. Copies about 3 KB.
    [[nodiscard]] RadioPublications publications() const noexcept;

    /// What is tuned and plays now.
    [[nodiscard]] Listening listening() const noexcept;

    /// Adds the measures of the tuned channels to the readings.
    void addReadings(RadioHealth& readings) const noexcept;

private:
    SiTransport& transport_;
    const IBootStatus& boot_;
    StcWaiter& stc_;
    const core::IMonotonicClock& clock_;
    std::optional<FmReceiver> fm_;
    std::optional<DabTuner> dab_;
    std::optional<DabServiceRef> playing_;
};

}  // namespace radio
