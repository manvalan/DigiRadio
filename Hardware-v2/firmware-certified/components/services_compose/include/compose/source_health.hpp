// uses-cert: stamp-file GOLD A96E-D44D-6FB5-CA55
/// @file
/// Part "source" of the "services" health section.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "boot/health_section.hpp"
#include "compose/source_sync_job.hpp"
#include "compose/standby_ledger.hpp"
#include "svc/source_control.hpp"

namespace compose {

/// Chosen source, standby and route. It never waits on the selector.
// uses-cert: stamp GOLD 9733-286D-9FA6-F62B
class SourceHealth final : public boot::IHealthSection {
public:
    /// All must outlive the part.
    SourceHealth(const svc::ISourceSelect& selection,
                 const StandbyLedger& standby,
                 const SourceSyncJob& sync) noexcept;

    /// "source".
    [[nodiscard]] std::string_view name() const override;

    /// Source and route words and the standby flag.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    const svc::ISourceSelect& selection_;
    const StandbyLedger& standby_;
    const SourceSyncJob& sync_;
};

}  // namespace compose
