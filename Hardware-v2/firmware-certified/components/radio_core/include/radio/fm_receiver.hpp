// uses-cert: stamp-file GOLD 8DB9-7B9A-9F69-D2E8
/// @file
/// The FM side of the radio: the tuner and the RDS of its station.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "radio/boot_status.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/fm_signal.hpp"
#include "radio/fm_tuner.hpp"
#include "radio/radio_error.hpp"
#include "radio/rds_session.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Forgets the RDS of a station before it leaves it.
// uses-cert: stamp GOLD 227E-EF56-C9A2-3132
class FmReceiver {
public:
    /// The collaborators must outlive the receiver.
    FmReceiver(SiTransport& transport,
               const IBootStatus& boot,
               StcWaiter& stc,
               const core::IMonotonicClock& clock) noexcept;

    /// Forgets the RDS, then tunes as FmTuner does.
    [[nodiscard]] RadioStatus tune(
        const FmFrequency& frequency,
        AntennaCapacitor capacitor = AntennaCapacitor::automatic());

    /// Measures the tuned channel again, then reads the RDS groups waiting.
    /// An RDS failure keeps the measure and the texts.
    [[nodiscard]] RadioStatus refresh();

    /// Measures the tuned channel only, as a calibration does.
    [[nodiscard]] RadioStatus refreshSignal();

    /// The last measure.
    [[nodiscard]] std::optional<FmSignal> signal() const noexcept;

    /// The RDS of the station as decoded so far.
    [[nodiscard]] RdsSnapshot programme() const noexcept;

    /// Forgets the RDS of the station.
    void forgetProgramme() noexcept;

private:
    FmTuner tuner_;
    RdsSession rds_;
    const core::IMonotonicClock& clock_;
};

}  // namespace radio
