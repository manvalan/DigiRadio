// uses-cert: stamp-file GOLD 1438-1F3B-F87B-421A
/// @file
/// The "filesystem" check of the diagnostics. Only an image that composes
/// the filesystem registers it and expects it.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "storage/fs_state.hpp"

namespace storage_health {

/// Passed when mounted; NotRun before the first mount and while a format
/// runs; otherwise Failed with the reason.
[[nodiscard]] diag::Reading fsReadingOf(const storage::FsSnapshot& snapshot,
                                        core::Instant<core::ms> now) noexcept;

/// The check over the published state; it touches no volume.
// uses-cert: stamp GOLD 6FA5-4401-C848-03F6
class FsDiagCheck final : public diag::IDiagCheck {
public:
    /// Reads the source on this clock; both must outlive the check.
    // uses-cert: stamp GOLD 596B-AA73-1C92-BA7F
    FsDiagCheck(const storage::IFsStateSource& source,
                const core::IMonotonicClock& clock) noexcept
        : source_{source}, clock_{clock}
    {
    }

    /// The reading now; it carries the instant it was taken.
    [[nodiscard]] diag::Reading read() const override;

private:
    const storage::IFsStateSource& source_;
    const core::IMonotonicClock& clock_;
};

}  // namespace storage_health
