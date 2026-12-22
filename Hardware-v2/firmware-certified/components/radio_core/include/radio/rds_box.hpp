// uses-cert: stamp-file GOLD DE72-A8EC-E848-8225
/// @file
/// The RDS published by the radio task for the other tasks.
#pragma once

#include <mutex>
#include <optional>

#include "radio/fm_time_source.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rds_source.hpp"

namespace radio {

/// One writer, any reader. About 1 KB.
// uses-cert: stamp GOLD 1519-653A-A490-2F4A
class RdsBox final : public IRdsSource, public IFmTimeSource {
public:
    /// Replaces the published picture.
    void publish(const RdsSnapshot& snapshot);

    /// The picture as last published.
    [[nodiscard]] RdsSnapshot snapshot() const override;

    /// The trusted time of the picture.
    [[nodiscard]] std::optional<FmTimeReading> latestTime() const override;

private:
    mutable std::mutex mutex_;
    RdsSnapshot published_{};
};

}  // namespace radio
