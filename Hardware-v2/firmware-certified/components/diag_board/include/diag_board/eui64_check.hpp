// uses-cert: stamp-file GOLD 4028-AC98-CD0A-FE4E
/// @file
/// Check of the factory identifier of the EEPROM.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/reading_cell.hpp"
#include "platform/platform_error.hpp"
#include "storage/eui64.hpp"

namespace diag {

/// Verdict of one read of the EUI-64. It passes only with a value that
/// storage::Eui64::parse took, so a blank read never passes. The reading
/// carries the uptime of the read, without which the registry would not
/// count a pass.
// uses-cert: stamp GOLD 5DD6-F35A-6D7A-A0FD
class Eui64Check final : public IDiagCheck {
public:
    /// Records the outcome of one read.
    void onRead(const platform::PlatformResult<storage::Eui64>& eui,
                core::Instant<core::ms> at);

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    ReadingCell cell_;
};

}  // namespace diag
