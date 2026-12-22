// uses-cert: stamp-file GOLD 962B-C40A-DD75-9F05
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
// uses-cert: stamp GOLD 74F1-CF04-D35A-7A1E
class FsDiagCheck {
public:
    /// Reads the service, which must outlive the check.
    // uses-cert: stamp GOLD F8D8-E3C8-B413-4B41
    explicit FsDiagCheck(const storage::FsService& source) noexcept
        : source_{source}
    {
    }

    /// The reading now.
    // uses-cert: stamp GOLD C59B-1327-8389-A6F6
    [[nodiscard]] api::DiagCheck read() const
    {
        return fsDiagOf(source_.snapshot());
    }

private:
    const storage::FsService& source_;
};

}  // namespace storage_health
