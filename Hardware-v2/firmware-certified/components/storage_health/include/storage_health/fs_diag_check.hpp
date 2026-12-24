// uses-cert: stamp-file GOLD 698E-4704-D18A-D85C
/// @file
/// The "filesystem" check of the diagnostics. The composition that mounts
/// the filesystem adds it to the expected checks.
#pragma once

#include "api/diag_views.hpp"
#include "storage/fs_service.hpp"

namespace storage_health {

/// MeasuredOk when mounted; NotRun before the first step and while a format
/// runs; otherwise MeasuredFailed with the reason.
[[nodiscard]] api::DiagCheck fsDiagOf(const storage::FsSnapshot& snapshot);

/// The check over the published state; it touches no volume.
// uses-cert: stamp GOLD FE56-EA54-292C-0BC3
class FsDiagCheck {
public:
    /// Reads the service, which must outlive the check.
    // uses-cert: stamp GOLD B077-FB74-66B2-C2E3
    explicit FsDiagCheck(const storage::FsService& source) noexcept
        : source_{source}
    {
    }

    /// The reading now.
    // uses-cert: stamp GOLD 24B0-109E-B176-FFFF
    [[nodiscard]] api::DiagCheck read() const
    {
        return fsDiagOf(source_.snapshot());
    }

private:
    const storage::FsService& source_;
};

}  // namespace storage_health
