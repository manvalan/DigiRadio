// uses-cert: stamp-file GOLD 7EBC-3A60-CEF0-655C
/// @file
/// Part "source" of the "services" health section.
#pragma once

#include <optional>
#include <string>

#include "boot/health_section.hpp"
#include "compose/source_sync_job.hpp"
#include "compose/standby_ledger.hpp"
#include "svc/source_control.hpp"

namespace compose {

/// Chosen source, standby and route. It never waits on the selector.
// uses-cert: stamp GOLD CC91-B707-EDE6-7354
class SourceHealth final : public boot::IHealthSection {
public:
    /// All must outlive the part.
    SourceHealth(const svc::ISourceSelect& selection,
                 const StandbyLedger& standby,
                 const SourceSyncJob& sync) noexcept;

    /// "source".
    [[nodiscard]] boot::SectionName name() const override;

    /// Source and route words and the standby flag.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::ISourceSelect& selection_;
    const StandbyLedger& standby_;
    const SourceSyncJob& sync_;
};

}  // namespace compose
