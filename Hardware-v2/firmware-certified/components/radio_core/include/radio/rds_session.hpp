// uses-cert: stamp-file GOLD 713B-7716-A5D0-1BE6
/// @file
/// The RDS of the tuned station.
#pragma once

#include <cstdint>

#include "core/point.hpp"
#include "radio/boot_status.hpp"
#include "radio/radio_error.hpp"
#include "radio/rds_decoder.hpp"
#include "radio/rds_reader.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rds_stats.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Reader, decoder and counters of one FM tuner.
// uses-cert: stamp GOLD 50D0-991C-997D-B6B3
class RdsSession {
public:
    /// The collaborators must outlive the session.
    RdsSession(SiTransport& transport,
               const IBootStatus& boot,
               StcWaiter& stc) noexcept;

    /// Reads the groups waiting. A failure keeps the texts.
    [[nodiscard]] RadioStatus poll(core::Instant<core::ms> at);

    /// The station as decoded so far.
    [[nodiscard]] RdsSnapshot snapshot() const noexcept;

    /// The counters since the session was made.
    [[nodiscard]] RdsStats stats() const noexcept;

    /// Forgets the station; the counters stay.
    void reset() noexcept;

private:
    /// Adds a turn to the counters.
    void count(const RdsDrain& drain) noexcept;

    RdsReader reader_;
    RdsDecoder decoder_;
    RdsStats stats_{};
    RdsSync sync_ = RdsSync::Lost;
};

}  // namespace radio
