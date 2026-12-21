// uses-cert: stamp-file GOLD 2D87-9FBD-806E-651E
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
// uses-cert: stamp GOLD 8B38-BD29-E3C1-A668
class RadioTuners {
public:
    /// The references must outlive the tuners.
    RadioTuners(SiTransport& transport,
                const IBootStatus& boot,
                StcWaiter& stc) noexcept;

    /// Drops every measure and list: the chip has lost them.
    void forget() noexcept;

    /// Adds the measures of the tuned channels to the readings.
    void addReadings(RadioHealth& readings) const noexcept;

private:
    SiTransport& transport_;
    const IBootStatus& boot_;
    StcWaiter& stc_;
    std::optional<FmTuner> fm_;
    std::optional<DabTuner> dab_;
};

}  // namespace radio
