// uses-cert: stamp-file GOLD EA94-C39F-8502-3775
/// @file
/// The two tuners of the service, forgotten whenever the chip restarts.
#pragma once

#include <optional>

#include "radio/boot_status.hpp"
#include "radio/dab_tuner.hpp"
#include "radio/fm_tuner.hpp"
#include "radio/radio_health.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Owner of the FM and DAB tuners. About 4 KB: keep it static.
// uses-cert: stamp GOLD A952-433A-D31A-F534
class RadioTuners {
public:
    /// The references must outlive the tuners.
    RadioTuners(SiTransport& transport,
                const IBootStatus& boot,
                StcWaiter& stc) noexcept;

    /// Drops every measure and list: the chip has lost them.
    void forget() noexcept;

    /// The FM side.
    [[nodiscard]] FmTuner& fm() noexcept;

    /// The DAB side.
    [[nodiscard]] DabTuner& dab() noexcept;

    /// Tunes DAB; the service that played is gone with the old ensemble.
    [[nodiscard]] RadioStatus tuneDab(DabChannel channel);

    /// Starts a service and remembers it, after stopping the one that
    /// plays. Without using the bus: NotReady when no list is loaded,
    /// UnknownService when the list does not have it.
    [[nodiscard]] RadioStatus startService(const DabServiceRef& service);

    /// Stops what was started; Ok when nothing plays.
    [[nodiscard]] RadioStatus stopService();

    /// The services loaded since the last tune. Copies about 2 KB.
    [[nodiscard]] std::optional<ServiceList> services() const noexcept;

    /// Adds the measures of the tuned channels to the readings.
    void addReadings(RadioHealth& readings) const noexcept;

private:
    SiTransport& transport_;
    const IBootStatus& boot_;
    StcWaiter& stc_;
    std::optional<FmTuner> fm_;
    std::optional<DabTuner> dab_;
    std::optional<DabServiceRef> playing_;
};

}  // namespace radio
