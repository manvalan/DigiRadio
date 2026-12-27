// uses-cert: stamp-file GOLD 51D0-E777-E0C4-0BA9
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

namespace radio {

/// What the tuners reach the chip with. All must outlive the tuners.
// uses-cert: stamp GOLD 447E-CEAA-21A9-04C2
struct TunerPorts {
    /// Commands to the chip.
    SiTransport& transport;
    /// Band and boot of the chip.
    const IBootStatus& boot;
    /// Wait for the end of a tune.
    StcWaiter& stc;
    /// Time of the FM measures.
    const core::IMonotonicClock& clock;
};

/// Owner of the FM receiver and the DAB tuner. About 5 KB: keep it static.
// uses-cert: stamp GOLD 5833-F632-7D63-851C
class RadioTuners {
public:
    /// The ports must outlive the tuners.
    explicit RadioTuners(const TunerPorts& ports) noexcept;

    /// Drops every measure and list: the chip has lost them.
    void forget() noexcept;

    /// The FM side.
    [[nodiscard]] FmReceiver& fm() noexcept;

    /// The DAB side.
    [[nodiscard]] DabTuner& dab() noexcept;

    /// Tunes DAB; the service that played is gone with the old ensemble.
    [[nodiscard]] RadioStatus tuneDab(
        DabChannel channel,
        AntennaCapacitor capacitor = AntennaCapacitor::automatic());

    /// The first step of tuneDab(); the service that played is gone.
    [[nodiscard]] RadioStatus beginTuneDab(DabChannel channel);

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
    TunerPorts ports_;
    std::optional<FmReceiver> fm_;
    std::optional<DabTuner> dab_;
    std::optional<DabServiceRef> playing_;
};

}  // namespace radio
