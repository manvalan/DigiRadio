// uses-cert: stamp-file GOLD EBE6-CB78-FC43-BA1D
/// @file
/// Part "source" of the "services" health section.
#pragma once

#include <optional>

#include "boot/health_section.hpp"
#include "compose/source_sync_job.hpp"
#include "compose/standby_ledger.hpp"
#include "svc/source_control.hpp"

namespace compose {

/// Chosen source, standby and route. It never waits on the selector.
// uses-cert: stamp GOLD 13F0-57B9-7981-A61B
class SourceHealth final : public boot::IHealthSection {
public:
    /// All must outlive the part.
    SourceHealth(const svc::ISourceSelect& selection,
                 const StandbyLedger& standby,
                 const SourceSyncJob& sync) noexcept;

    /// "source".
    [[nodiscard]] boot::SectionName name() const override;

    /// Source and route words and the standby flag.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    const svc::ISourceSelect& selection_;
    const StandbyLedger& standby_;
    const SourceSyncJob& sync_;
};

}  // namespace compose
