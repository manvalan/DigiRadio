// uses-cert: stamp-file GOLD 5D25-BCDC-604E-EFF0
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
#include "radio/station_identity.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Forgets the RDS of a station before it leaves it. The scan asks it who
/// the tuned station is.
// uses-cert: stamp GOLD CABF-3DCB-D524-ACE0
class FmReceiver final : public IStationIdentity {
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

    /// Measures the tuned channel again.
    [[nodiscard]] RadioStatus refresh();

    /// Reads the RDS groups waiting. A failure keeps the texts.
    [[nodiscard]] RadioStatus pollRds() override;

    /// Whether RDS was synchronised at the last read.
    [[nodiscard]] RdsPresence presence() const override;

    /// The PI of the station, when received.
    [[nodiscard]] std::optional<RdsProgramId> programId() const override;

    /// The PS of the station, when complete.
    [[nodiscard]] std::optional<StationText> name() const override;

    /// The last measure.
    [[nodiscard]] std::optional<FmSignal> signal() const noexcept;

    /// The RDS of the station as decoded so far.
    [[nodiscard]] RdsSnapshot programme() const noexcept;

    /// The RDS counters.
    [[nodiscard]] RdsStats reception() const noexcept;

    /// Forgets the RDS of the station.
    void forgetProgramme() noexcept;

private:
    FmTuner tuner_;
    RdsSession rds_;
    const core::IMonotonicClock& clock_;
};

}  // namespace radio
