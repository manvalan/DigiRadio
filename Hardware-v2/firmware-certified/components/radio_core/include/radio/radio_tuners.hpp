// uses-cert: stamp-file GOLD 40DE-CA78-F784-F7F0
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
// uses-cert: stamp GOLD 5669-DD2E-2EEA-7AA7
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
