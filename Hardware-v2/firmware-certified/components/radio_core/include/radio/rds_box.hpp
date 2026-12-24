// uses-cert: stamp-file GOLD F6DC-89C2-033E-F62A
/// @file
/// The RDS published by the radio task for the other tasks.
#pragma once

#include <mutex>
#include <optional>

#include "radio/fm_time_source.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rds_source.hpp"
#include "radio/rds_stats.hpp"

namespace radio {

/// One writer, any reader. About 1 KB.
// uses-cert: stamp GOLD 3F1F-CF93-1C80-FFC3
class RdsBox final : public IRdsSource, public IFmTimeSource {
public:
    /// Replaces the published picture and counters.
    void publish(const RdsSnapshot& snapshot,
                 const RdsStats& counted = RdsStats{});

    /// The picture as last published.
    [[nodiscard]] RdsSnapshot snapshot() const override;

    /// The counters as last published.
    [[nodiscard]] RdsStats reception() const override;

    /// The trusted time of the picture.
    [[nodiscard]] std::optional<FmTimeReading> latestTime() const override;

private:
    mutable std::mutex mutex_;
    RdsSnapshot published_{};
    RdsStats counted_{};
};

}  // namespace radio
