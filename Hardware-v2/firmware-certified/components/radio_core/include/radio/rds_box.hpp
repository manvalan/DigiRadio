// uses-cert: stamp-file GOLD 4B12-74E1-E88F-65AD
/// @file
/// The RDS published by the radio task for the other tasks.
#pragma once

#include <mutex>

#include "radio/rds_snapshot.hpp"
#include "radio/rds_source.hpp"

namespace radio {

/// One writer, any reader. About 1 KB.
// uses-cert: stamp GOLD 99A6-E579-EA5A-85F1
class RdsBox final : public IRdsSource {
public:
    /// Replaces the published picture.
    void publish(const RdsSnapshot& snapshot);

    /// The picture as last published.
    [[nodiscard]] RdsSnapshot snapshot() const override;

private:
    mutable std::mutex mutex_;
    RdsSnapshot published_{};
};

}  // namespace radio
